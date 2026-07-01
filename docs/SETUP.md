# Environment Setup — WSL2 + ROS2 Humble + Gazebo

This is the one-time environment setup for the drone project. It runs on
**your Windows machine** via WSL2 (Windows Subsystem for Linux). Work top to
bottom; each step assumes the previous one succeeded.

**Goal for Week 1:** drone visible in Gazebo, takes off on command.

---

## Step 1 — Install WSL2 + Ubuntu 22.04

In **PowerShell as Administrator**:

```powershell
wsl --install -d Ubuntu-22.04
```

Reboot if prompted, then open the **Ubuntu 22.04** app and create your Linux
user. Update the system:

```bash
sudo apt update && sudo apt upgrade -y
```

> ROS2 Humble targets Ubuntu 22.04 (Jammy) specifically — don't use 24.04.

---

## Step 2 — Install ROS2 Humble

```bash
sudo apt install software-properties-common curl -y
sudo add-apt-repository universe -y

sudo curl -sSL https://raw.githubusercontent.com/ros/rosdistro/master/ros.key \
  -o /usr/share/keyrings/ros-archive-keyring.gpg

echo "deb [arch=$(dpkg --print-architecture) signed-by=/usr/share/keyrings/ros-archive-keyring.gpg] http://packages.ros.org/ros2/ubuntu $(. /etc/os-release && echo $UBUNTU_CODENAME) main" \
  | sudo tee /etc/apt/sources.list.d/ros2.list > /dev/null

sudo apt update
sudo apt install ros-humble-desktop -y
sudo apt install python3-colcon-common-extensions python3-rosdep -y

echo "source /opt/ros/humble/setup.bash" >> ~/.bashrc
source ~/.bashrc

# One-time rosdep init (ignore "already initialized" errors)
sudo rosdep init || true
rosdep update
```

**Verify:**

```bash
ros2 topic list
# expect: /parameter_events   /rosout
```

> Added vs. the original handoff: `add-apt-repository universe` (some deps
> live there) and installing `python3-rosdep` + `rosdep init/update` now, so
> Step 5's `rosdep install` works later.

---

## Step 3 — Install Gazebo (Classic) integration

```bash
sudo apt install ros-humble-gazebo-ros-pkgs -y
```

**Test** (a WSL2 GUI window should open — WSLg ships with Win11 / recent Win10):

```bash
gazebo
```

If no window appears, see **GUI troubleshooting** below.

---

## Step 4 — Create the ROS2 workspace

```bash
mkdir -p ~/drone_ws/src
cd ~/drone_ws
colcon build          # builds an empty workspace; creates build/ install/ log/
source install/setup.bash
echo "source ~/drone_ws/install/setup.bash" >> ~/.bashrc
```

---

## Step 5 — Add the drone model and this repo

Clone both the drone model and your project repo into `src/`:

```bash
cd ~/drone_ws/src

# Drone model
git clone https://github.com/NovoG93/sjtu_drone.git

# Your project (after you create the GitHub repo in Step 7 you'll push to it;
# for now you can develop in place or clone your empty repo here)
git clone https://github.com/NoahClouser/autonomous-drone.git

cd ~/drone_ws
rosdep install --from-paths src --ignore-src -r -y
colcon build
source install/setup.bash
```

**Launch the simulation:**

```bash
ros2 launch sjtu_drone_bringup sjtu_drone_bringup.launch.py
```

Confirm the interface topics exist:

```bash
ros2 topic list | grep simple_drone
# expect e.g. /simple_drone/cmd_vel  /simple_drone/takeoff  /simple_drone/land  /simple_drone/odom  /simple_drone/imu
```

> If the namespace isn't `simple_drone`, note the real one — you'll pass it to
> the flight controller as `drone_ns:=<name>`.

---

## Step 6 — Python dependencies (needed later, Weeks 7–8)

```bash
pip3 install ultralytics opencv-python numpy
```

Not required for takeoff/hover/land; install now or when you start perception.

---

## Step 7 — Create the GitHub repo

1. Create a repo named **`autonomous-drone`** at github.com/NoahClouser.
2. Push this scaffold:

```bash
cd ~/drone_ws/src/autonomous-drone   # or wherever this code lives
git init
git add .
git commit -m "Scaffold: C++ flight controller (takeoff/hover/land) + docs"
git branch -M main
git remote add origin https://github.com/NoahClouser/autonomous-drone.git
git push -u origin main
```

Then commit as you go — small, frequent commits read well to recruiters.

---

## Step 8 — Build and run the flight controller

```bash
cd ~/drone_ws
colcon build --packages-select drone_control
source install/setup.bash

# Terminal 1: simulation (from Step 5)
ros2 launch sjtu_drone_bringup sjtu_drone_bringup.launch.py

# Terminal 2:
source ~/drone_ws/install/setup.bash
ros2 launch drone_control flight_controller.launch.py
```

Expected: the drone takes off, climbs to ~2 m, hovers ~10 s, then lands.

---

## GUI troubleshooting (WSL2)

- **Win11 / recent Win10:** WSLg provides GUI out of the box. Update with
  `wsl --update` in PowerShell if windows don't open.
- **Check the GL renderer:** `glxinfo | grep "OpenGL renderer"`
  (`sudo apt install mesa-utils` first). Software rendering is slow but works.
- **Gazebo black screen / crash:** force software GL:
  `export LIBGL_ALWAYS_SOFTWARE=1` before launching.
- **`ros2: command not found`:** you didn't source the setup — run
  `source /opt/ros/humble/setup.bash` (already added to `~/.bashrc` in Step 2).

---

## Quick reference

| Task                     | Command                                                        |
|--------------------------|----------------------------------------------------------------|
| Rebuild one package      | `colcon build --packages-select drone_control`                 |
| Source workspace         | `source ~/drone_ws/install/setup.bash`                         |
| List topics              | `ros2 topic list`                                              |
| Echo odometry            | `ros2 topic echo /simple_drone/odom`                           |
| Manual takeoff           | `ros2 topic pub --once /simple_drone/takeoff std_msgs/msg/Empty {}` |
| Manual land              | `ros2 topic pub --once /simple_drone/land std_msgs/msg/Empty {}`    |
