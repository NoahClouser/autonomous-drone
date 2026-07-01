#include "drone_control/flight_controller.hpp"

#include <algorithm>
#include <chrono>

namespace drone_control
{

using std::placeholders::_1;

FlightController::FlightController()
: Node("flight_controller")
{
  // --- Parameters -----------------------------------------------------------
  // Topic namespace defaults to the sjtu_drone default of "simple_drone".
  // Override with:  --ros-args -p drone_ns:=<your_namespace>
  const std::string drone_ns =
    this->declare_parameter<std::string>("drone_ns", "simple_drone");

  target_altitude_ = this->declare_parameter<double>("target_altitude", 2.0);
  hover_duration_  = this->declare_parameter<double>("hover_duration", 10.0);
  kp_altitude_     = this->declare_parameter<double>("kp_altitude", 1.2);
  max_climb_rate_  = this->declare_parameter<double>("max_climb_rate", 1.0);
  altitude_tol_    = this->declare_parameter<double>("altitude_tol", 0.10);
  control_rate_hz_ = this->declare_parameter<double>("control_rate_hz", 100.0);

  // --- Interfaces -----------------------------------------------------------
  const std::string cmd_vel_topic = "/" + drone_ns + "/cmd_vel";
  const std::string takeoff_topic = "/" + drone_ns + "/takeoff";
  const std::string land_topic    = "/" + drone_ns + "/land";
  const std::string odom_topic    = "/" + drone_ns + "/odom";

  cmd_vel_pub_ = this->create_publisher<geometry_msgs::msg::Twist>(cmd_vel_topic, 10);
  takeoff_pub_ = this->create_publisher<std_msgs::msg::Empty>(takeoff_topic, 10);
  land_pub_    = this->create_publisher<std_msgs::msg::Empty>(land_topic, 10);

  odom_sub_ = this->create_subscription<nav_msgs::msg::Odometry>(
    odom_topic, 10, std::bind(&FlightController::odomCallback, this, _1));

  // --- Control loop ---------------------------------------------------------
  const auto period = std::chrono::duration<double>(1.0 / control_rate_hz_);
  control_timer_ = this->create_wall_timer(
    std::chrono::duration_cast<std::chrono::nanoseconds>(period),
    std::bind(&FlightController::controlLoop, this));

  RCLCPP_INFO(
    this->get_logger(),
    "flight_controller up | ns=%s | target_alt=%.2fm | rate=%.0fHz",
    drone_ns.c_str(), target_altitude_, control_rate_hz_);
}

void FlightController::odomCallback(const nav_msgs::msg::Odometry::SharedPtr msg)
{
  current_altitude_ = msg->pose.pose.position.z;
  current_vz_ = msg->twist.twist.linear.z;
  odom_received_ = true;
}

void FlightController::controlLoop()
{
  // Don't act until we have a state estimate.
  if (!odom_received_) {
    return;
  }

  geometry_msgs::msg::Twist cmd;  // zero-initialized: no lateral motion commanded

  switch (state_) {
    case FlightState::IDLE: {
      // Fire the takeoff primitive once, then transition.
      if (!takeoff_sent_) {
        takeoff_pub_->publish(std_msgs::msg::Empty());
        takeoff_sent_ = true;
        RCLCPP_INFO(this->get_logger(), "TAKEOFF commanded");
      }
      state_ = FlightState::TAKEOFF;
      break;
    }

    case FlightState::TAKEOFF: {
      // Closed-loop climb toward target altitude.
      const double err = target_altitude_ - current_altitude_;
      double vz = kp_altitude_ * err;
      vz = std::clamp(vz, -max_climb_rate_, max_climb_rate_);
      cmd.linear.z = vz;
      cmd_vel_pub_->publish(cmd);

      if (std::abs(err) <= altitude_tol_) {
        state_ = FlightState::HOVER;
        hover_start_time_ = this->now();
        RCLCPP_INFO(
          this->get_logger(), "Reached %.2fm -> HOVER for %.1fs",
          current_altitude_, hover_duration_);
      }
      break;
    }

    case FlightState::HOVER: {
      // Hold altitude with the same P controller; zero lateral velocity.
      const double err = target_altitude_ - current_altitude_;
      cmd.linear.z = std::clamp(kp_altitude_ * err, -max_climb_rate_, max_climb_rate_);
      cmd_vel_pub_->publish(cmd);

      const double elapsed = (this->now() - hover_start_time_).seconds();
      if (elapsed >= hover_duration_) {
        state_ = FlightState::LAND;
        RCLCPP_INFO(this->get_logger(), "Hover complete -> LAND");
      }
      break;
    }

    case FlightState::LAND: {
      if (!land_sent_) {
        // Stop lateral/vertical velocity commands, then hand off to the
        // model's land primitive which manages a controlled descent.
        cmd_vel_pub_->publish(geometry_msgs::msg::Twist());
        land_pub_->publish(std_msgs::msg::Empty());
        land_sent_ = true;
        RCLCPP_INFO(this->get_logger(), "LAND commanded");
      }
      // Consider the drone landed once it settles near the ground.
      if (current_altitude_ <= altitude_tol_) {
        state_ = FlightState::LANDED;
        RCLCPP_INFO(this->get_logger(), "LANDED");
      }
      break;
    }

    case FlightState::LANDED:
      // Terminal: nothing to command.
      break;
  }
}

}  // namespace drone_control

int main(int argc, char ** argv)
{
  rclcpp::init(argc, argv);
  rclcpp::spin(std::make_shared<drone_control::FlightController>());
  rclcpp::shutdown();
  return 0;
}
