#!/usr/bin/env bash
set -euo pipefail

usage() { echo "Usage: $0 -f <launch_file>" >&2; exit 1; }

LAUNCH_PATH=""
while [[ $# -gt 0 ]]; do
    case "$1" in
        -f)
            LAUNCH_PATH="${2:-}"
            [[ -n "${LAUNCH_PATH}" && -f "${LAUNCH_PATH}" ]] || { echo "Launch file missing or not found" >&2; exit 1; }
            shift 2
            ;;
        *) usage ;;
    esac
done
[[ -n "${LAUNCH_PATH}" ]] || usage

ros2 launch "${LAUNCH_PATH}" &
LAUNCH_PID=$!
trap 'kill "${LAUNCH_PID}" 2>/dev/null || true' EXIT

TIMEOUT=60
for ((i = 0; i < TIMEOUT; i++)); do
    CONNECTED=$(timeout 5 ros2 topic echo --once --field connected /mavros/state 2>/dev/null | awk 'NR==1 {print $1}' || true)
    [[ "${CONNECTED}" == "True" ]] && break
    sleep 1
done
[[ "${CONNECTED:-}" == "True" ]] || { echo "MAVROS did not connect within ${TIMEOUT}s" >&2; exit 1; }

ros2 service call /mavros/set_stream_rate mavros_msgs/srv/StreamRate \
    "{stream_id: 0, message_rate: 10, on_off: true}"

wait "${LAUNCH_PID}"