# Contributing

Ember is developed on `main` with small commits that build without warnings and pass the tests.
Read the conventions before writing code:

- [Coding conventions](https://github.com/kyrylo-om/ember-engine/blob/main/docs/conventions/coding.md):
  style, naming, errors, documentation and comments.
- [Workflow and git](https://github.com/kyrylo-om/ember-engine/blob/main/docs/conventions/workflow.md):
  commits, commit messages and module scopes.
- [Engine modules](https://github.com/kyrylo-om/ember-engine/blob/main/engine/README.md): the
  layers, the dependencies between modules and how to add one.

## This documentation

The site has two parts:

- **Guides**, the pages written in Markdown in
  [`docs/site/`](https://github.com/kyrylo-om/ember-engine/tree/main/docs/site). Code shown from
  the examples is included from their source files, so it is always the code that builds.
- **The API reference**, generated from the doc comments (`///`) in the module interfaces.
  Documenting the public API, as the coding conventions require, is all it takes to appear
  there; a new module or partition gets its page or section automatically.

[Doxygen](https://www.doxygen.nl) reads the doc comments, [Breathe](https://breathe.readthedocs.io)
turns its output into pages, and [Sphinx](https://www.sphinx-doc.org) with the
[Furo](https://pradyunsg.me/furo/) theme builds the site. Build it in the development container:

```console
$ ./docker.sh docs/site/build.sh
```

The site is written to `build/docker/docs/html/`; open `index.html` in a browser. The build
fails on any warning, such as a broken link or a listing whose code has moved, so fix those
before pushing. Every push to `main` builds the site and publishes it on GitHub Pages.
