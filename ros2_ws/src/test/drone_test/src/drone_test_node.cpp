#include "drone_test/drone_test_node.hpp"

using namespace drone_test;

DroneTest::DroneTest() : Node("drone_test") {
    initialize_clients();
    initialize_subs();
    initialize_pubs();
    initialize_states();
}

void DroneTest::initialize_clients() {
    cli_set_mode_ = this->create_client<mavros_msgs::srv::SetMode>("/mavros/set_mode");
    cli_arm_ = this->create_client<mavros_msgs::srv::CommandBool>("/mavros/cmd/arming");
    cli_takeoff_ = this->create_client<mavros_msgs::srv::CommandTOL>("/mavros/cmd/takeoff");
}

void DroneTest::initialize_subs() {
    sub_state_ = this->create_subscription<mavros_msgs::msg::State>(
        "/mavros/state", rclcpp::QoS(constants::QOS_DEPTH),
        [this](const mavros_msgs::msg::State& msg) { cb_state(msg); });

    sub_pose_ = this->create_subscription<geometry_msgs::msg::PoseStamped>(
        "/mavros/local_position/pose", rclcpp::SensorDataQoS(),
        [this](const geometry_msgs::msg::PoseStamped& msg) { cb_pose(msg); });

    sub_twist_ = this->create_subscription<geometry_msgs::msg::TwistStamped>(
        "/mavros/local_position/velocity_local", rclcpp::SensorDataQoS(),
        [this](const geometry_msgs::msg::TwistStamped& msg) { cb_twist(msg); });

    sub_extended_state_ = this->create_subscription<mavros_msgs::msg::ExtendedState>(
        "/mavros/extended_state", rclcpp::QoS(constants::QOS_DEPTH),
        [this](const mavros_msgs::msg::ExtendedState& msg) { cb_extended_state(msg); });

    sub_battery_state_ = this->create_subscription<sensor_msgs::msg::BatteryState>(
        "/mavros/battery", rclcpp::SensorDataQoS(),
        [this](const sensor_msgs::msg::BatteryState& msg) { cb_batt_state(msg); });
}

void DroneTest::initialize_pubs() {
    pub_target_pose_ = this->create_publisher<geometry_msgs::msg::PoseStamped>("/mavros/setpoint_position/local",
        rclcpp::QoS(constants::QOS_DEPTH));
    pub_target_twist_ = this->create_publisher<geometry_msgs::msg::TwistStamped>("/mavros/setpoint_velocity/cmd_vel",
        rclcpp::QoS(constants::QOS_DEPTH));
}

void DroneTest::initialize_states() {
    disconnected_.name = "disconnected";
    disconnected_.next_state = &connected_;
    disconnected_.flags[constants::flags::CONNECTION_SECURED] = false;

    connected_.name = "connected";
    connected_.next_state = &mode_set_;
    connected_.flags[constants::flags::MODE_SET_SUCCESSFULLY] = false;

    mode_set_.name = "mode_set";
    mode_set_.next_state = &armed_;
    mode_set_.flags[constants::flags::ARMING_REQUEST_ACCEPTED] = false;
    
    armed_.name = "armed";
    armed_.next_state = &taking_off_;
    armed_.flags[constants::flags::TAKEOFF_REQUEST_ACCEPTED] = false;

    taking_off_.name = "taking_off";
    taking_off_.next_state = &landed_in_air_;
    taking_off_.flags[constants::flags::TAKEOFF_COMPLETED_SUCCESSFULLY] = false;

    landed_in_air_.name = "landed_in_air";
    landed_in_air_.next_state = &landed_;
    landed_in_air_.flags[constants::flags::DESCEND_COMPLETED_SUCCESSFULLY] = false;

    landed_.name = "landed";
    landed_.next_state = nullptr;

    emergency_.name = "emergency";
    emergency_.next_state = nullptr;
}