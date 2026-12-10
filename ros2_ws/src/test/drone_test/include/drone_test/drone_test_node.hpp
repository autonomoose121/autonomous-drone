#pragma once
#include <chrono>
#include "rclcpp/rclcpp.hpp"
#include "mavros_msgs/msg/state.hpp"
#include "geometry_msgs/msg/twist_stamped.hpp"
#include "geometry_msgs/msg/pose_stamped.hpp"
#include "mavros_msgs/msg/extended_state.hpp"
#include "sensor_msgs/msg/battery_state.hpp"
#include "mavros_msgs/srv/command_tol.hpp"
#include "mavros_msgs/srv/set_mode.hpp"
#include "mavros_msgs/srv/command_bool.hpp"
#include "state_machine/state_machine.hpp"

namespace drone_test {
    namespace constants {
        constexpr int QOS_DEPTH = 10;
        constexpr double DESIRED_ALT = 100;
        constexpr double ALT_ERR_RANGE = 2;
        constexpr auto ALT_HOLD_DURATION = std::chrono::seconds(10);
        constexpr auto STEP_INTERVAL = std::chrono::milliseconds(50);
        constexpr char GUIDED_MODE[] = "GUIDED";
        constexpr char LAND[] = "LAND";

        namespace flags {
            constexpr char CONNECTION_SECURED[] = "connection_secured";
            constexpr char MODE_SET_SUCCESSFULLY[] = "mode_set_successfully";
            constexpr char ARMING_REQUEST_ACCEPTED[] = "arming_request_accepted";
            constexpr char TAKEOFF_REQUEST_ACCEPTED[] = "takeoff_request_accepted";
            constexpr char TAKEOFF_COMPLETED_SUCCESSFULLY[] = "takeoff_completed_successfully";
            constexpr char DESCEND_COMPLETED_SUCCESSFULLY[] = "descend_completed_successfully";
            constexpr char EMERGENCY_INITIATED[] = "emergency_initiated";
        }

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

    class DroneTest : public rclcpp::Node ,protected state_machine::StateMachine {
        public:
            DroneTest();
            ~DroneTest() = default;

        private:
            mavros_msgs::msg::State mavros_state_;
            geometry_msgs::msg::PoseStamped current_pose_;
            geometry_msgs::msg::TwistStamped current_twist_;
            mavros_msgs::msg::ExtendedState current_extended_state_;
            sensor_msgs::msg::BatteryState current_battery_state_;

            rclcpp::Client<mavros_msgs::srv::SetMode>::SharedPtr cli_set_mode_;
            rclcpp::Client<mavros_msgs::srv::CommandBool>::SharedPtr cli_arm_;
            rclcpp::Client<mavros_msgs::srv::CommandTOL>::SharedPtr cli_takeoff_;

            bool sent_mode_req = false;
            bool sent_arm_req = false;
            bool sent_takeoff_req = false;
            bool alt_hold_timer_started = false;

            rclcpp::Subscription<mavros_msgs::msg::State>::SharedPtr sub_state_;
            rclcpp::Subscription<geometry_msgs::msg::PoseStamped>::SharedPtr sub_pose_;
            rclcpp::Subscription<geometry_msgs::msg::TwistStamped>::SharedPtr sub_twist_;
            rclcpp::Subscription<mavros_msgs::msg::ExtendedState>::SharedPtr sub_extended_state_;
            rclcpp::Subscription<sensor_msgs::msg::BatteryState>::SharedPtr sub_battery_state_;
            
            rclcpp::Publisher<geometry_msgs::msg::PoseStamped>::SharedPtr pub_target_pose_;
            rclcpp::Publisher<geometry_msgs::msg::TwistStamped>::SharedPtr pub_target_twist_;

            rclcpp::TimerBase::SharedPtr timer_step;
            rclcpp::TimerBase::SharedPtr timer_land;


            void cb_state(const mavros_msgs::msg::State& msg);
            void cb_pose(const geometry_msgs::msg::PoseStamped& msg);
            void cb_twist(const geometry_msgs::msg::TwistStamped& msg);
            void cb_extended_state(const mavros_msgs::msg::ExtendedState& msg);
            void cb_batt_state(const sensor_msgs::msg::BatteryState& msg);

            void cb_step();
            void cb_land();

            void initialize_clients();
            void initialize_subs();
            void initialize_pubs();
            void initialize_timers();

            static std::vector<std::unique_ptr<state_machine::State>> initialize_states();
    };
}