# Autonomous Drone

An open-source autonomous drone with manual override, built by two students as a hobby project.

The project uses a Raspberry Pi 4 B as the companion computer, running an autonomous stack built on ROS 2. The Pi communicates over MAVLink with a flight controller running ArduPilot, which handles low-level flight control. A pilot can take over manually at any time via the RC transmitter.

> ⚠️ Early development. Nothing here is flight-ready yet.

## Tech stack

- **Companion computer (CC):** Raspberry Pi 4 B, ROS 2 Jazzy (in a Docker container based on Ubuntu 24.04)
- **Flight controller (FC):** Hardware (TBD) running ArduPilot (ArduCopter) firmware
- **Communication (CC ↔ FC):** MAVROS (ROS 2 ↔ MAVLink bridge)
- **Simulation:** ArduPilot SITL with FlightGear for 3D visualisation
- **Visualisation:** foxglove_bridge, so [Lichtblick](https://github.com/lichtblick-suite/lichtblick) can display ROS topics

## Repository structure

```
autonomous-drone/
├── docker/          # Dev container (ROS 2, MAVROS, foxglove_bridge)
├── docs/            # Design decisions, wiring notes, general documentation
├── ros2_ws/         # ROS 2 workspace for autonomous functionality
├── ardupilot/       # ArduPilot parameters, missions and config
├── sim/             # ArduPilot SITL + FlightGear
└── scripts/         # Helper scripts (e.g. container start-up)
```

## Getting started

1. Set up and start the dev container: see [docker/README.md](docker/README.md).
2. Run the simulation and connect the autonomous stack to it: see [sim/README.md](sim/README.md).
3. Visualise live or recorded data in Lichtblick: see [docs/lichtblick.md](docs/lichtblick.md).

## Contributing / workflow

We use a simple branching model:

```
feature/* ──PR──▶ develop ──PR──▶ main
```

- **`main`**: stable, tested state (*known-good*)
- **`develop`**: integration branch for ongoing work
- **`feature/*`, `fix/*`**: short-lived branches for individual tasks

`main` and `develop` are protected. All changes go through a pull request and need approval from the other team member.

## License

See [LICENSE](LICENSE).