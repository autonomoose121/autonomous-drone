# Docker

The development environment runs in a Docker container based on the official `ros:jazzy` image. It is defined by:

| File | Purpose |
| --- | --- |
| [Dockerfile](Dockerfile) | Builds the image: ROS 2 Jazzy and creates a non-root user (`auto-drone`) with passwordless `sudo`|
| [compose.yaml](compose.yaml) | Builds and runs the `drone-docker` service (image `auto-drone:latest`) |
| [devcontainer.json](../.devcontainer/devcontainer.json) | Lets VS Code open the repo inside the container |
| [container_start_up.sh](../scripts/container_start_up.sh) | Wrapper around `docker compose` for use outside VS Code |

## Starting the container

If you are working locally (i.e. not on the Raspberry Pi), then there are two options:

### Option 1: VS Code Dev Container

1. Open the repository in VS Code.
2. Press `Ctrl+Shift+P` and run **Dev Containers: Rebuild and Reopen in Container**.

VS Code builds the image, starts the container and opens the repo at `/home/auto-drone/autonomous-drone` as the `auto-drone` user.

> **Note:** On Linux, Dev Containers changes the `auto-drone` user's UID/GID to match your host user (`updateRemoteUserUID`, on by default), so files created in the mounted repo are owned by you on the host.

### Option 2: Start-up script

The script sets `HOST_UID`/`HOST_GID` to your host user's IDs and passes all arguments straight to `docker compose`. Run it from the repo root.

```bash
# Build (if needed) and start the container in the background
./scripts/container_start_up.sh up -d --build

# Open a bash shell in the running container
./scripts/container_start_up.sh exec drone-docker bash

# Stop and remove the container
./scripts/container_start_up.sh down
```

> **Note:** On the Raspberry Pi, use this option. [Option 1](#option-1-vs-code-dev-container) is not supported there: VS Code is not set up on the Pi, and running it would strain the Pi's limited RAM.

## Container setup

- **Repo mount:** the repository root is mounted at `/home/auto-drone/autonomous-drone` (also the working directory). Changes are shared with the host in both directions.
- **Networking:** `network_mode: host`, `ipc: host` and `pid: host` so ROS 2 / DDS discovery works with the host and other machines on the network.
- **mDNS (`.local` names):** the image includes `libnss-mdns`, and the host's `/run/avahi-daemon` directory (which holds avahi-daemon's socket) is mounted, so the container can resolve names such as `<hostname>.local` (e.g. in a MAVROS `fcu_url`). This requires avahi-daemon to be running on the host (`systemctl status avahi-daemon`).
- **ROS domain:** `ROS_DOMAIN_ID=89`, to avoid clashing with other ROS 2 systems on the same network.
- **GUIs:** the X11 socket and `DISPLAY` are passed through so tools like RViz and Gazebo can open windows. You may need to allow local connections on the host first:
  ```bash
  xhost +local:
  ```
- **SSH:** the host's SSH agent is forwarded, so `git` over SSH works inside the container. This requires `SSH_AUTH_SOCK` to be set on the host.
- **Devices:** the container runs with `privileged: true` and the host's `/dev` is mounted, so serial/USB links to the flight controller (e.g. `/dev/ttyACM0`, `/dev/ttyAMA0`) are visible, including devices plugged in after the container starts.
- **Serial permissions:** the `auto-drone` user is in the `dialout` group (GID 20, same as on Ubuntu and Raspberry Pi OS hosts), so it can open serial devices without `sudo`.

## Adding dependencies

Add install steps to the [Dockerfile](Dockerfile) between the marked blocks:

- **Root privileges** (e.g. `apt-get install`): in the `ADD DEPENDENCIES NEEDING ROOT PRIVILEGES` block.
- **User privileges** (e.g. `pip install --user`, user config): in the `ADD DEPENDENCIES NEEDING USER PRIVILEGES` block.

Then rebuild the image with either option above (`--build` for the script).
