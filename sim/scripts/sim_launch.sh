#!/usr/bin/env bash
#
# Default command of the sim container (see sim/docker/Dockerfile).
# Run from the ArduPilot checkout (/home/ap/ardupilot, the container's working dir).
#
# - Starts the FlightGear quad viewer in the background, in its own process
#   group (setsid) so it can be stopped together with its children.
#   Its output goes to /tmp/fgfs.log inside the container.
# - Runs ArduCopter SITL with the MAVProxy console and map at Keflavik
#   airport (BIKF), sending the vehicle state to FlightGear (--enable-fgview).
# - Passes any arguments on to sim_vehicle.py.
# - Stops FlightGear when SITL exits (including on Ctrl+C).
#
# Usage:
#   sim_launch.sh                 # default start
#

set -eou pipefail

setsid Tools/autotest/fg_quad_view.sh --airport=BIKF  >/tmp/fgfs.log 2>&1 &
PID_FG=$!

cleanup() { kill -TERM -- -"${PID_FG}" 2>/dev/null || true; }    # Stop flight gear and all its child processes

trap cleanup EXIT

# -l lat,lon,alt,heading: start position at BIKF, matching the FlightGear airport above
Tools/autotest/sim_vehicle.py -v ArduCopter --console --map -l 63.9645,-22.6054,52,0 --enable-fgview "$@"
