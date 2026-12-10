#include "drone_test/drone_test_node.hpp"
#include <mavlink/v2.0/minimal/minimal.hpp> 

using namespace drone_test;
using mavlink::minimal::MAV_STATE;

DroneTest::DroneTest() : Node("drone_test"), StateMachine(initialize_states()) {
    initialize_clients();
    initialize_subs();
    initialize_pubs();
    initialize_timers();
}

void DroneTest::cb_state(const mavros_msgs::msg::State& msg) {
    mavros_state_ = msg;
    // Set the flag of each state whose condition is now met; step() handles the transition.
    if (msg.connected) { 
        this->find_state(constants::state_name::CONNECTED)->set_flag(constants::flags::CONNECTION_SECURED, true);
    }
    if (msg.mode == constants::GUIDED_MODE) { 
        this->find_state(constants::state_name::MODE_SET)->set_flag(constants::flags::MODE_SET_SUCCESSFULLY, true);
    }
    if (msg.armed) { 
        this->find_state(constants::state_name::ARMED)->set_flag(constants::flags::ARMING_REQUEST_ACCEPTED, true);
    }
    if (msg.system_status == static_cast<int>(MAV_STATE::EMERGENCY)) {
        this->find_state(constants::state_name::EMERGENCY)->set_flag(constants::flags::EMERGENCY_INITIATED, true);
    }
}

void DroneTest::cb_extended_state(const mavros_msgs::msg::ExtendedState& msg) {
    // Only count "on ground" after the hover began, so the pre-takeoff ground state is ignored.
    if (alt_hold_timer_started && msg.landed_state == mavros_msgs::msg::ExtendedState::LANDED_STATE_ON_GROUND) {
        this->find_state(constants::state_name::LANDED)->set_flag(constants::flags::DESCEND_COMPLETED_SUCCESSFULLY, true);
    }
}

void DroneTest::cb_pose(const geometry_msgs::msg::PoseStamped& msg) {
    current_pose_ = msg;

    // Within ALT_ERR_RANGE of the target altitude counts as takeoff complete.
    if (current_pose_.pose.position.z >= constants::DESIRED_ALT - constants::ALT_ERR_RANGE &&
        current_pose_.pose.position.z <= constants::DESIRED_ALT + constants::ALT_ERR_RANGE) {
        this->find_state(constants::state_name::LANDED_IN_AIR)->set_flag(constants::flags::TAKEOFF_COMPLETED_SUCCESSFULLY, true);
        // Start the hover timer only the first time the altitude is reached.
        if (!alt_hold_timer_started) {timer_land = this->create_timer(constants::ALT_HOLD_DURATION, [this](){ cb_land(); });}
        alt_hold_timer_started = true;
    }
}

void DroneTest::cb_twist(const geometry_msgs::msg::TwistStamped& msg) {}
void DroneTest::cb_batt_state(const sensor_msgs::msg::BatteryState& msg) {}

void DroneTest::cb_step() {
    this->step();

    // CONNECTED: ask for GUIDED mode. sent_mode_req is cleared after each reply, so it retries until the mode changes.
    if (this->get_current_state()->get_name() == constants::state_name::CONNECTED &&
            mavros_state_.mode != constants::GUIDED_MODE && !sent_mode_req) {
            auto request = std::make_shared<mavros_msgs::srv::SetMode::Request>();
            request->set__custom_mode(constants::GUIDED_MODE);
            cli_set_mode_->async_send_request(request,
            [this](rclcpp::Client<mavros_msgs::srv::SetMode>::SharedFuture future) {
                auto response = future.get();
                RCLCPP_INFO_STREAM(this->get_logger(), "SET_MODE request response - mode_sent = " << response->mode_sent);
                sent_mode_req = false;
            });
            sent_mode_req = true;
    }
    // MODE_SET: arm the vehicle. Retries if the arm request is rejected.
    if (this->get_current_state()->get_name() == constants::state_name::MODE_SET &&
            !sent_arm_req) {
            auto request = std::make_shared<mavros_msgs::srv::CommandBool::Request>();
            request->set__value(true);
            cli_arm_->async_send_request(request, 
            [this](rclcpp::Client<mavros_msgs::srv::CommandBool>::SharedFuture future){
                auto response = future.get();
                RCLCPP_INFO_STREAM(this->get_logger(), "ARM request response : success = " << response->success);
                sent_arm_req = response->success;
            });
            sent_arm_req = true;
    }
    // ARMED: take off to DESIRED_ALT. An accepted request sets the flag that moves to TAKING_OFF.
    if (this->get_current_state()->get_name() == constants::state_name::ARMED &&
            !sent_takeoff_req) {
            auto request = std::make_shared<mavros_msgs::srv::CommandTOL::Request>();
            request->set__altitude(constants::DESIRED_ALT);
            cli_takeoff_->async_send_request(request, 
            [this](rclcpp::Client<mavros_msgs::srv::CommandTOL>::SharedFuture future){
                auto response = future.get();
                RCLCPP_INFO_STREAM(this->get_logger(), "TAKEOFF request response : success = " << response->success);
                this->find_state(constants::state_name::TAKING_OFF)->set_flag(constants::flags::TAKEOFF_REQUEST_ACCEPTED, response->success);
                sent_takeoff_req = response->success;
            });
            sent_takeoff_req = true;
    }
}

void DroneTest::cb_land() {
    auto request = std::make_shared<mavros_msgs::srv::SetMode::Request>();
    request->set__custom_mode(constants::LAND);
    cli_set_mode_->async_send_request(request,
    [this](rclcpp::Client<mavros_msgs::srv::SetMode>::SharedFuture future) {
        auto response = future.get();   // already complete, so this doesn't block
        RCLCPP_INFO_STREAM(this->get_logger(), "SET_MODE request response : mode_sent = " << response->mode_sent);
    });
    timer_land->cancel();   // make the hover timer one-shot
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

void DroneTest::initialize_timers() {
    timer_step = this->create_timer(constants::STEP_INTERVAL, [this](){ cb_step(); });
}

std::vector<std::unique_ptr<state_machine::State>> DroneTest::initialize_states() {
    // State(name, initial, final)
    auto disconnected = std::make_unique<state_machine::State>(constants::state_name::DISCONNECTED, true, false);
    auto connected = std::make_unique<state_machine::State>(constants::state_name::CONNECTED);
    auto mode_set = std::make_unique<state_machine::State>(constants::state_name::MODE_SET);
    auto armed = std::make_unique<state_machine::State>(constants::state_name::ARMED);
    auto taking_off = std::make_unique<state_machine::State>(constants::state_name::TAKING_OFF);
    auto landed_in_air = std::make_unique<state_machine::State>(constants::state_name::LANDED_IN_AIR);
    auto landed = std::make_unique<state_machine::State>(constants::state_name::LANDED, false, true);
    auto emergency = std::make_unique<state_machine::State>(constants::state_name::EMERGENCY, false, true);

    // Allowed transitions: a linear flight sequence, with emergency reachable from every state.
    disconnected->add_transition_states({connected.get(), emergency.get()});
    connected->add_transition_states({mode_set.get(), emergency.get()});
    mode_set->add_transition_states({armed.get(), emergency.get()});
    armed->add_transition_states({taking_off.get(), emergency.get()});
    taking_off->add_transition_states({landed_in_air.get(), emergency.get()});
    landed_in_air->add_transition_states({landed.get(), emergency.get()});
    landed->add_transition_state(emergency.get());
    
    // Flags that must all be true to enter each state.
    connected->add_flags({constants::flags::CONNECTION_SECURED});
    mode_set->add_flags({constants::flags::MODE_SET_SUCCESSFULLY});
    armed->add_flags({constants::flags::ARMING_REQUEST_ACCEPTED});
    taking_off->add_flags({constants::flags::TAKEOFF_REQUEST_ACCEPTED});
    landed_in_air->add_flags({constants::flags::TAKEOFF_COMPLETED_SUCCESSFULLY});
    landed->add_flags({constants::flags::DESCEND_COMPLETED_SUCCESSFULLY});
    emergency->add_flags({constants::flags::EMERGENCY_INITIATED});
    
    std::vector<std::unique_ptr<state_machine::State>> states;
    states.push_back(std::move(disconnected));
    states.push_back(std::move(connected));
    states.push_back(std::move(mode_set));
    states.push_back(std::move(armed));
    states.push_back(std::move(taking_off));
    states.push_back(std::move(landed_in_air));
    states.push_back(std::move(landed));
    states.push_back(std::move(emergency));

    return states;
}