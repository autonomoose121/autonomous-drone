#!/usr/bin/env bash

set -euo pipefail

export HOST_UID=$(id -u) HOST_GID=$(id -g)

REPO_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"

docker compose -f "$REPO_ROOT/docker/compose.yaml" "$@"







