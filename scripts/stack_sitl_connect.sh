#!/usr/bin/env bash
# Starts MAVROS against ArduPilot SITL via a ROS 2 launch file, waits until
# MAVROS reports a connection to the autopilot, then asks the autopilot to
# stream all telemetry groups so MAVROS receives data on every topic.
#
# Usage: stack_sitl_connect.sh -f <launch_file> [launch_arg:=value ...]
#
# -f must come first. Everything after the launch file path is passed
# unchanged to `ros2 launch`, e.g. fcu_url:=tcp://<hostname>.local:5762.

set -euo pipefail

usage() { echo "Usage: $0 -f <launch_file> [launch_arg:=value ...]" >&2; exit 1; }

# --- Argument parsing --------------------------------------------------------
# -f <launch_file>: path to the ROS 2 launch file that starts MAVROS. It must
# be the first argument; parsing stops after it and the remaining arguments
# are kept in "$@" for `ros2 launch`.
LAUNCH_PATH=""
while [[ $# -gt 0 ]]; do
    case "$1" in
        -f)
            LAUNCH_PATH="${2:-}"
            # Fail early if no path was given or the file does not exist.
            [[ -n "${LAUNCH_PATH}" && -f "${LAUNCH_PATH}" ]] || { echo "Launch file missing or not found" >&2; exit 1; }
            shift 2
            # Stop here: whatever is left are launch arguments.
            break
            ;;
        *) usage ;;
    esac
done
# -f is mandatory.
[[ -n "${LAUNCH_PATH}" ]] || usage

# --- Start MAVROS ------------------------------------------------------------
# Run the launch in the background so this script can keep going and
# configure the stream rate once MAVROS is connected.
ros2 launch "${LAUNCH_PATH}" "${@}" &
LAUNCH_PID=$!

# Make sure the launch process is stopped whenever this script exits
# (normal exit, error under `set -e`, or a timeout below).
trap 'kill "${LAUNCH_PID}" 2>/dev/null || true' EXIT

# --- Wait for the MAVROS <-> SITL connection ---------------------------------
# Poll /mavros/state until its `connected` field is True. Each attempt reads
# one message (giving up after 5s) and keeps only the value from the first
# line of output. `|| true` stops a failed attempt from ending the script.
# Note: TIMEOUT is a wall-clock limit in seconds; each attempt is capped at
# 5s, or at the time remaining if that is less.
TIMEOUT=60
DEADLINE=$((SECONDS + TIMEOUT))
CONNECTED=""
while (( SECONDS < DEADLINE )); do
    REMAINING=$((DEADLINE - SECONDS))
    CONNECTED=$(timeout "$(( REMAINING < 5 ? REMAINING : 5 ))" ros2 topic echo --once --field connected /mavros/state 2>/dev/null | awk 'NR==1 {print $1}' || true)
    [[ "${CONNECTED}" == "True" ]] && break
    sleep 1
done
[[ "${CONNECTED}" == "True" ]] || { echo "MAVROS did not connect within ${TIMEOUT}s" >&2; exit 1; }

# --- Request telemetry -------------------------------------------------------
# SITL does not send every telemetry group by default. stream_id 0 means
# "all streams"; ask for all of them at 10 Hz.
ros2 service call /mavros/set_stream_rate mavros_msgs/srv/StreamRate \
    "{stream_id: 0, message_rate: 10, on_off: true}"

# Keep the script (and so the container/process) in the foreground until
# the launch exits.
wait "${LAUNCH_PID}"
