# Docker for Simulation

ArduPilot SITL runs in its own Docker container, separate from the [dev container](../../docker/README.md). It builds ArduCopter for the `sitl` board and installs FlightGear for 3D visualisation. By default it runs [sim_launch.sh](../scripts/sim_launch.sh), which starts FlightGear and then SITL with MAVProxy. For what the simulation is for and how to use it, see the [simulation README](../README.md). The container is defined by:

| File | Purpose |
| --- | --- |
| [Dockerfile](Dockerfile) | Builds the image: Ubuntu 24.04, creates a non-root user (`ap`) with passwordless `sudo`, clones ArduPilot at `AP_TAG`, builds ArduCopter SITL and installs FlightGear |
| [compose.yaml](compose.yaml) | Builds and runs the `sim-docker` service (image `sim-drone:latest`). The build context is `sim/`, so the Dockerfile can copy in `scripts/sim_launch.sh` |
| [sim_launch.sh](../scripts/sim_launch.sh) | Default container command: starts FlightGear in the background, then SITL with the MAVProxy console and map. Extra arguments go to `sim_vehicle.py` |
| [container_start_up.sh](../../scripts/container_start_up.sh) | Wrapper around `docker compose`; pass `--sim` to use this compose file |

## Running SITL

Open up the terminal in your PC (not the container!) and use the start-up script with `--sim` as the **first** argument. It sets `HOST_UID`/`HOST_GID` to your host user's IDs and `VIDEO_GID`/`RENDER_GID` to your host's GPU group IDs, and passes the remaining arguments straight to `docker compose`. Run it from the repo root.

```bash
# Allow the container to open windows on your display (once per host session)
# (This command can technically be run anywhere in the host pc)
xhost +local:

# Build (if needed) and run SITL in the foreground
./scripts/container_start_up.sh --sim run --rm --build sim-docker

# Run SITL without rebuilding
./scripts/container_start_up.sh --sim run --rm sim-docker
```

This starts a simulated ArduCopter with the MAVProxy console, map and FlightGear windows. FlightGear's output is written to `/tmp/fgfs.log` inside the container. Press `Ctrl+C` in that terminal to stop SITL and FlightGear and remove the container. From another terminal you can also run:

```bash
./scripts/container_start_up.sh --sim down
```

> **Note:** The first build takes a while: it clones ArduPilot with all submodules, installs its prerequisites, compiles ArduCopter and downloads FlightGear with its data. Later builds use the Docker cache unless the `Dockerfile` or `AP_TAG` changes.

For MAVProxy commands and connecting the autonomous stack to SITL, see the [simulation README](../README.md).

## Container setup

- **ArduPilot version:** set by the `AP_TAG` build arg (default `Copter-4.7.3`). Override it from the host and rebuild:
  ```bash
  AP_TAG=Copter-4.6.3 ./scripts/container_start_up.sh --sim build
  ```
- **No repo mount:** unlike the dev container, the repository is not mounted. ArduPilot lives inside the image at `/home/ap/ardupilot` (also the working directory), and changes made there are lost when the container is removed. `sim_launch.sh` is copied into the image at build time, so rebuild after changing it.
- **Networking:** `network_mode: host` and `ipc: host`, so the SITL ports are reachable from the host and the dev container on `127.0.0.1`.
- **GUIs:** the X11 socket and `DISPLAY` are passed through so the MAVProxy console, map and FlightGear can open windows. If they fail to open, run `xhost +local:` on the host first.
- **GPU:** `/dev/dri` is passed through and the `ap` user is added to the host's `video` and `render` groups, so FlightGear can use hardware-accelerated rendering. The group IDs come from `VIDEO_GID`/`RENDER_GID`, which only the start-up script sets, so start the container with the script rather than plain `docker compose`.
- **D-Bus:** there is no D-Bus session in the container, so `DBUS_FATAL_WARNINGS=0` is set. Otherwise FlightGear aborts on a libdbus assertion.
- **User:** the `ap` user's UID/GID match your host user (via `HOST_UID`/`HOST_GID`), and it is in the `dialout` group.
