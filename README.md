# autonomous-drone

Autonomous quadrotor in a Gazebo simulation, driven by ROS2. A C++ flight
controller runs a fixed-rate (100 Hz) takeoff/hover/land state machine with
closed-loop altitude control; an Extended Kalman Filter fuses IMU and
odometry for state estimation; and a YOLOv8 perception node provides
real-time obstacle detection feeding waypoint navigation and avoidance.

> **Status:** In development. The C++ flight controller (takeoff/hover/land)
> is implemented. EKF, perception, and path planning are on the roadmap below.

## Architecture

```
                 ┌─────────────────────┐
   Gazebo /      │   sjtu_drone model  │
   sensors  ───► │  /odom  /imu  /...  │
                 └──────────┬──────────┘
                            │ state
                 ┌──────────▼──────────┐      ┌──────────────────┐
                 │  EKF (C++)          │      │ Perception (Py)  │
                 │  IMU + odom fusion  │      │ YOLOv8 obstacles │
                 └──────────┬──────────┘      └────────┬─────────┘
                            │ fused state              │ detections
                 ┌──────────▼──────────────────────────▼─────────┐
                 │        Flight controller (C++, 100 Hz)         │
                 │  takeoff → hover → land + waypoint / avoidance │
                 └──────────────────────┬─────────────────────────┘
                                        │ /cmd_vel /takeoff /land
                                        ▼
                                    sjtu_drone
```

## Tech stack

- **C++17** — flight controller, EKF (real-time control path)
- **Python 3** — YOLOv8 perception, tooling
- **ROS2 Humble** — middleware, topics, launch
- **Gazebo** — physics simulation (`sjtu_drone` model)
- **YOLOv8 (Ultralytics)** — obstacle detection

## Repository layout

```
autonomous-drone/
├── src/
│   └── drone_control/            # C++ ROS2 package
│       ├── include/drone_control/flight_controller.hpp
│       ├── src/flight_controller.cpp
│       ├── launch/flight_controller.launch.py
│       ├── CMakeLists.txt
│       └── package.xml
├── docs/
│   └── SETUP.md                  # WSL2 + ROS2 + Gazebo environment setup
├── .gitignore
├── LICENSE
└── README.md
```

This repo is itself the `src/` of a colcon workspace. See
[docs/SETUP.md](docs/SETUP.md) for the full environment install; the short
version once ROS2 Humble + Gazebo + the `sjtu_drone` model are in place:

## Build

```bash
# From your colcon workspace root (e.g. ~/drone_ws), with this repo cloned
# into src/ alongside sjtu_drone:
cd ~/drone_ws
colcon build --packages-select drone_control
source install/setup.bash
```

## Run

```bash
# Terminal 1 — start the simulation
ros2 launch sjtu_drone_bringup sjtu_drone_bringup.launch.py

# Terminal 2 — start the flight controller
source ~/drone_ws/install/setup.bash
ros2 launch drone_control flight_controller.launch.py
```

The drone should take off, climb to the target altitude, hover, then land.

### Parameters

| Parameter          | Default        | Meaning                                    |
|--------------------|----------------|--------------------------------------------|
| `drone_ns`         | `simple_drone` | Topic namespace of the drone model         |
| `target_altitude`  | `2.0` m        | Altitude to climb to and hold              |
| `hover_duration`   | `10.0` s       | How long to hover before landing           |
| `kp_altitude`      | `1.2`          | Proportional gain on altitude error        |
| `max_climb_rate`   | `1.0` m/s      | Saturation on vertical velocity command    |
| `altitude_tol`     | `0.10` m       | Band that counts as "at altitude"/"landed" |
| `control_rate_hz`  | `100.0`        | Control loop frequency                     |

Override at launch, e.g.:

```bash
ros2 launch drone_control flight_controller.launch.py target_altitude:=3.0 hover_duration:=15.0
```

> **Topic assumption:** the controller targets the `sjtu_drone` interface —
> `/<ns>/cmd_vel` (`geometry_msgs/Twist`), `/<ns>/takeoff` and `/<ns>/land`
> (`std_msgs/Empty`), and `/<ns>/odom` (`nav_msgs/Odometry`). If your model
> build exposes different names, list them with `ros2 topic list` and set
> `drone_ns` or remap accordingly.

## Roadmap

- [x] Environment: WSL2 + ROS2 Humble + Gazebo + `sjtu_drone` (Weeks 1–2)
- [x] C++ flight controller: takeoff / hover / land (Weeks 3–4)
- [ ] Extended Kalman Filter in C++ for IMU/odometry fusion (Weeks 5–6)
- [ ] YOLOv8 perception node, integrated with ROS2 topics (Weeks 7–8)
- [ ] Path planning + obstacle avoidance (Weeks 9–10)
- [ ] Polish, demo video, docs (Weeks 11–12)

## License

MIT — see [LICENSE](LICENSE).
