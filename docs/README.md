# Documentation

| Path                      | Contents                                         |
|---------------------------|--------------------------------------------------|
| `conventions/coding.md`   | Code style, naming, documentation and comments   |
| `conventions/workflow.md` | Git workflow and commit messages                 |
| `design/`                 | Architecture and design decisions                |
| `site/`                   | Documentation site: guides and the API reference |
| `report/`                 | Project report (IEEE paper, LaTeX)               |
| `personal/`               | Your own notes and AI context, never committed   |

The report is `report/report.pdf`. To build it again, run `latexmk` in `report/`.

The documentation site is published at <https://kyrylo-om.github.io/ember-engine/> on every
push to `main`. Its guides are the Markdown files in `site/`; the API reference is generated
from the doc comments in the module interfaces. To build it locally, run
`./docker.sh docs/site/build.sh` and open `build/docker/docs/html/index.html`.
