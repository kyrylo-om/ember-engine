#!/usr/bin/env bash
# Builds the documentation site: Doxygen reads the doc comments of the module interfaces, then
# Sphinx builds the guides and the API pages. Any warning fails the build.
#
# Usage: docs/site/build.sh [output folder]
#   output folder   where the site and Doxygen's XML go (default: build/docs)
#
# Needs Doxygen and the Python packages in docker/docs-requirements.txt, which the development
# container has: ./docker.sh docs/site/build.sh
set -euo pipefail

cd "$(dirname "$0")/../.."
output="$(realpath -m "${1:-build/docs}")"
mkdir -p "${output}"

# The Doxyfile has the settings; only the output folder depends on the call
(cat docs/site/Doxyfile; echo "OUTPUT_DIRECTORY = ${output}") | doxygen -

EMBER_DOXYGEN_XML="${output}/xml" python3 -m sphinx --fail-on-warning --keep-going \
    --builder html --quiet docs/site "${output}/html"

echo "Built ${output}/html/index.html"
