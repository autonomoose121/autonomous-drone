# Docker for Simulation

ArduPilot SITL runs in its own Docker container, separate from the [dev container](../../docker/README.md). It builds ArduCopter for the `sitl` board and starts it with MAVProxy. For what the simulation is for and how to use it, see the [simulation README](../README.md). The container is defined by:

| File | Purpose |
| --- | --- |
| [Dockerfile](Dockerfile) | Builds the image: Ubuntu 24.04, creates a non-root user (`ap`) with passwordless `sudo`, clones ArduPilot at `AP_TAG` and builds ArduCopter SITL |
| [compose.yaml](compose.yaml) | Builds and runs the `sim-docker` service (image `sim-drone:latest`) |
| [container_start_up.sh](../../scripts/container_start_up.sh) | Wrapper around `docker compose`; pass `--sim` to use this compose file |

## Running SITL

Open up the terminal in your PC (not the container!) and use the start-up script with `--sim` as the **first** argument. It sets `HOST_UID`/`HOST_GID` to your host user's IDs and passes the remaining arguments straight to `docker compose`. Run it from anywhere.

```bash
# Allow the container to open windows on your display (once per host session)
xhost +local:

# Build (if needed) and run SITL in the foreground
./scripts/container_start_up.sh --sim run --rm --build sim-docker

# Run SITL without rebuilding
./scripts/container_start_up.sh --sim run --rm sim-docker
```

This starts a simulated ArduCopter with the MAVProxy console and map windows. Press `Ctrl+C` in that terminal to stop SITL and remove the container. From another terminal you can also run:

```bash
./scripts/container_start_up.sh --sim down
```

> **Note:** The first build takes a while: it clones ArduPilot with all submodules, installs its prerequisites and compiles ArduCopter. Later builds use the Docker cache unless the `Dockerfile` or `AP_TAG` changes.

For MAVProxy commands and connecting the autonomous stack to SITL, see the [simulation README](../README.md).

## Container setup

- **ArduPilot version:** set by the `AP_TAG` build arg (default `Copter-4.7.3`). Override it from the host and rebuild:
  ```bash
  AP_TAG=Copter-4.6.3 ./scripts/container_start_up.sh --sim build
  ```
- **No repo mount:** unlike the dev container, the repository is not mounted. ArduPilot lives inside the image at `/home/ap/ardupilot` (also the working directory), and changes made there are lost when the container is removed.
- **Networking:** `network_mode: host` and `ipc: host`, so the SITL ports are reachable from the host and the dev container on `127.0.0.1`.
- **GUIs:** the X11 socket and `DISPLAY` are passed through so the MAVProxy console and map can open windows. If they fail to open, run `xhost +local:` on the host first.
- **User:** the `ap` user's UID/GID match your host user (via `HOST_UID`/`HOST_GID`), and it is in the `dialout` group.
