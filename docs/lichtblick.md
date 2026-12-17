# Visualisation with Lichtblick

[Lichtblick](https://github.com/lichtblick-suite/lichtblick) is an open-source tool for visualising robotics data (a community fork of Foxglove Studio). We use it to look at the stack's ROS 2 topics, such as position, attitude, battery and RC, either live while the stack runs or afterwards from a recorded rosbag.

Lichtblick does not speak ROS 2 directly. Instead, [foxglove_bridge](https://github.com/foxglove/foxglove-sdk/tree/main/ros/src/foxglove_bridge) runs as a ROS node next to the stack and serves all topics over a WebSocket. Lichtblick connects to that WebSocket.

```
dev container (host networking)                      your PC
┌──────────────────────────────────────────┐         ┌────────────┐
│ ┌────────┐  ROS 2  ┌─────────────────┐   │WebSocket│            │
│ │ MAVROS │◀───────▶│ foxglove_bridge │◀──┼─────────┼▶ Lichtblick│
│ │ + stack│  (DDS)  │                 │   │tcp:8765 │            │
│ └────────┘         └─────────────────┘   │         └────────────┘
└──────────────────────────────────────────┘
```

foxglove_bridge is already installed in the [dev container](../docker/README.md). Lichtblick runs on your PC, outside any container.

## Installing Lichtblick

Download the desktop app from the [Lichtblick releases page](https://github.com/lichtblick-suite/lichtblick/releases): open **Assets** under the latest release and download the file for your OS. On Ubuntu, download the `.deb` file and install it from the folder you saved it to:

```bash
sudo apt install ./lichtblick-<version>-linux-amd64.deb
```

## Live connection to the stack

1. Start the simulation and the stack as described in the [simulation README](../sim/README.md). [stack.launch.py](../ros2_ws/launch/stack.launch.py) starts foxglove_bridge by default (launch argument `lichtblick:=true`), so no extra step is needed.
2. Open Lichtblick and choose **Open connection → Foxglove WebSocket**.
3. Enter the bridge's address and click **Open**:

   | Where the stack runs | WebSocket URL |
   | --- | --- |
   | Same PC as Lichtblick | `ws://localhost:8765` |
   | Raspberry Pi (or another machine) | `ws://<pi_hostname>.local:8765` or `ws://<pi_ip>:8765` |

4. Add panels (e.g. **Plot**, **Raw Messages**, **Map**, **3D**) and pick topics from the `/mavros/...` namespace.

To start foxglove_bridge on its own, without the stack's launch file:

```bash
ros2 launch foxglove_bridge foxglove_bridge_launch.xml
```

> **Note:** `ros2 launch` needs both the package and the launch file name. `ros2 launch foxglove_bridge` alone fails with `file 'None' was not found`.

Don't start a second bridge while the stack is running: port `8765` is already taken and the second one fails. To skip the bridge in the stack (e.g. to save resources on the Pi), launch with `lichtblick:=false`.

### Connecting to the Raspberry Pi

The dev container uses host networking, so the bridge's port `8765` is open directly on the Pi. Checks if Lichtblick can't connect:

- **Name resolution:** `<pi_hostname>.local` needs avahi-daemon on both machines (see [Container setup](../docker/README.md#container-setup)). Check with `getent hosts <pi_hostname>.local`, or use the IP instead.
- **Bandwidth:** over WiFi, high-rate topics (e.g. `/mavros/imu/data_raw`) can lag. Only subscribe to the topics your panels need. Lichtblick only receives the topics that open panels use.

> **Note:** Over an Ethernet cable, the connection may drop at regular intervals. To restore it, unplug the cable and plug it back in.
