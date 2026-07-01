#ifndef DRONE_CONTROL__FLIGHT_CONTROLLER_HPP_
#define DRONE_CONTROL__FLIGHT_CONTROLLER_HPP_

#include <rclcpp/rclcpp.hpp>
#include <geometry_msgs/msg/twist.hpp>
#include <nav_msgs/msg/odometry.hpp>
#include <std_msgs/msg/empty.hpp>

namespace drone_control
{

// Flight phases for the takeoff -> hover -> land sequence.
enum class FlightState
{
  IDLE,      // waiting for first odometry before commanding takeoff
  TAKEOFF,   // ascending toward target altitude
  HOVER,     // holding target altitude with a proportional controller
  LAND,      // descending / commanding land
  LANDED     // terminal state, controller idle
};

// Minimal autonomous flight controller for the sjtu_drone Gazebo model.
//
// Runs a fixed-rate control loop (default 100 Hz) that drives the drone
// through a takeoff/hover/land state machine. Altitude is closed-loop:
// a proportional controller on the z-axis holds the target altitude using
// odometry feedback, while the takeoff/land primitives use the model's
// std_msgs/Empty topics.
//
// This is the Weeks 3-4 deliverable from the project plan: a working C++
// flight controller node. The EKF (Weeks 5-6) will later replace raw
// odometry as the state source feeding this controller.
class FlightController : public rclcpp::Node
{
public:
  FlightController();

private:
  // Fixed-rate control loop, invoked by control_timer_.
  void controlLoop();

  // Odometry feedback: caches the latest vertical position/velocity.
  void odomCallback(const nav_msgs::msg::Odometry::SharedPtr msg);

  // Publishers
  rclcpp::Publisher<geometry_msgs::msg::Twist>::SharedPtr cmd_vel_pub_;
  rclcpp::Publisher<std_msgs::msg::Empty>::SharedPtr takeoff_pub_;
  rclcpp::Publisher<std_msgs::msg::Empty>::SharedPtr land_pub_;

  // Subscribers
  rclcpp::Subscription<nav_msgs::msg::Odometry>::SharedPtr odom_sub_;

  // Timer driving the control loop.
  rclcpp::TimerBase::SharedPtr control_timer_;

  // --- State ---
  FlightState state_{FlightState::IDLE};
  bool odom_received_{false};
  double current_altitude_{0.0};      // m, from odometry z
  double current_vz_{0.0};            // m/s, from odometry twist z
  rclcpp::Time hover_start_time_;     // when HOVER began
  bool takeoff_sent_{false};
  bool land_sent_{false};

  // --- Parameters (declared in constructor, overridable via launch/CLI) ---
  double target_altitude_;   // m
  double hover_duration_;    // s, how long to hold hover before landing
  double kp_altitude_;       // proportional gain on altitude error
  double max_climb_rate_;    // m/s, saturates the vertical velocity command
  double altitude_tol_;      // m, band that counts as "at altitude"
  double control_rate_hz_;   // control loop frequency
};

}  // namespace drone_control

#endif  // DRONE_CONTROL__FLIGHT_CONTROLLER_HPP_
