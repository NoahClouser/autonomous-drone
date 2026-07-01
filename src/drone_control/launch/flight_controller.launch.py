"""Launch the C++ flight controller with overridable parameters.

Usage:
    ros2 launch drone_control flight_controller.launch.py
    ros2 launch drone_control flight_controller.launch.py target_altitude:=3.0

Assumes the sjtu_drone simulation is already running, e.g.:
    ros2 launch sjtu_drone_bringup sjtu_drone_bringup.launch.py
"""

from launch import LaunchDescription
from launch.actions import DeclareLaunchArgument
from launch.substitutions import LaunchConfiguration
from launch_ros.actions import Node


def generate_launch_description():
    args = {
        "drone_ns": "simple_drone",
        "target_altitude": "2.0",
        "hover_duration": "10.0",
        "kp_altitude": "1.2",
        "max_climb_rate": "1.0",
        "altitude_tol": "0.10",
        "control_rate_hz": "100.0",
    }

    declared = [
        DeclareLaunchArgument(name, default_value=default)
        for name, default in args.items()
    ]

    controller = Node(
        package="drone_control",
        executable="flight_controller",
        name="flight_controller",
        output="screen",
        parameters=[{name: LaunchConfiguration(name) for name in args}],
    )

    return LaunchDescription(declared + [controller])
