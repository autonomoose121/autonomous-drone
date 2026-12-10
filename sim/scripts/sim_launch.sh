#!/usr/bin/env bash
set -eou pipefail

setsid Tools/autotest/fg_quad_view.sh --airport=BIKF  >/tmp/fgfs.log 2>&1 &
PID_FG=$!

cleanup() { kill -TERM -- -"${PID_FG}" 2>/dev/null || true; }    # Stop flight gear and all its child processes

trap cleanup EXIT 

Tools/autotest/sim_vehicle.py -v ArduCopter --console --map -l 63.9645,-22.6054,52,0 --enable-fgview "$@"