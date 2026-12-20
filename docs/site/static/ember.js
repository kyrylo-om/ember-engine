// Shows the site in the dark theme until the reader picks another one with the theme switch.
// Loaded in the head by templates/base.html, before Furo reads the stored choice at the start
// of the body.
if (localStorage.getItem("theme") === null) {
    localStorage.setItem("theme", "dark");
}
