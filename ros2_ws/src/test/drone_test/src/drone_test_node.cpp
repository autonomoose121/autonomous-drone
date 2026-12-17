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
    if (msg.mode == constants::LAND) {
        // Landed = disarmed + land mode + hover completed successfully
        if (alt_hold_completed_ && !msg.armed) {
            this->find_state(constants::state_name::LANDED)->set_flag(constants::flags::DESCEND_COMPLETED_SUCCESSFULLY, true);
        }
    }
    if (msg.system_status == static_cast<int>(MAV_STATE::EMERGENCY)) {
        this->find_state(constants::state_name::EMERGENCY)->set_flag(constants::flags::EMERGENCY_INITIATED, true);
    }
}

void DroneTest::cb_pose(const geometry_msgs::msg::PoseStamped& msg) {
    // Pose only arrives once the autopilot streams telemetry, so receiving one means telemetry is active.
    this->find_state(constants::state_name::CONNECTED)->set_flag(constants::flags::TELEMETRY_ACTIVE, true);

    current_pose_ = msg;

    // Within ALT_ERR_RANGE of the target altitude counts as takeoff complete.
    if (current_pose_.pose.position.z >= constants::DESIRED_ALT - constants::ALT_ERR_RANGE &&
        current_pose_.pose.position.z <= constants::DESIRED_ALT + constants::ALT_ERR_RANGE) {
        this->find_state(constants::state_name::LANDED_IN_AIR)->set_flag(constants::flags::TAKEOFF_COMPLETED_SUCCESSFULLY, true);
        // Start the hover timer only the first time the altitude is reached.
        if (!alt_hold_timer_started_) {timer_land_ = this->create_timer(constants::ALT_HOLD_DURATION, [this](){ cb_land(); });}
        alt_hold_timer_started_ = true;
    }
}

void DroneTest::cb_twist(const geometry_msgs::msg::TwistStamped& msg) {}
void DroneTest::cb_batt_state(const sensor_msgs::msg::BatteryState& msg) {}

void DroneTest::cb_step() {
    this->step();

    // Start a request's send timer only if it is not already pending and the service is up.
    // DISCONNECTED: request all telemetry streams.
    if (this->get_current_state()->get_name() == constants::state_name::DISCONNECTED) {
        if (cli_state_stream_rate_ == ClientState::RequestNotSent || 
            cli_state_stream_rate_ == ClientState::RequestFailed) {
            if (timer_send_stream_rate_->is_canceled() && cli_stream_rate_->service_is_ready()) {
                timer_send_stream_rate_->reset();
            }
        }
    }

    // CONNECTED: request GUIDED mode.
    if (this->get_current_state()->get_name() == constants::state_name::CONNECTED) {
        if (cli_state_mode_ == ClientState::RequestNotSent || 
            cli_state_mode_ == ClientState::RequestFailed) {
            if (timer_send_mode_req_->is_canceled() && cli_set_mode_->service_is_ready()) {
                target_mode_ = constants::GUIDED_MODE;
                timer_send_mode_req_->reset();
            }
        }
    }

    // MODE_SET: arm.
    if (this->get_current_state()->get_name() == constants::state_name::MODE_SET) {
        if (cli_state_arm_ == ClientState::RequestNotSent || 
            cli_state_arm_ == ClientState::RequestFailed) {
            if (timer_send_arm_req_->is_canceled() && cli_arm_->service_is_ready()) {
                timer_send_arm_req_->reset();
            }
        }
    }
    
    // ARMED: take off to DESIRED_ALT.
    if (this->get_current_state()->get_name() == constants::state_name::ARMED) {
        if (cli_state_takeoff_ == ClientState::RequestNotSent || 
            cli_state_takeoff_ == ClientState::RequestFailed) {
            if (timer_send_takeoff_req_->is_canceled() && cli_takeoff_->service_is_ready()) {
                timer_send_takeoff_req_->reset();
            }
        }
    }
    // LANDED_IN_AIR after the hover: request LAND mode.
    if (get_current_state()->get_name() == constants::state_name::LANDED_IN_AIR && alt_hold_completed_
        && mavros_state_.armed) {
        if (cli_state_mode_ == ClientState::RequestNotSent || cli_state_mode_ == ClientState::RequestFailed) {
            if (timer_send_mode_req_->is_canceled() && cli_set_mode_->service_is_ready()) {
                target_mode_ = constants::LAND;
                timer_send_mode_req_->reset();
            }
        }
    }
}

void DroneTest::cb_land() {
    if (current_pose_.pose.position.z >= constants::DESIRED_ALT - constants::ALT_ERR_RANGE &&
        current_pose_.pose.position.z <= constants::DESIRED_ALT + constants::ALT_ERR_RANGE) {
        alt_hold_completed_ = true;
    }
    cli_state_mode_ = ClientState::RequestNotSent;   // Reset so the SetMode client can be used again for LAND.
    timer_land_->cancel();
}

void DroneTest::cb_send_mode_req(const std::string& mode) {
    auto request = std::make_shared<mavros_msgs::srv::SetMode::Request>();
    request->set__custom_mode(mode);
    cli_set_mode_->async_send_request(request,
    [this, mode](rclcpp::Client<mavros_msgs::srv::SetMode>::SharedFuture future) {
        auto response = future.get();
        RCLCPP_INFO_STREAM(this->get_logger(), "SET_MODE request response - mode_sent = " << response->mode_sent);
        // mode_sent only means MAVROS forwarded the request, not that the FCU switched mode, so check the reported mode instead.
        cli_state_mode_ = mavros_state_.mode == mode ? ClientState::RequestSuccessful : ClientState::RequestFailed;
    });

    cli_state_mode_ = ClientState::WaitingForResponse;
    timeout_send_mode_req_->reset();

    timer_send_mode_req_->cancel();   // Send once; cb_step() starts the timer again if a retry is needed.
}

void DroneTest::cb_send_arm_req() {
    auto request = std::make_shared<mavros_msgs::srv::CommandBool::Request>();
    request->set__value(true);
    cli_arm_->async_send_request(request, 
    [this](rclcpp::Client<mavros_msgs::srv::CommandBool>::SharedFuture future){
        auto response = future.get();
        RCLCPP_INFO_STREAM(this->get_logger(), "ARM request response : success = " << response->success);
        cli_state_arm_ = response->success ? ClientState::RequestSuccessful : ClientState::RequestFailed;
    });

    cli_state_arm_ = ClientState::WaitingForResponse;
    timeout_send_arm_req_->reset();

    timer_send_arm_req_->cancel();   // Send once; cb_step() starts the timer again if a retry is needed.
}

void DroneTest::cb_send_takeoff_req() {
    auto request = std::make_shared<mavros_msgs::srv::CommandTOL::Request>();
    request->set__altitude(constants::DESIRED_ALT);
    cli_takeoff_->async_send_request(request, 
    [this](rclcpp::Client<mavros_msgs::srv::CommandTOL>::SharedFuture future){
        auto response = future.get();
        RCLCPP_INFO_STREAM(this->get_logger(), "TAKEOFF request response : success = " << response->success);
        this->find_state(constants::state_name::TAKING_OFF)->set_flag(constants::flags::TAKEOFF_REQUEST_ACCEPTED, response->success);
        cli_state_takeoff_ = response->success ? ClientState::RequestSuccessful : ClientState::RequestFailed;
    });

    cli_state_takeoff_ = ClientState::WaitingForResponse;
    timeout_send_takeoff_req_->reset();

    timer_send_takeoff_req_->cancel();   // Send once; cb_step() starts the timer again if a retry is needed.
}

void DroneTest::cb_send_stream_rate_req() {
    auto request = std::make_shared<mavros_msgs::srv::StreamRate::Request>();
    request->set__stream_id(mavros_msgs::srv::StreamRate::Request::STREAM_ALL);
    request->set__message_rate(constants::TELEMETRY_FREQ);
    request->set__on_off(true);

    cli_stream_rate_->async_send_request(request, 
    [this](rclcpp::Client<mavros_msgs::srv::StreamRate>::SharedFuture future){
        future.get();
        RCLCPP_INFO_STREAM(this->get_logger(), "StreamRate request response received");
        // The StreamRate response is empty and MAVROS can only forward the request once connected, so use the connection state instead.
        cli_state_stream_rate_ = mavros_state_.connected ? ClientState::RequestSuccessful : ClientState::RequestFailed;
    });

    cli_state_stream_rate_ = ClientState::WaitingForResponse;
    timeout_send_stream_rate_->reset();

    timer_send_stream_rate_->cancel();   // Send once; cb_step() starts the timer again if a retry is needed.
}

void DroneTest::cb_timeout_send_mode_req() {
    if (cli_state_mode_ != ClientState::WaitingForResponse) {
        timeout_send_mode_req_->cancel();
    } else {
        RCLCPP_ERROR_STREAM(this->get_logger(), "Timeout for SetMode request reached. Retrying.....");
        cli_set_mode_->prune_pending_requests();
        cli_state_mode_ = ClientState::RequestFailed;
    }
}

void DroneTest::cb_timeout_send_arm_req() {
    if (cli_state_arm_ != ClientState::WaitingForResponse) {
        timeout_send_arm_req_->cancel();
    } else {
        RCLCPP_ERROR_STREAM(this->get_logger(), "Timeout for Arm request reached. Retrying.....");
        cli_arm_->prune_pending_requests();
        cli_state_arm_ = ClientState::RequestFailed;
    }
}

void DroneTest::cb_timeout_send_takeoff_req() {
    if (cli_state_takeoff_ != ClientState::WaitingForResponse) {
        timeout_send_takeoff_req_->cancel();
    } else {
        RCLCPP_ERROR_STREAM(this->get_logger(), "Timeout for TakeOff request reached. Retrying.....");
        cli_takeoff_->prune_pending_requests();
        cli_state_takeoff_ = ClientState::RequestFailed;
    }
}

void DroneTest::cb_timeout_send_stream_rate_req() {
    if (cli_state_stream_rate_ != ClientState::WaitingForResponse) {
        timeout_send_stream_rate_->cancel();
    } else {
        RCLCPP_ERROR_STREAM(this->get_logger(), "Timeout for StreamRate request reached. Retrying.....");
        cli_stream_rate_->prune_pending_requests();
        cli_state_stream_rate_ = ClientState::RequestFailed;
    }
}

void DroneTest::initialize_clients() {
    cli_set_mode_ = this->create_client<mavros_msgs::srv::SetMode>("/mavros/set_mode");
    cli_arm_ = this->create_client<mavros_msgs::srv::CommandBool>("/mavros/cmd/arming");
    cli_takeoff_ = this->create_client<mavros_msgs::srv::CommandTOL>("/mavros/cmd/takeoff");
    cli_stream_rate_ = this->create_client<mavros_msgs::srv::StreamRate>("/mavros/set_stream_rate");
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
    timer_step_ = this->create_timer(constants::INTERVAL_TRANSITION, [this](){ cb_step(); });
    timer_send_mode_req_ = this->create_timer(constants::INTERVAL_CLI_REQ, [this](){ cb_send_mode_req(target_mode_); });
    timer_send_arm_req_ = this->create_timer(constants::INTERVAL_CLI_REQ, [this](){ cb_send_arm_req(); });
    timer_send_takeoff_req_ = this->create_timer(constants::INTERVAL_CLI_REQ, [this](){ cb_send_takeoff_req(); });
    timer_send_stream_rate_ = this->create_timer(constants::INTERVAL_CLI_REQ, [this](){ cb_send_stream_rate_req(); });
    timeout_send_mode_req_ = this->create_timer(constants::TIMEOUT_CLI_REQ, [this](){ cb_timeout_send_mode_req(); });
    timeout_send_arm_req_ = this->create_timer(constants::TIMEOUT_CLI_REQ, [this](){ cb_timeout_send_arm_req(); });
    timeout_send_takeoff_req_ = this->create_timer(constants::TIMEOUT_CLI_REQ, [this](){ cb_timeout_send_takeoff_req(); });
    timeout_send_stream_rate_ = this->create_timer(constants::TIMEOUT_CLI_REQ, [this](){ cb_timeout_send_stream_rate_req(); });

    // Request and timeout timers are created stopped; cb_step() and the send callbacks start them.
    timer_send_mode_req_->cancel();
    timer_send_arm_req_->cancel();
    timer_send_takeoff_req_->cancel();
    timer_send_stream_rate_->cancel();
    timeout_send_mode_req_->cancel();
    timeout_send_arm_req_->cancel();
    timeout_send_takeoff_req_->cancel();
    timeout_send_stream_rate_->cancel();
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
    disconnected->add_transition_states({emergency.get(), connected.get()});
    connected->add_transition_states({emergency.get(), mode_set.get()});
    mode_set->add_transition_states({emergency.get(), armed.get()});
    armed->add_transition_states({emergency.get(), taking_off.get()});
    taking_off->add_transition_states({emergency.get(), landed_in_air.get()});
    landed_in_air->add_transition_states({emergency.get(), landed.get()});
    landed->add_transition_state(emergency.get());
    
    // Flags that must all be true to enter each state.
    connected->add_flags({constants::flags::CONNECTION_SECURED, constants::flags::TELEMETRY_ACTIVE});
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