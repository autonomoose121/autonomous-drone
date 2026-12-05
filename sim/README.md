# Simulation

The simulation enables the testing of the autonomous stack independent of the hardware. ArduPilot SITL (Software In The Loop) runs ArduCopter as a simulated flight controller, and the stack talks to it over MAVLink through MAVROS, the same way it would talk to the real flight controller.

```
dev container                                    sim container
┌───────────────────────────────────────┐        ┌─────────────────────┐
│ ┌────────────┐  ROS 2  ┌────────────┐ │MAVLink │ ┌─────────────────┐ │
│ │ autonomous │◀───────▶│   MAVROS   │◀┼────────┼▶│ ArduCopter SITL │ │
│ │   stack    │  (DDS)  │            │ │tcp:5762│ └─────────────────┘ │
│ └────────────┘         └────────────┘ │        │          ▲          │
└───────────────────────────────────────┘        │          │ MAVLink  │
                                                 │          │ tcp:5760 │
                                                 │          ▼          │
                                                 │ ┌─────────────────┐ │
                                                 │ │    MAVProxy     │ │
                                                 │ │  (console/map)  │ │
                                                 │ └─────────────────┘ │
                                                 └─────────────────────┘
```

SITL runs in its own Docker container. See [docker/README.md](docker/README.md) for how it is built and configured.

## Quick start

From a terminal on your PC (not inside a container):

```bash
# Allow the container to open windows on your display (once per host session)
xhost +local:

# Run SITL in the foreground (add --build to rebuild the image first)
./scripts/container_start_up.sh --sim run --rm sim-docker
```

This starts a simulated ArduCopter with the MAVProxy console and map windows. Press `Ctrl+C` to stop it. See [docker/README.md](docker/README.md#running-sitl) for more options.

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
./scripts/stack_sitl_connect.sh -f <path_to_launch_file>
```

The [script](../scripts/stack_sitl_connect.sh) launches the nodes according to the launch file and waits until MAVROS reports a connection to the autopilot, then requests all telemetry streams at 10 Hz (SITL does not send every stream by default).

> **Note:** Always start the simulation before running the autonomous stack. Otherwise MAVROS has nothing to connect to, and the script gives up after about 60 seconds.
