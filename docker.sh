#!/usr/bin/env bash
# Runs a command in the Ember development container: GCC 16 and the tools that CI uses, built
# from docker/Dockerfile. Works for any project that uses Ember, not only for this repository:
# run it from the project, and the project is mounted at its own path. Programs started in the
# container open their windows on this display, use the GPU and play sound.
#
# Usage: <path to Ember>/docker.sh [command...]
#   ./docker.sh cmake --workflow --preset debug    configure, build and run the tests
#   ./docker.sh ./run.sh                           build and run the sample game
#   ./docker.sh                                    open a shell in the container
#
# Inside the container build/ is build/docker/ of the project, so the container's compiler and
# a local one never share a build folder, and the CMake presets work unchanged.
set -euo pipefail

ember_root="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
project_root="$(git rev-parse --show-toplevel 2> /dev/null || pwd)"
image="ember-dev:gcc16"

# Docker caches the layers, so after the first run this only checks that the image is current.
# The tag is the one the Distrobox setup in the README uses, so both share the image.
docker build --quiet --tag "${image}" "${ember_root}/docker" > /dev/null

mkdir -p "${project_root}/build/docker"

options=(
    --rm
    --init
    # The files the command creates belong to the current user, not to root
    --user "$(id -u):$(id -g)"
    --env HOME=/tmp
    # The same path as on the host, so paths in compile_commands.json and in error messages
    # are also valid outside the container
    --volume "${project_root}:${project_root}"
    --volume "${project_root}/build/docker:${project_root}/build"
    --workdir "$(pwd)"
)

if [[ -t 0 && -t 1 ]]; then
    options+=(--interactive --tty)
fi

# Display: X11, which Wayland desktops also provide through XWayland. The X server listens on
# /tmp/.X11-unix and on an abstract socket of the host network. The abstract socket also works
# when Docker cannot see the host's /tmp, as with the snap package, and the host network gives
# the container the host name that the access cookies are issued for.
if [[ -n "${DISPLAY:-}" ]]; then
    options+=(--env DISPLAY --network host --volume /tmp/.X11-unix:/tmp/.X11-unix:ro
              # X11 clients share images with the server through shared memory
              --ipc host)
    if [[ -n "${XAUTHORITY:-}" && -f "${XAUTHORITY}" ]]; then
        options+=(--env XAUTHORITY=/tmp/.Xauthority --volume "${XAUTHORITY}:/tmp/.Xauthority:ro")
    fi
fi

# GPU: the render nodes, with the group that may open them
if [[ -d /dev/dri ]]; then
    options+=(--device /dev/dri)
    for node in /dev/dri/renderD* /dev/dri/card*; do
        if [[ -e "${node}" ]]; then
            options+=(--group-add "$(stat -c %g "${node}")")
        fi
    done
fi

# Sound: the PulseAudio socket, which PipeWire provides as well
pulse_socket="${XDG_RUNTIME_DIR:-/run/user/$(id -u)}/pulse/native"
if [[ -S "${pulse_socket}" ]]; then
    options+=(--env PULSE_SERVER=unix:/tmp/pulse.socket
              --volume "${pulse_socket}:/tmp/pulse.socket")
fi

if [[ $# -eq 0 ]]; then
    set -- bash
fi

exec docker run "${options[@]}" "${image}" "$@"
