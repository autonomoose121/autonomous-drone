#!/usr/bin/env bash
#
# Thin wrapper around `docker compose` for this project's dev container.
#
# - Exports the host user's UID/GID (HOST_UID, HOST_GID) so the container
#   user matches the host user, keeping file ownership on bind mounts correct.
# - Resolves the repo root so the script works from any directory.
# - Forwards all arguments straight to `docker compose`, using
#   docker/compose.yaml.
#
# Usage:
#   ./scripts/container_start_up.sh up -d --build          # build and start
#   ./scripts/container_start_up.sh exec drone-docker bash # open a shell in the running container
#   ./scripts/container_start_up.sh down                   # stop and remove
#

set -euo pipefail

export HOST_UID=$(id -u) HOST_GID=$(id -g)

REPO_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"

COMPOSE_PATH="$REPO_ROOT/docker/compose.yaml"

for arg in "$@"; do
    case ${arg} in
        --sim) COMPOSE_PATH="$REPO_ROOT/sim/docker/compose.yaml"; shift; break;;
        *) break;;
    esac
done

docker compose -f "${COMPOSE_PATH}" "$@"
