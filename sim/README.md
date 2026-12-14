# Simulation

The simulation enables the testing of the autonomous stack independent of the hardware. ArduPilot SITL (Software In The Loop) runs ArduCopter as a simulated flight controller, and the stack talks to it over MAVLink through MAVROS, the same way it would talk to the real flight controller.

```
dev container                                    sim container
┌───────────────────────────────────────┐        ┌──────────────────────────┐
│ ┌────────────┐  ROS 2  ┌────────────┐ │MAVLink │ ┌─────────────────┐      │
│ │ autonomous │◀───────▶│   MAVROS   │◀┼────────┼▶│ ArduCopter SITL │      │
│ │   stack    │  (DDS)  │            │ │tcp:5762│ └─────────────────┘      │
│ └────────────┘         └────────────┘ │        │    ▲            │        │
└───────────────────────────────────────┘        │    │ MAVLink    │ FDM    │
                                                 │    │ tcp:5760   │ (UDP)  │
                                                 │    ▼            ▼        │
                                                 │ ┌────────┐  ┌──────────┐ │
                                                 │ │MAVProxy│  │FlightGear│ │
                                                 │ │console/│  │ 3D view  │ │
                                                 │ │  map   │  │          │ │
                                                 │ └────────┘  └──────────┘ │
                                                 └──────────────────────────┘
```

Unfotunately the ArduPilot SITL only provides 2D maps for visualization. To get around this issue FlighGear has been integrated into the stack. Flightgear is supported by SITL and does nothing apart from providing a 3D visualization of the ArduPilot SITL. It does not enhace the existing physics or provide any extra feedback whatsoever to ArduPilot SITL.

SITL runs in its own Docker container. See [docker/README.md](docker/README.md) for how it is built and configured.

## Quick start

From a terminal on your PC (not inside a container) run the following commands from the repo root:

```bash
# Allow the container to open windows on your display (once per host session)
# (This command can technically be run anywhere in the host pc)
xhost +local:

# Run SITL in the foreground (add --build to rebuild the image first)
./scripts/container_start_up.sh --sim run --rm sim-docker
```

This runs [sim_launch.sh](scripts/sim_launch.sh), which starts a simulated ArduCopter at Keflavík airport (BIKF) and opens three windows: the MAVProxy console, the map and the FlightGear 3D view. Press `Ctrl+C` to stop everything. See [docker/README.md](docker/README.md#running-sitl) for more options.

## Basic MAVProxy commands

Type these at the MAVProxy prompt (e.g. `STABILIZE>`) in the terminal where SITL is running:

| Command | What it does |
| --- | --- |
| `mode GUIDED` | Switch flight mode (others: `STABILIZE`, `LOITER`, `AUTO`, `LAND`, `RTL`) |
| `arm throttle` | Arm the motors |
| `takeoff 10` | Take off to 10 m (needs `GUIDED` mode and armed motors) |
| `mode LAND` | Land at the current position |
| `mode RTL` | Return to the launch point and land |
| `disarm` | Disarm the motors |
| `param show <NAME>` | Show a parameter's value (wildcards work, e.g. `param show ARMING*`) |
| `param set <NAME> <VALUE>` | Change a parameter |

> **Note:** Arming fails until the pre-arm checks pass (e.g. GPS lock), which takes a few seconds after startup. Send `takeoff` soon after arming: the copter disarms itself if it stays on the ground for about 10 seconds.

## Connecting the stack to SITL

SITL listens for MAVLink on TCP ports on the host (the sim container uses host networking):

| Port | SITL serial | Used by |
| --- | --- | --- |
| `5760` | `SERIAL0` | MAVProxy (started by `sim_vehicle.py`) |
| `5762` | `SERIAL1` | MAVROS |
| `5763` | `SERIAL2` | Unused, free for another MAVLink client |

With SITL running, start your autonomous stack (containing MAVROS) from inside the [dev container](../docker/README.md):

```bash
# (Run this command from the repo root)
./scripts/stack_sitl_connect.sh -f <path_to_launch_file>

# e.g. MAVROS + the test node
./scripts/stack_sitl_connect.sh -f ros2_ws/launch/test_launch.py
```

The [script](../scripts/stack_sitl_connect.sh) launches the nodes according to the launch file and waits until MAVROS reports a connection to the autopilot, then requests all telemetry streams at 10 Hz (SITL does not send every stream by default).

> **Note:** Always start the simulation before running the autonomous stack. Otherwise MAVROS has nothing to connect to, and the script gives up after about 60 seconds.
