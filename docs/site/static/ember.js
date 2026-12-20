// Behavior of the documentation site: the dark theme by default, a theme switch with two
// states and the search window. Loaded in the head by templates/base.html, so the theme is
// chosen before Furo reads it at the start of the body; everything else waits for the page.
(() => {
    "use strict";

    // ---------- Theme ----------

    // The site has a light and a dark theme and starts dark. "auto", which an older version of
    // the switch could store, becomes the theme of the system.
    const stored = localStorage.getItem("theme");
    if (stored === null) {
        localStorage.setItem("theme", "dark");
    } else if (stored === "auto") {
        const dark = window.matchMedia("(prefers-color-scheme: dark)").matches;
        localStorage.setItem("theme", dark ? "dark" : "light");
    }

    const reducedMotion = () => window.matchMedia("(prefers-reduced-motion: reduce)").matches;

    // Furo cycles through auto, light and dark, so every other click seemed to do nothing. This
    // listener runs first, in the capture phase, and stops the click before Furo sees it.
    function switchTheme(event) {
        const button = event.target.closest?.(".theme-toggle");
        if (!button) {
            return;
        }
        event.stopImmediatePropagation();
        const next = document.body.dataset.theme === "dark" ? "light" : "dark";
        const apply = () => {
            document.body.dataset.theme = next;
            localStorage.setItem("theme", next);
        };
        if (!document.startViewTransition || reducedMotion()) {
            apply();
            return;
        }
        // The new theme spreads from the switch in a growing circle
        const box = button.getBoundingClientRect();
        const x = box.left + box.width / 2;
        const y = box.top + box.height / 2;
        const radius = Math.hypot(Math.max(x, innerWidth - x), Math.max(y, innerHeight - y));
        document.startViewTransition(apply).ready.then(() => {
            document.documentElement.animate(
                {clipPath: [`circle(0 at ${x}px ${y}px)`, `circle(${radius}px at ${x}px ${y}px)`]},
                {duration: 500, easing: "cubic-bezier(.4, 0, .2, 1)",
                 pseudoElement: "::view-transition-new(root)"});
        });
    }
    window.addEventListener("click", switchTheme, true);

    // ---------- Search ----------

    const root = () => document.documentElement.dataset.content_root ?? "";

    // The section of the navigation that a page is in, by the first folder of its name
    const sections = {
        "getting-started": "Getting started",
        concepts: "Concepts",
        guides: "Guides",
        examples: "Examples",
        api: "API reference",
    };

    // Pages shown before anything is typed
    const startPages = [
        "getting-started/install",
        "getting-started/first-game",
        "concepts/architecture",
        "api/index",
    ];

    // Labels of the kinds of C++ declarations that search finds; parameters are left out
    const apiKinds = {
        class: "class",
        function: "function",
        member: "member",
        type: "type",
        enum: "enum",
        enumerator: "value",
        concept: "concept",
    };

    const icons = {
        page: '<path d="M6 2h8l5 5v13a2 2 0 0 1-2 2H6a2 2 0 0 1-2-2V4a2 2 0 0 1 2-2z"/>'
            + '<path d="M14 2v5h5"/>',
        section: '<path d="M4 9h16M4 15h16M10 3 8 21M16 3l-2 18"/>',
        api: '<path d="m8 7-5 5 5 5M16 7l5 5-5 5"/>',
        text: '<path d="M4 6h16M4 12h16M4 18h10"/>',
        search: '<circle cx="11" cy="11" r="7"/><path d="m20 20-3.6-3.6"/>',
    };
    const icon = (name) => `<svg viewBox="0 0 24 24" aria-hidden="true">${icons[name]}</svg>`;

    const escape = (text) => text.replace(/[&<>"]/g,
        (c) => ({"&": "&amp;", "<": "&lt;", ">": "&gt;", '"': "&quot;"})[c]);

    // Loads searchindex.js, which Sphinx writes for its search page as a call of
    // Search.setIndex(). A script element works also for pages opened from the disk, where
    // fetch() is not allowed.
    function loadIndex() {
        return new Promise((resolve, reject) => {
            if (typeof Search !== "undefined") {
                // The search page of Sphinx, which loads the index itself
                if (Search._index) {
                    resolve(Search._index);
                    return;
                }
                const setIndex = Search.setIndex;
                Search.setIndex = (index) => {
                    setIndex.call(Search, index);
                    resolve(index);
                };
            } else {
                window.Search = {setIndex: resolve};
            }
            const script = document.createElement("script");
            script.src = `${root()}searchindex.js`;
            script.onerror = reject;
            document.head.append(script);
        });
    }

    // A C++ name without ember:: and the module namespace: ember::ecs::World::get is World::get
    const shortName = (name) => name.replace(/^ember::/, "").replace(/^([a-z_]+::)+/, "");

    // Turns the index into a list of everything search can find
    function readIndex(index) {
        const url = (doc) => `${root()}${index.docnames[doc]}.html`;
        const entries = [];
        index.docnames.forEach((name, doc) => {
            entries.push({kind: "page", title: index.titles[doc], doc, url: url(doc),
                          context: sections[name.split("/")[0]] ?? ""});
        });
        for (const [title, places] of Object.entries(index.alltitles)) {
            for (const [doc, anchor] of places) {
                // A title without an anchor is the title of the page itself
                if (anchor) {
                    entries.push({kind: "section", title, doc, url: `${url(doc)}#${anchor}`,
                                  context: index.titles[doc]});
                }
            }
        }
        const seen = new Set();
        for (const [prefix, objects] of Object.entries(index.objects)) {
            for (const [doc, type, , anchor, name] of objects) {
                const objtype = index.objnames[type][1];
                const kind = apiKinds[objtype];
                const full = prefix ? `${prefix}.${name}` : name;
                // Overloads share a name; the first one stands for all of them
                if (kind === undefined || seen.has(full)) {
                    continue;
                }
                seen.add(full);
                let target = anchor;
                if (anchor === "") {
                    target = full;
                } else if (anchor === "-") {
                    target = `${objtype}-${full}`;
                }
                entries.push({kind: "api", label: kind, title: shortName(full), doc,
                              url: `${url(doc)}#${target}`,
                              context: `${full} · ${index.titles[doc]}`});
            }
        }
        for (const entry of entries) {
            entry.key = entry.title.toLowerCase();
            entry.contextKey = entry.context.toLowerCase();
        }
        return {index, entries};
    }

    // How well an entry matches the words of the query; 0 if it does not
    function score(entry, words, query) {
        let total = 0;
        for (const word of words) {
            const at = entry.key.indexOf(word);
            if (at < 0) {
                if (!entry.contextKey.includes(word)) {
                    return 0;
                }
                total += 1;
                continue;
            }
            const wordStart = at === 0 || !/[a-z0-9]/.test(entry.key[at - 1]);
            total += at === 0 ? 10 : wordStart ? 6 : 2;
        }
        if (entry.key === query) {
            total += 25;
        }
        // Shorter titles match more exactly
        return total - entry.key.length / 100;
    }

    // Pages whose text contains every word. The index holds stemmed words, so a word also
    // matches the stems it starts with, as "systems" matches "system".
    function pagesWithText(index, words) {
        let found = null;
        for (const word of words.filter((w) => w.length >= 3)) {
            const pages = new Set();
            for (const [term, docs] of Object.entries(index.terms)) {
                if (term.startsWith(word) || (term.length >= 4 && word.startsWith(term))) {
                    [].concat(docs).forEach((doc) => pages.add(doc));
                }
            }
            found = found === null ? pages : new Set([...found].filter((doc) => pages.has(doc)));
        }
        return found ?? new Set();
    }

    // Marks the words of the query in a title
    function highlight(title, words) {
        const lower = title.toLowerCase();
        const marked = new Array(title.length).fill(false);
        for (const word of words) {
            let at = lower.indexOf(word);
            while (at >= 0) {
                marked.fill(true, at, at + word.length);
                at = lower.indexOf(word, at + word.length);
            }
        }
        let html = "";
        let open = false;
        for (let i = 0; i < title.length; ++i) {
            if (marked[i] !== open) {
                html += open ? "</mark>" : "<mark>";
                open = marked[i];
            }
            html += escape(title[i]);
        }
        return open ? `${html}</mark>` : html;
    }

    const groupLimits = {page: 6, api: 8, section: 8, text: 5};
    const groupTitles = {page: "Pages", api: "API", section: "Sections", text: "Mentioned on"};

    function search(data, query) {
        const words = query.toLowerCase().split(/\s+/).filter(Boolean);
        const lowerQuery = words.join(" ");
        const groups = {page: [], api: [], section: []};
        for (const entry of data.entries) {
            const value = score(entry, words, lowerQuery);
            if (value > 0) {
                groups[entry.kind].push({entry, value});
            }
        }
        const results = [];
        const shownPages = new Set();
        for (const kind of ["page", "api", "section"]) {
            const best = groups[kind].sort((a, b) => b.value - a.value).slice(0, groupLimits[kind]);
            best.forEach(({entry}) => {
                results.push({...entry, group: kind});
                if (kind === "page") {
                    shownPages.add(entry.doc);
                }
            });
        }
        const pages = data.entries.filter((entry) => entry.kind === "page");
        [...pagesWithText(data.index, words)]
            .filter((doc) => !shownPages.has(doc))
            .slice(0, groupLimits.text)
            .forEach((doc) => results.push({...pages[doc], kind: "text", group: "text"}));
        return {results, words};
    }

    let dialog = null;
    let input = null;
    let list = null;
    let data = null;
    let items = [];
    let selected = 0;

    function render(query) {
        let html = "";
        let rows = [];
        let words = [];
        if (query.trim() === "") {
            const pages = data.entries.filter((entry) => entry.kind === "page");
            rows = startPages
                .map((name) => data.index.docnames.indexOf(name))
                .filter((doc) => doc >= 0)
                .map((doc) => ({...pages[doc], group: "start"}));
        } else {
            ({results: rows, words} = search(data, query));
        }
        let group = null;
        rows.forEach((row, i) => {
            if (row.group !== group) {
                group = row.group;
                const title = group === "start" ? "Start here" : groupTitles[group];
                html += `<div class="ember-result-group" role="presentation">${title}</div>`;
            }
            const label = row.kind === "api"
                ? `<span class="ember-result-kind">${row.label}</span>` : "";
            html += `<a class="ember-result" id="ember-result-${i}" role="option" `
                + `href="${row.url}">`
                + `<span class="ember-result-icon ember-icon-${row.kind}">${icon(row.kind)}</span>`
                + `<span class="ember-result-text">`
                + `<span class="ember-result-title">${highlight(row.title, words)}</span>`
                + `<span class="ember-result-context">${escape(row.context)}</span></span>`
                + `${label}<span class="ember-result-enter" aria-hidden="true">↵</span></a>`;
        });
        if (query.trim() !== "") {
            if (rows.length === 0) {
                html += `<p class="ember-result-empty">Nothing found for “${escape(query)}”.</p>`;
            }
            const url = `${root()}search.html?q=${encodeURIComponent(query)}`;
            html += `<a class="ember-result ember-result-all" id="ember-result-${rows.length}" `
                + `role="option" href="${url}">`
                + `<span class="ember-result-icon">${icon("search")}</span>`
                + `<span class="ember-result-text"><span class="ember-result-title">`
                + `Search the full text for “${escape(query)}”</span></span>`
                + `<span class="ember-result-enter" aria-hidden="true">↵</span></a>`;
        }
        list.innerHTML = html;
        items = [...list.querySelectorAll(".ember-result")];
        select(0);
    }

    function select(index) {
        items[selected]?.classList.remove("selected");
        selected = Math.max(0, Math.min(index, items.length - 1));
        const item = items[selected];
        if (item) {
            item.classList.add("selected");
            item.scrollIntoView({block: "nearest"});
            input.setAttribute("aria-activedescendant", item.id);
        } else {
            input.removeAttribute("aria-activedescendant");
        }
    }

    function createDialog() {
        dialog = document.createElement("dialog");
        dialog.className = "ember-search";
        dialog.setAttribute("aria-label", "Search the documentation");
        dialog.innerHTML = `
            <div class="ember-search-panel">
              <label class="ember-search-field">
                ${icon("search")}
                <input type="text" placeholder="Search pages, sections and the API"
                       autocomplete="off" spellcheck="false" role="combobox"
                       aria-expanded="true" aria-controls="ember-search-results"
                       aria-autocomplete="list">
                <kbd>Esc</kbd>
              </label>
              <div class="ember-search-results" id="ember-search-results" role="listbox">
                <p class="ember-result-empty">Loading the index…</p>
              </div>
              <div class="ember-search-footer">
                <span><kbd>↑</kbd><kbd>↓</kbd> move</span>
                <span><kbd>↵</kbd> open</span>
                <span><kbd>Esc</kbd> close</span>
              </div>
            </div>`;
        document.body.append(dialog);
        input = dialog.querySelector("input");
        list = dialog.querySelector(".ember-search-results");

        input.addEventListener("input", () => data && render(input.value));
        input.addEventListener("keydown", (event) => {
            if (event.key === "ArrowDown") {
                select(selected + 1);
            } else if (event.key === "ArrowUp") {
                select(selected - 1);
            } else if (event.key === "Enter" && items[selected]) {
                const link = items[selected];
                closeSearch();
                window.location.href = link.href;
            } else {
                return;
            }
            event.preventDefault();
        });
        list.addEventListener("mousemove", (event) => {
            const item = event.target.closest(".ember-result");
            if (item && items.indexOf(item) !== selected) {
                select(items.indexOf(item));
            }
        });
        list.addEventListener("click", (event) => {
            if (event.target.closest(".ember-result")) {
                closeSearch();
            }
        });
        // A click on the backdrop lands on the dialog itself, outside the panel
        dialog.addEventListener("click", (event) => {
            if (event.target === dialog) {
                closeSearch();
            }
        });
        dialog.addEventListener("close", () => {
            document.documentElement.classList.remove("ember-search-open");
        });

        loadIndex().then((index) => {
            data = readIndex(index);
            render(input.value);
        }, () => {
            list.innerHTML =
                '<p class="ember-result-empty">The search index could not be loaded.</p>';
        });
    }

    function openSearch() {
        if (dialog === null) {
            createDialog();
        }
        if (!dialog.open) {
            dialog.showModal();
            document.documentElement.classList.add("ember-search-open");
        }
        input.select();
    }

    function closeSearch() {
        if (dialog?.open) {
            dialog.close();
        }
    }

    const typing = (element) => element.isContentEditable
        || ["INPUT", "TEXTAREA", "SELECT"].includes(element.tagName);

    document.addEventListener("keydown", (event) => {
        const shortcut = event.key.toLowerCase() === "k" && (event.ctrlKey || event.metaKey);
        if (shortcut || (event.key === "/" && !typing(event.target))) {
            event.preventDefault();
            if (dialog?.open && shortcut) {
                closeSearch();
            } else {
                openSearch();
            }
        }
    });

    document.addEventListener("click", (event) => {
        if (event.target.closest?.("[data-ember-search]")) {
            openSearch();
        }
    });

    // ---------- Diagrams ----------

    // Mermaid writes the natural width of a drawing as its max-width, which the stylesheet of
    // the diagram extension overrides; static/ember.css limits the drawing to this width again.
    // Mermaid draws again when the theme changes, so every new drawing is measured.
    function keepNaturalWidth(diagram) {
        const width = diagram.querySelector("svg")?.style.maxWidth;
        if (width) {
            diagram.style.setProperty("--ember-diagram-width", width);
        }
    }

    document.addEventListener("DOMContentLoaded", () => {
        for (const diagram of document.querySelectorAll("pre.mermaid")) {
            const observer = new MutationObserver(() => keepNaturalWidth(diagram));
            observer.observe(diagram, {childList: true});
        }
    });

    // ---------- Page setup ----------

    document.addEventListener("DOMContentLoaded", () => {
        if (/Mac|iPhone|iPad/.test(navigator.platform)) {
            for (const key of document.querySelectorAll("[data-ember-shortcut]")) {
                key.textContent = "⌘ K";
            }
        }
        for (const button of document.querySelectorAll(".theme-toggle")) {
            button.setAttribute("aria-label", "Switch between the light and dark theme");
        }
        // On small screens the sidebar is hidden, so the header gets a search button too
        const header = document.querySelector(".mobile-header .header-right");
        if (header) {
            const button = document.createElement("button");
            button.className = "ember-header-search";
            button.type = "button";
            button.dataset.emberSearch = "";
            button.setAttribute("aria-label", "Search the documentation");
            button.innerHTML = icon("search");
            header.prepend(button);
        }
    });

    // ---------- Reading progress and scrollbar ----------

    // A line along the top of the window grows as the page is scrolled to its end. A native
    // scrollbar stands beside the page, where nothing can be drawn, so it would end the line
    // short of the edge of the window. The page has a thin handle of its own instead, drawn over
    // the edge of the page; it shows that the page scrolls and can be dragged.
    document.addEventListener("DOMContentLoaded", () => {
        const page = document.documentElement;
        const bar = document.createElement("div");
        bar.className = "ember-progress";
        bar.setAttribute("aria-hidden", "true");
        const handle = document.createElement("div");
        handle.className = "ember-scrollbar";
        handle.setAttribute("aria-hidden", "true");
        document.body.prepend(bar, handle);

        let pending = false;
        const update = () => {
            pending = false;
            const range = page.scrollHeight - page.clientHeight;
            // With zoom the end of the page can be a fraction of a pixel away, which is the end
            const read = range > 1 ? Math.min(window.scrollY / (range - 1), 1) : 0;
            bar.style.transform = `scaleX(${read})`;

            handle.hidden = range <= 1;
            const length = Math.max(page.clientHeight ** 2 / page.scrollHeight, 40);
            handle.style.height = `${length}px`;
            handle.style.transform = `translateY(${read * (page.clientHeight - length)}px)`;
        };
        const schedule = () => {
            if (!pending) {
                pending = true;
                requestAnimationFrame(update);
            }
        };
        window.addEventListener("scroll", schedule, {passive: true});
        window.addEventListener("resize", schedule);
        new ResizeObserver(schedule).observe(document.body);
        update();

        // Dragging the handle moves the page as far as the handle moves along its track
        handle.addEventListener("pointerdown", (event) => {
            event.preventDefault();
            handle.setPointerCapture(event.pointerId);
            handle.classList.add("ember-scrollbar-dragged");
            const start = {y: event.clientY, scroll: window.scrollY};
            const pagePerPixel = (page.scrollHeight - page.clientHeight)
                / (page.clientHeight - handle.offsetHeight);
            const move = (moved) => {
                const top = start.scroll + (moved.clientY - start.y) * pagePerPixel;
                window.scrollTo({top, behavior: "instant"});
            };
            const stop = () => {
                handle.classList.remove("ember-scrollbar-dragged");
                handle.removeEventListener("pointermove", move);
            };
            handle.addEventListener("pointermove", move);
            handle.addEventListener("pointerup", stop, {once: true});
            handle.addEventListener("pointercancel", stop, {once: true});
        });
    });
})();
