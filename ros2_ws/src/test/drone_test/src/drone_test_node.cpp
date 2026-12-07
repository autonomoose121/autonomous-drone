#include "drone_test/drone_test_node.hpp"

using namespace drone_test;

DroneTest::DroneTest() : Node("drone_test") {
    initialize_clients();
    initialize_subs();
    initialize_pubs();
}

void DroneTest::initialize_clients() {
    cli_set_mode_ = this->create_client<mavros_msgs::srv::SetMode>("/mavros/set_mode");
    cli_arm_ = this->create_client<mavros_msgs::srv::CommandBool>("/mavros/cmd/arming");
    cli_takeoff_ = this->create_client<mavros_msgs::srv::CommandTOL>("/mavros/cmd/takeoff");
}

void DroneTest::initialize_subs() {
    sub_state_ = this->create_subscription<mavros_msgs::msg::State>(
        "/mavros/state", rclcpp::QoS(10),
        [this](const mavros_msgs::msg::State& msg) { cb_state(msg); });

    sub_pose_ = this->create_subscription<geometry_msgs::msg::PoseStamped>(
        "/mavros/local_position/pose", rclcpp::SensorDataQoS(),
        [this](const geometry_msgs::msg::PoseStamped& msg) { cb_pose(msg); });

    sub_twist_ = this->create_subscription<geometry_msgs::msg::TwistStamped>(
        "/mavros/local_position/velocity_local", rclcpp::SensorDataQoS(),
        [this](const geometry_msgs::msg::TwistStamped& msg) { cb_twist(msg); });

    sub_extended_state_ = this->create_subscription<mavros_msgs::msg::ExtendedState>(
        "/mavros/extended_state", rclcpp::QoS(10),
        [this](const mavros_msgs::msg::ExtendedState& msg) { cb_extended_state(msg); });

    sub_battery_state_ = this->create_subscription<sensor_msgs::msg::BatteryState>(
        "/mavros/battery", rclcpp::SensorDataQoS(),
        [this](const sensor_msgs::msg::BatteryState& msg) { cb_batt_state(msg); });
}

void DroneTest::initialize_pubs() {
    pub_target_pose_ = this->create_publisher<geometry_msgs::msg::PoseStamped>("/mavros/setpoint_position/local",
        rclcpp::QoS(10));
    pub_target_twist_ = this->create_publisher<geometry_msgs::msg::TwistStamped>("/mavros/setpoint_velocity/cmd_vel",
        rclcpp::QoS(10));
}