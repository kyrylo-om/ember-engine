# Sphinx configuration of the Ember documentation site. build.sh runs Doxygen first and passes
# the folder of its XML in EMBER_DOXYGEN_XML; the API pages are generated from the engine
# folders when the build starts, so they always list the current module interfaces.

import logging
import os
import re
import sys
import warnings
import xml.etree.ElementTree as ET
import zlib
from collections import defaultdict
from pathlib import Path

from docutils import nodes
from sphinx import addnodes
from sphinx_design.icons import get_octicon

root = Path(__file__).resolve().parents[2]
site = Path(__file__).resolve().parent

# The code colors are in ember_pygments.py next to this file
sys.path.insert(0, str(site))
from ember_pygments import EmberCppLexer

project = "Ember"
author = "The Ember team"
copyright = "2026, The Ember team"
# The version of the project, not the CMake version that cmake_minimum_required names
release = re.search(
    r"project\([^)]*VERSION ([\d.]+)", (root / "CMakeLists.txt").read_text()
).group(1)

extensions = [
    "breathe",
    "myst_parser",
    "sphinx_copybutton",
    "sphinx_design",
    "sphinxcontrib.mermaid",
]

exclude_patterns = ["build.sh", "Doxyfile"]

# Markdown pages with ::: fences for directives, and anchors for links to headings
myst_enable_extensions = ["colon_fence", "deflist"]
myst_heading_anchors = 3
# ```mermaid fences are diagrams, as on GitHub
myst_fence_as_directive = ["mermaid"]

# Diagrams are drawn in the browser. static/ember.css gives them the colors of the theme, so
# both themes use the neutral base theme and the font of the text.
mermaid_init_config = {
    "startOnLoad": False,
    "fontFamily": "-apple-system, BlinkMacSystemFont, Segoe UI, Helvetica, Arial, sans-serif",
    "themeVariables": {"fontSize": "14px"},
    "flowchart": {
        "curve": "basis",
        "padding": 10,
        "nodeSpacing": 28,
        "rankSpacing": 32,
        "diagramPadding": 8,
    },
}
mermaid_light_theme = "base"
mermaid_dark_theme = "base"
mermaid_height = "auto"
mermaid_fullscreen = False

primary_domain = "cpp"
highlight_language = "cpp"
# The index groups names without the namespace that every name has
cpp_index_common_prefix = ["ember::"]
# "On this page" lists classes and functions by their short names
toc_object_entries_show_parents = "hide"

breathe_projects = {"ember": os.environ.get("EMBER_DOXYGEN_XML", str(root / "build/docs/xml"))}
breathe_default_project = "ember"
breathe_default_members = ("members",)
breathe_show_include = False
breathe_show_define_initializer = True
breathe_show_enumvalue_initializer = True

# Prompts and output are not copied with the commands
copybutton_prompt_text = r"\$ "
copybutton_prompt_is_regexp = True

html_theme = "furo"
html_title = "Ember"
templates_path = ["templates"]
html_static_path = ["static"]
html_css_files = ["ember.css"]
# templates/base.html loads static/ember.js itself, so it does not get the checksum that Sphinx
# adds to the URLs of the files above. Without it, browsers keep running a cached old version
# after the site changes.
html_context = {
    "ember_js_checksum": f"{zlib.crc32((site / 'static/ember.js').read_bytes()):08x}",
}
html_logo = "static/logo.svg"
html_favicon = "static/logo.svg"
html_copy_source = False
html_show_sourcelink = False
pygments_style = "ember_pygments.EmberLightStyle"
pygments_dark_style = "ember_pygments.EmberDarkStyle"

# Ember colors: orange #F25912, purple #5C3E94, dark purple #412B6B, night #211832. The dark
# theme is the default (static/ember.js). Orange text is used only on the darkest backgrounds,
# where its contrast is at least 5:1; on the purples it would be hard to read, so there it only
# marks borders. The light theme uses the purples for text and links and orange for accents.
light_colors = {
    "color-foreground-primary": "#211832",
    "color-foreground-secondary": "#4a3d5e",
    "color-foreground-muted": "#6b5f80",
    "color-foreground-border": "#b8aecb",
    "color-background-primary": "#fdfbff",
    "color-background-secondary": "#f4eff9",
    "color-background-hover": "#ebe3f5",
    "color-background-hover--transparent": "#ebe3f500",
    "color-background-border": "#e2d9ee",
    "color-background-item": "#d9cdea",
    "color-brand-primary": "#b8400a",
    "color-brand-content": "#5c3e94",
    "color-brand-visited": "#6d4ba8",
    "color-link": "#5c3e94",
    "color-link--hover": "#b8400a",
    "color-link--visited": "#6d4ba8",
    "color-link-underline": "#5c3e9455",
    "color-link-underline--hover": "#b8400a",
    "color-sidebar-background": "#f4eff9",
    "color-sidebar-background-border": "#e2d9ee",
    "color-sidebar-brand-text": "#211832",
    "color-sidebar-caption-text": "#b8400a",
    "color-sidebar-link-text": "#3a2d50",
    "color-sidebar-link-text--top-level": "#211832",
    "color-sidebar-item-background--current": "#e6dcf3",
    "color-sidebar-item-background--hover": "#ebe3f5",
    "color-sidebar-search-background": "#fdfbff",
    "color-sidebar-search-background--focus": "#ffffff",
    "color-sidebar-search-border": "#d9cdea",
    "color-toc-title-text": "#6b5f80",
    "color-toc-item-text": "#4a3d5e",
    "color-toc-item-text--hover": "#211832",
    "color-toc-item-text--active": "#b8400a",
    "color-inline-code-background": "#f0e9f8",
    "color-code-background": "#f7f3fc",
    "color-code-foreground": "#211832",
    "color-highlighted-background": "#ffe3d4",
    "color-highlight-on-target": "#fbf6ff",
    "color-api-background": "#f4eff9",
    "color-api-background-hover": "#ebe3f5",
    "color-api-overall": "#6b5f80",
    "color-api-name": "#b8400a",
    "color-api-pre-name": "#5c3e94",
    "color-api-paren": "#6b5f80",
    "color-api-keyword": "#5c3e94",
    "color-admonition-background": "#f4eff9",
    "color-table-header-background": "#f0e9f8",
    "color-table-border": "#e2d9ee",
    "color-card-border": "#e2d9ee",
    "color-card-background": "#fdfbff",
    "color-card-marginals-background": "#f4eff9",
    "ember-accent": "#f25912",
    "ember-hero-from": "#fff4ed",
    "ember-hero-to": "#f0e9f8",
    "ember-glow": "#f2591218",
    "ember-node": "#ffffff",
    "ember-node-border": "#b8aecb",
    "ember-node-accent": "#fff0e8",
    "ember-cluster": "#f7f3fc",
    "ember-kind-function": "#5c3e94",
    "ember-kind-enum": "#8a5a00",
    "color-admonition-title--note": "#5c3e94",
    "color-admonition-title-background--note": "#5c3e9426",
    "color-admonition-title--tip": "#5c3e94",
    "color-admonition-title-background--tip": "#5c3e9426",
    "color-admonition-title--warning": "#f25912",
    "color-admonition-title-background--warning": "#f2591226",
}

dark_colors = {
    "color-foreground-primary": "#ede6f5",
    "color-foreground-secondary": "#c6bad8",
    "color-foreground-muted": "#9d90b3",
    "color-foreground-border": "#5c3e94",
    "color-background-primary": "#211832",
    "color-background-secondary": "#1a1328",
    "color-background-hover": "#412b6b",
    "color-background-hover--transparent": "#412b6b00",
    "color-background-border": "#3a2a5a",
    "color-background-item": "#5c3e94",
    "color-brand-primary": "#f25912",
    "color-brand-content": "#ff7a3d",
    "color-brand-visited": "#ff9a6a",
    "color-link": "#ff7a3d",
    "color-link--hover": "#ffa577",
    "color-link--visited": "#ff9a6a",
    "color-link-underline": "#ff7a3d55",
    "color-link-underline--hover": "#ffa577",
    "color-sidebar-background": "#1a1328",
    "color-sidebar-background-border": "#3a2a5a",
    "color-sidebar-brand-text": "#ede6f5",
    "color-sidebar-caption-text": "#f25912",
    "color-sidebar-link-text": "#c6bad8",
    "color-sidebar-link-text--top-level": "#ede6f5",
    "color-sidebar-item-background--current": "#412b6b",
    "color-sidebar-item-background--hover": "#2e2147",
    "color-sidebar-item-expander-background--hover": "#412b6b",
    "color-sidebar-search-background": "#211832",
    "color-sidebar-search-background--focus": "#2a1f40",
    "color-sidebar-search-border": "#412b6b",
    "color-sidebar-search-icon": "#9d90b3",
    "color-toc-title-text": "#9d90b3",
    "color-toc-item-text": "#c6bad8",
    "color-toc-item-text--hover": "#ede6f5",
    "color-toc-item-text--active": "#f25912",
    "color-inline-code-background": "#2e2147",
    "color-code-background": "#160f22",
    "color-code-foreground": "#ede6f5",
    "color-highlighted-background": "#412b6b",
    "color-highlight-on-target": "#271c3b",
    "color-api-background": "#2a1f40",
    "color-api-background-hover": "#412b6b",
    "color-api-overall": "#9d90b3",
    "color-api-name": "#ff7a3d",
    "color-api-pre-name": "#c9b3f0",
    "color-api-paren": "#9d90b3",
    "color-api-keyword": "#b99ae8",
    "color-admonition-background": "#2a1f40",
    "color-table-header-background": "#2e2147",
    "color-table-border": "#3a2a5a",
    "color-card-border": "#412b6b",
    "color-card-background": "#261c3a",
    "color-card-marginals-background": "#2e2147",
    "color-header-background": "#1a1328",
    "color-header-border": "#3a2a5a",
    "color-header-text": "#ede6f5",
    "ember-accent": "#f25912",
    "ember-hero-from": "#2a1a30",
    "ember-hero-to": "#211832",
    "ember-glow": "#f2591230",
    "ember-node": "#2a1f40",
    "ember-node-border": "#5c3e94",
    "ember-node-accent": "#3a1f26",
    "ember-cluster": "#1d1530",
    "ember-kind-function": "#b99ae8",
    "ember-kind-enum": "#ffcb6b",
    "color-admonition-title--note": "#a88be0",
    "color-admonition-title-background--note": "#5c3e944d",
    "color-admonition-title--tip": "#a88be0",
    "color-admonition-title-background--tip": "#5c3e944d",
    "color-admonition-title--warning": "#f25912",
    "color-admonition-title-background--warning": "#f2591226",
}

repository = "https://github.com/kyrylo-om/ember-engine"
html_theme_options = {
    "sidebar_hide_name": False,
    "navigation_with_keys": True,
    "top_of_page_buttons": [],
    "light_css_variables": light_colors,
    "dark_css_variables": dark_colors,
    "footer_icons": [
        {
            "name": "GitHub",
            "url": repository,
            "html": '<svg viewBox="0 0 16 16" fill="currentColor"><path d="M8 0C3.58 0 0 3.58 0 '
            "8c0 3.54 2.29 6.53 5.47 7.59.4.07.55-.17.55-.38 0-.19-.01-.82-.01-1.49-2.01.37"
            "-2.53-.49-2.69-.94-.09-.23-.48-.94-.82-1.13-.28-.15-.68-.52-.01-.53.63-.01 1.08.58 "
            "1.23.82.72 1.21 1.87.87 2.33.66.07-.52.28-.87.51-1.07-1.78-.2-3.64-.89-3.64-3.95 "
            "0-.87.31-1.59.82-2.15-.08-.2-.36-1.02.08-2.12 0 0 .67-.21 2.2.82.64-.18 1.32-.27 "
            "2-.27.68 0 1.36.09 2 .27 1.53-1.04 2.2-.82 2.2-.82.44 1.1.16 1.92.08 2.12.51.56.82 "
            "1.27.82 2.15 0 3.07-1.87 3.75-3.65 3.95.29.25.54.73.54 1.48 0 1.07-.01 1.93-.01 "
            "2.2 0 .21.15.46.55.38A8.013 8.013 0 0016 8c0-4.42-3.58-8-8-8z\"></path></svg>",
            "class": "",
        },
    ],
}

# Icons of the sections of the navigation, from the Octicons that sphinx-design includes
section_icons = {
    "Getting started": "rocket",
    "Concepts": "light-bulb",
    "Guides": "book",
    "Examples": "play",
    "Reference": "code-square",
}

# Modules in the order of their layers, see engine/README.md
module_groups = {
    "Foundation": ["common", "ecs", "core"],
    "Services": ["platform", "assets", "debug"],
    "Systems": ["animation", "physics", "particles", "render"],
}

# The guide that explains each module, linked from the top of its API page
module_guides = {
    "common": "guides/json",
    "ecs": "concepts/ecs",
    "core": "concepts/application",
    "platform": "guides/platform",
    "assets": "guides/assets",
    "debug": "guides/debug",
    "animation": "guides/animation",
    "physics": "guides/physics",
    "particles": "guides/particles",
    "render": "guides/rendering",
}


def leading_comment(text):
    """Returns the plain comment at the top of a file, which describes the module."""
    lines = []
    for line in text.splitlines():
        if not line.startswith("//") or line.startswith("///"):
            break
        lines.append(line.removeprefix("//").strip())
    return " ".join(lines)


def module_name(text):
    """Returns the name in the `export module` line, such as ember.ecs:world."""
    return re.search(r"^export module ([\w.:]+);", text, re.MULTILINE).group(1)


def has_doc_comment(element):
    return any(
        "".join(element.find(tag).itertext()).strip()
        for tag in ("briefdescription", "detaileddescription")
        if element.find(tag) is not None
    )


def location(element):
    """Returns the name of the file an element is declared in, without the folder, and the
    line."""
    found = element.find("location")
    return Path(found.get("file")).name, int(found.get("line", 0))


def read_declarations(xml_folder):
    """Returns the documented declarations of every interface file, in the order they appear
    in it: {file name: [(line, directive, argument)]}.

    Namespaces, private members and declarations without a doc comment are left out, so the
    API pages show only the public API. Members are shown by the directive of their class,
    which shows only the documented public ones."""
    xml_folder = Path(xml_folder)
    index = ET.parse(xml_folder / "index.xml").getroot()
    compounds = {
        compound.get("refid"): ET.parse(xml_folder / f"{compound.get('refid')}.xml")
        .getroot()
        .find("compounddef")
        for compound in index.findall("compound")
        if compound.get("kind") in ("class", "struct", "union", "concept", "namespace")
    }
    nested = {
        inner.get("refid")
        for compound in compounds.values()
        if compound.get("kind") != "namespace"
        for inner in compound.findall("innerclass")
    }

    declarations = defaultdict(list)
    for refid, compound in compounds.items():
        kind = compound.get("kind")
        if kind != "namespace":
            if refid not in nested and has_doc_comment(compound):
                file, line = location(compound)
                name = compound.findtext("compoundname")
                declarations[file].append((line, f"doxygen{kind}", name))
            continue
        namespace = compound.findtext("compoundname")
        members = [m for m in compound.iter("memberdef") if has_doc_comment(m)]
        names = [m.findtext("name") for m in members]
        for member in members:
            directive = {
                "function": "doxygenfunction",
                "enum": "doxygenenum",
                "typedef": "doxygentypedef",
                "variable": "doxygenvariable",
            }.get(member.get("kind"))
            if directive is None:
                continue
            name = member.findtext("qualifiedname") or f"{namespace}::{member.findtext('name')}"
            # Overloads are told apart by their parameters
            if directive == "doxygenfunction" and names.count(member.findtext("name")) > 1:
                name += member.findtext("argsstring")
            file, line = location(member)
            declarations[file].append((line, directive, name))
    for entries in declarations.values():
        entries.sort()
    return declarations


def file_section(path, level, declarations):
    """Returns the heading of an interface file and the directives of its declarations."""
    # Doxygen identifies the files by their name without the folder, so the names of all
    # interface files must differ
    same_name = [p for p in (root / "engine").glob(f"**/{path.name}") if "tests" not in p.parts]
    if len(same_name) != 1:
        raise RuntimeError(f"several interface files are called {path.name}")
    lines = [f"{'#' * level} {module_name(path.read_text())}\n"]
    for _, directive, argument in declarations[path.name]:
        is_class = directive in ("doxygenclass", "doxygenstruct", "doxygenunion")
        options = ":members:\n" if is_class else ""
        lines.append(f"```{{{directive}}} {argument}\n{options}```\n")
    return "\n".join(lines)


def module_page(name, folder, declarations):
    """Returns the API page of a module: its primary interface first, then the partitions,
    and the partitions in subfolders grouped under the name of the subfolder."""
    primary = folder / f"{name}.cppm"
    source = folder.relative_to(root).as_posix()
    namespace = "ember" if name == "common" else f"ember::{name}"
    lines = [
        f"# ember.{name}\n",
        leading_comment(primary.read_text()) + "\n",
        f"```cpp\nimport ember.{name};\n```\n",
        ":::{container} ember-api-meta\n"
        f"- **Namespace** `{namespace}`\n"
        f"- **Guide** {{doc}}`/{module_guides[name]}`\n"
        f"- **Source** [`{source}/`]({repository}/tree/main/{source})\n"
        ":::\n",
    ]
    files = [primary] + sorted(p for p in folder.glob("*.cppm") if p != primary)
    lines += [file_section(p, 2, declarations) for p in files if declarations[p.name]]
    for subfolder in sorted(p for p in folder.iterdir() if p.is_dir()):
        aggregate = subfolder / f"{subfolder.name}.cppm"
        if not aggregate.exists():
            continue
        lines.append(f"## {subfolder.name.capitalize()}\n")
        lines.append(leading_comment(aggregate.read_text()) + "\n")
        files = sorted(p for p in subfolder.glob("*.cppm") if p != aggregate)
        lines += [file_section(p, 3, declarations) for p in files if declarations[p.name]]
    return "\n".join(lines)


def find_module_folder(name):
    found = [p.parent for p in (root / "engine").glob(f"**/{name}/{name}.cppm")]
    if len(found) != 1:
        raise RuntimeError(f"cannot find the folder of module {name}")
    return found[0]


def write_if_changed(path, text):
    # Unchanged files keep their time, so Sphinx does not rebuild their pages
    if not path.exists() or path.read_text() != text:
        path.write_text(text)


def generate_api_pages(app):
    declarations = read_declarations(breathe_projects["ember"])
    api = site / "api"
    api.mkdir(exist_ok=True)
    index = [
        "# API reference\n",
        "Every public type and function of the engine, generated from the doc comments in the "
        "module interfaces. One page per C++ module, with a section for each interface "
        "partition. A game imports the modules it uses, for example `import ember.ecs;`; "
        "everything is in the namespace `ember::<module>`, except `ember.common`, which uses "
        "`ember`.\n",
        "Modules are listed by layer: a module only depends on modules of the layers above it "
        "(see {doc}`/concepts/architecture`).\n",
    ]
    for group, names in module_groups.items():
        index.append(f"## {group}\n")
        index.append("| Module | Contents |\n|---|---|")
        for name in names:
            folder = find_module_folder(name)
            description = leading_comment((folder / f"{name}.cppm").read_text())
            index.append(f"| {{doc}}`ember.{name} <{name}>` | {description} |")
            write_if_changed(api / f"{name}.md", module_page(name, folder, declarations))
        index.append("")
    index.append("```{toctree}\n:hidden:\n")
    for names in module_groups.values():
        index.extend(names)
    index.append("```\n")
    write_if_changed(api / "index.md", "\n".join(index))


class FunctionPointerMembers(logging.Filter):
    """Drops the warning that Sphinx cannot parse data members that are function pointers,
    such as `ecs::ComponentInfo::to_json`, as Breathe writes them. They are shown with their
    description anyway, only without a link target, and the build can still fail on every
    other warning."""

    def filter(self, record):
        message = record.getMessage()
        return not (message.startswith("Error in declarator") and "(*)" in message)


# Doxygen 1.18 writes the requires expression of a concept in an element that Breathe does not
# know yet. Breathe skips it with this warning and shows the concept with its description.
warnings.filterwarnings("ignore", message=r'.*unexpected element "conceptparts"')


def tidy_contents_entries(app, doctree):
    """Keeps "On this page" short: classes, enums and free functions are listed by their names
    without namespaces, and their members are left out, because the page shows them right
    below. Runs before Sphinx collects the entries."""
    for description in doctree.findall(addnodes.desc):
        parent = description.parent
        while parent is not None and not isinstance(parent, addnodes.desc):
            parent = parent.parent
        if parent is not None:
            description["no-contents-entry"] = True
            continue
        for signature in description.findall(addnodes.desc_signature):
            if signature.get("_toc_name"):
                signature["_toc_name"] = signature["_toc_name"].split("::")[-1]


# The label in the header of a declaration, by its object type in the C++ domain
declaration_kinds = {
    "class": "class",
    "struct": "struct",
    "union": "union",
    "concept": "concept",
    "enum": "enum",
    "enum-class": "enum",
    "enum-struct": "enum",
    "function": "function",
    "var": "variable",
    "type": "type",
}

# Keywords in front of a name that only repeat the label, by object type
kind_keywords = {
    "class": {"class"},
    "struct": {"struct"},
    "union": {"union"},
    "concept": {"concept"},
    "enum": {"enum"},
    "enum-class": {"enum", "class"},
    "enum-struct": {"enum", "struct"},
    "enumerator": {"enumerator"},
}


def tidy_signature(signature, objtype):
    """Removes the namespace and the keywords that repeat the kind in front of the name of a
    signature, and marks the name, so it stands out in the header."""
    names = list(signature.findall(addnodes.desc_name))
    if not names:
        return
    # In a template the parameters come first, so the declared name is the last one
    name = names[-1]
    name["classes"].append("ember-name")
    parent = name.parent
    keywords = kind_keywords.get(objtype, set())
    removed, spaces = [], []
    for node in reversed(parent.children[: parent.index(name)]):
        if isinstance(node, addnodes.desc_addname):
            removed.append(node)
        elif isinstance(node, addnodes.desc_sig_space):
            spaces.append(node)
        elif isinstance(node, addnodes.desc_sig_keyword) and node.astext() in keywords:
            removed += spaces + [node]
            spaces = []
        else:
            break
    for node in removed:
        parent.remove(node)


def tidy_declarations(app, doctree):
    """Gives every declaration at the top of a section a label with its kind, such as struct
    or function, in place of the keywords and the namespace in front of its name. The page
    states the namespace once at the top."""
    for description in doctree.findall(addnodes.desc):
        if description.get("domain") != "cpp":
            continue
        objtype = description.get("objtype")
        parent = description.parent
        while parent is not None and not isinstance(parent, addnodes.desc):
            parent = parent.parent
        top_level = parent is None
        for signature in description.children:
            if not isinstance(signature, addnodes.desc_signature):
                continue
            tidy_signature(signature, objtype)
            if top_level and objtype in declaration_kinds:
                label = declaration_kinds[objtype]
                signature.insert(
                    0, nodes.inline("", label, classes=["ember-kind", f"ember-kind-{label}"])
                )


def add_section_icons(app, pagename, templatename, context, doctree):
    """Puts an icon in front of the caption of every section of the navigation."""
    tree = context.get("furo_navigation_tree")
    if not tree:
        return
    for caption, icon in section_icons.items():
        svg = get_octicon(icon, height="1.1em", classes=["ember-section-icon"])
        tree = tree.replace(
            f'<span class="caption-text">{caption}</span>',
            f'<span class="caption-text">{svg}{caption}</span>',
        )
    context["furo_navigation_tree"] = tree


def setup(app):
    app.add_lexer("cpp", EmberCppLexer)
    app.add_lexer("c++", EmberCppLexer)
    app.connect("builder-inited", generate_api_pages)
    # Sphinx collects the entries at the default priority 500
    app.connect("doctree-read", tidy_contents_entries, priority=400)
    app.connect("doctree-read", tidy_declarations)
    # After Furo, which builds the navigation in the same event at the default priority
    app.connect("html-page-context", add_section_icons, priority=900)
    # First in the list, so the warning is dropped before -W counts it as an error
    for handler in logging.getLogger("sphinx").handlers:
        handler.filters.insert(0, FunctionPointerMembers())
