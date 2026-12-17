/**
 * @file drone_test_node.hpp
 * @brief ROS 2 node that runs an autonomous takeoff -> hover -> land test through MAVROS.
 *
 * The node drives the flight sequence with a state machine. MAVROS topic callbacks
 * set the flags of the next state, and a periodic step timer moves the machine
 * forward and starts the send timer for the MAVROS service request that the
 * current state needs. Each request has its own send timer and timeout timer,
 * and a request that fails or times out is sent again.
 *
 * While disconnected, the node also asks the autopilot to stream all telemetry
 * at TELEMETRY_FREQ, since ArduPilot (e.g. SITL) does not send every stream by default.
 */
#pragma once
#include <chrono>
#include "rclcpp/rclcpp.hpp"
#include "mavros_msgs/msg/state.hpp"
#include "geometry_msgs/msg/twist_stamped.hpp"
#include "geometry_msgs/msg/pose_stamped.hpp"
#include "sensor_msgs/msg/battery_state.hpp"
#include "mavros_msgs/srv/command_tol.hpp"
#include "mavros_msgs/srv/stream_rate.hpp"
#include "mavros_msgs/srv/set_mode.hpp"
#include "mavros_msgs/srv/command_bool.hpp"
#include "state_machine/state_machine.hpp"

namespace drone_test {
    /// Tuning values and names used by the drone test node.
    namespace constants {
        constexpr int QOS_DEPTH = 10;                                       ///< History depth for reliable topics.
        constexpr double DESIRED_ALT = 100;                                 ///< Takeoff target altitude (m).
        constexpr double ALT_ERR_RANGE = 2;                                 ///< Allowed +/- error around DESIRED_ALT (m).
        constexpr auto ALT_HOLD_DURATION = std::chrono::seconds(10);        ///< How long to hover before landing.
        constexpr uint16_t TELEMETRY_FREQ = 10;                             ///< Rate requested for all telemetry streams (Hz).
        constexpr auto INTERVAL_TRANSITION = std::chrono::milliseconds(50); ///< State machine step period.
        constexpr auto INTERVAL_CLI_REQ = std::chrono::milliseconds(100);   ///< Delay before a service request is sent once its send timer starts.
        constexpr auto TIMEOUT_CLI_REQ = std::chrono::seconds(1);           ///< How long to wait for a service response before the request counts as failed.
        constexpr char GUIDED_MODE[] = "GUIDED";                            ///< ArduPilot flight mode for commanded flight.
        constexpr char LAND[] = "LAND";                                     ///< ArduPilot flight mode for landing.

        /// Flag names. A state is entered once all of its flags are true.
        namespace flags {
            constexpr char CONNECTION_SECURED[] = "connection_secured";
            constexpr char MODE_SET_SUCCESSFULLY[] = "mode_set_successfully";
            constexpr char TELEMETRY_ACTIVE[] = "telemetry_active";
            constexpr char ARMING_REQUEST_ACCEPTED[] = "arming_request_accepted";
            constexpr char TAKEOFF_REQUEST_ACCEPTED[] = "takeoff_request_accepted";
            constexpr char TAKEOFF_COMPLETED_SUCCESSFULLY[] = "takeoff_completed_successfully";
            constexpr char DESCEND_COMPLETED_SUCCESSFULLY[] = "descend_completed_successfully";
            constexpr char EMERGENCY_INITIATED[] = "emergency_initiated";
        }

        /// Names of the states in the flight sequence.
        namespace state_name {
            constexpr char DISCONNECTED[] = "disconnected";
            constexpr char CONNECTED[] = "connected";
            constexpr char MODE_SET[] = "mode_set";
            constexpr char ARMED[] = "armed";
            constexpr char TAKING_OFF[] = "taking_off";
            constexpr char LANDED_IN_AIR[] = "landed_in_air";
            constexpr char LANDED[] = "landed";
            constexpr char EMERGENCY[] = "emergency";
        }
    }

    /// Progress of one service request. RequestNotSent and RequestFailed let cb_step() send the request again.
    enum class ClientState {
        RequestNotSent,         ///< No request sent yet, or reset for a new request.
        WaitingForResponse,     ///< Request sent; the timeout timer is running.
        RequestFailed,          ///< Request has been rejected / timeout has been reached.
        RequestSuccessful       ///< Request has been accepted.
    };

    /**
     * @brief Flies one takeoff -> hover -> land sequence via MAVROS.
     *
     * Sequence: disconnected -> connected -> mode_set -> armed -> taking_off
     * -> landed_in_air -> landed. Any state can trigger emergency.
     */
    class DroneTest : public rclcpp::Node ,protected state_machine::StateMachine {
        public:
            /// Builds the state machine and sets up clients, subscriptions, publishers and timers.
            DroneTest();
            ~DroneTest() = default;

        private:
            // Latest messages received from MAVROS.
            mavros_msgs::msg::State mavros_state_;
            geometry_msgs::msg::PoseStamped current_pose_;
            geometry_msgs::msg::TwistStamped current_twist_;
            sensor_msgs::msg::BatteryState current_battery_state_;

            // MAVROS service clients.
            rclcpp::Client<mavros_msgs::srv::SetMode>::SharedPtr cli_set_mode_;
            rclcpp::Client<mavros_msgs::srv::CommandBool>::SharedPtr cli_arm_;
            rclcpp::Client<mavros_msgs::srv::CommandTOL>::SharedPtr cli_takeoff_;
            rclcpp::Client<mavros_msgs::srv::StreamRate>::SharedPtr cli_stream_rate_;

            // Progress of each service client's current request. One request at a time per client.
            ClientState cli_state_mode_ = ClientState::RequestNotSent;
            ClientState cli_state_arm_ = ClientState::RequestNotSent;
            ClientState cli_state_takeoff_ = ClientState::RequestNotSent;
            ClientState cli_state_stream_rate_ = ClientState::RequestNotSent;

            bool alt_hold_timer_started_ = false;    ///< True once target altitude was reached and the hover timer began.
            bool alt_hold_completed_ = false;        ///< True once the hover ended; cb_step() then requests LAND mode.

            // MAVROS topic subscriptions.
            rclcpp::Subscription<mavros_msgs::msg::State>::SharedPtr sub_state_;
            rclcpp::Subscription<geometry_msgs::msg::PoseStamped>::SharedPtr sub_pose_;
            rclcpp::Subscription<geometry_msgs::msg::TwistStamped>::SharedPtr sub_twist_;
            rclcpp::Subscription<sensor_msgs::msg::BatteryState>::SharedPtr sub_battery_state_;
            
            // Setpoint publishers (not used yet).
            rclcpp::Publisher<geometry_msgs::msg::PoseStamped>::SharedPtr pub_target_pose_;
            rclcpp::Publisher<geometry_msgs::msg::TwistStamped>::SharedPtr pub_target_twist_;

            rclcpp::TimerBase::SharedPtr timer_step_;    ///< Runs cb_step() every INTERVAL_TRANSITION.
            rclcpp::TimerBase::SharedPtr timer_land_;    ///< One-shot hover timer that triggers cb_land().

            // Send timers: cb_step() starts one, and it sends its request once, then cancels itself.
            rclcpp::TimerBase::SharedPtr timer_send_mode_req_;
            rclcpp::TimerBase::SharedPtr timer_send_arm_req_;
            rclcpp::TimerBase::SharedPtr timer_send_takeoff_req_;
            rclcpp::TimerBase::SharedPtr timer_send_stream_rate_;

            // Timeout timers: started when a request is sent. They mark the request failed if no response came within TIMEOUT_CLI_REQ.
            rclcpp::TimerBase::SharedPtr timeout_send_mode_req_;
            rclcpp::TimerBase::SharedPtr timeout_send_arm_req_;
            rclcpp::TimerBase::SharedPtr timeout_send_takeoff_req_;
            rclcpp::TimerBase::SharedPtr timeout_send_stream_rate_;

            /// Stores the MAVROS state and sets the connected, mode, armed, landed and emergency flags.
            void cb_state(const mavros_msgs::msg::State& msg);

            /// Sets the TELEMETRY_ACTIVE flag, stores the local pose and starts the hover timer once the target altitude is reached.
            void cb_pose(const geometry_msgs::msg::PoseStamped& msg);

            /// Local velocity callback (not used yet).
            void cb_twist(const geometry_msgs::msg::TwistStamped& msg);

            /// Battery callback (not used yet).
            void cb_batt_state(const sensor_msgs::msg::BatteryState& msg);

            /// Steps the state machine and starts the send timer for the request the current state needs, if it is not sent or has failed.
            void cb_step();

            /// Ends the hover provided the drone is at the desired altitude so cb_step() requests LAND mode, then cancels the hover timer.
            void cb_land();

            std::string target_mode_;    ///< Mode that the next SetMode request asks for (GUIDED or LAND).

            /// Sends a SetMode request. It succeeds only if MAVROS reports `mode` when the response arrives.
            void cb_send_mode_req(const std::string& mode);
            /// Sends an arm request.
            void cb_send_arm_req();
            /// Sends a takeoff request to DESIRED_ALT and sets the TAKEOFF_REQUEST_ACCEPTED flag from the response.
            void cb_send_takeoff_req();
            /// Asks for all telemetry streams at TELEMETRY_FREQ. Succeeds only if MAVROS reports a connection when the response arrives.
            void cb_send_stream_rate_req();

            /// If the SetMode request is still waiting, drops it and marks it failed. Otherwise cancels the timeout timer.
            void cb_timeout_send_mode_req();
            /// If the arm request is still waiting, drops it and marks it failed. Otherwise cancels the timeout timer.
            void cb_timeout_send_arm_req();
            /// If the takeoff request is still waiting, drops it and marks it failed. Otherwise cancels the timeout timer.
            void cb_timeout_send_takeoff_req();
            /// If the StreamRate request is still waiting, drops it and marks it failed. Otherwise cancels the timeout timer.
            void cb_timeout_send_stream_rate_req();

            void initialize_clients();
            void initialize_subs();
            void initialize_pubs();
            void initialize_timers();

            /**
             * @brief Builds the flight sequence states, their transitions and their flags.
             * @return The states, with disconnected as the initial state.
             */
            static std::vector<std::unique_ptr<state_machine::State>> initialize_states();
    };
}