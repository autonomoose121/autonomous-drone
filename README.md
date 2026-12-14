# Autonomous Drone

An open-source autonomous drone with manual override, built by two students as a hobby project.

The project uses a Raspberry Pi 4 B as the companion computer, running an autonomous stack built on ROS 2. The Pi communicates over MAVLink with a flight controller running ArduPilot, which handles low-level flight control. A pilot can take over manually at any time via the RC transmitter.

> ⚠️ Early development. Nothing here is flight-ready yet.

## Tech stack

- **Companion computer (CC):** Raspberry Pi 4 B, ROS 2 (distro TBD) on Ubuntu (version TBD)
- **Flight controller (FC):** Hardware (TBD) running ArduPilot (ArduCopter) firmware
- **Communication (CC ↔ FC):** MAVROS (ROS 2 ↔ MAVLink bridge)
- **Simulation:** ArduPilot SITL with FlightGear for 3D visualisation

## Repository structure

```
autonomous-drone/
├── docs/            # Design decisions, wiring notes, general documentation
├── ros2_ws/         # ROS 2 workspace for autonomous functionality
├── ardupilot/       # ArduPilot parameters, missions and config
├── sim/             # ArduPilot SITL + FlightGear
└── scripts/         # Setup script, deploy script etc.
```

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