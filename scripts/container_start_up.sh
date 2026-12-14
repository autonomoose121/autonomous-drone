#!/usr/bin/env bash
#
# Thin wrapper around `docker compose` for this project's containers.
#
# - Exports the host user's UID/GID (HOST_UID, HOST_GID) so the container
#   user matches the host user, keeping file ownership on bind mounts correct.
# - Exports the host's video/render group IDs (VIDEO_GID, RENDER_GID) so the
#   sim container can use the GPU (/dev/dri) for FlightGear.
# - Resolves the repo root so the script works from any directory.
# - Picks the compose file:
#     default  docker/compose.yaml      (dev container, service: drone-docker)
#     --sim    sim/docker/compose.yaml  (ArduPilot SITL, service: sim-docker)
#   --sim is only recognised as the first argument and is not passed on.
# - Forwards all remaining arguments straight to `docker compose`.
#
# Usage:
#   ./scripts/container_start_up.sh up -d --build              # build and start the dev container
#   ./scripts/container_start_up.sh exec drone-docker bash     # open a shell in the running dev container
#   ./scripts/container_start_up.sh down                       # stop and remove the dev container
#
#   ./scripts/container_start_up.sh --sim run --rm sim-docker  # run SITL (add --build to rebuild first);
#                                                              # Ctrl+C in that terminal stops and removes it
#   ./scripts/container_start_up.sh --sim down                 # stop and remove the sim container from another terminal
#

set -euo pipefail

export HOST_UID=$(id -u) HOST_GID=$(id -g)

REPO_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"

COMPOSE_PATH="$REPO_ROOT/docker/compose.yaml"

for arg in "$@"; do
    case ${arg} in
        --sim) 
            COMPOSE_PATH="$REPO_ROOT/sim/docker/compose.yaml"
            export VIDEO_GID=$(getent group video | cut -d: -f3)
            export RENDER_GID=$(getent group render | cut -d: -f3)
            shift
            break;;
        *) break;;
    esac
done

docker compose -f "${COMPOSE_PATH}" "$@"
