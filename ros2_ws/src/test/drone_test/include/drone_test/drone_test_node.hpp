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

namespace drone_test {
    namespace constants {
        constexpr int QOS_DEPTH = 10;
        constexpr auto MAX_ARMED_DURATION = std::chrono::seconds(10);

        namespace flags {
            constexpr char CONNECTION_SECURED[] = "CONNECTION_SECURED";
            constexpr char MODE_SET_SUCCESSFULLY[] = "MODE_SET_SUCCESSFULLY";
            constexpr char ARMING_REQUEST_ACCEPTED[] = "ARMING_REQUEST_ACCEPTED";
            constexpr char TAKEOFF_REQUEST_ACCEPTED[] = "TAKEOFF_REQUEST_ACCEPTED";
            constexpr char TAKEOFF_COMPLETED_SUCCESSFULLY[] = "TAKEOFF_COMPLETED_SUCCESSFULLY";
            constexpr char DESCEND_COMPLETED_SUCCESSFULLY[] = "DESCEND_COMPLETED_SUCCESSFULLY";
            constexpr char EMERGENCY_INITIATED[] = "EMERGENCY_INITIATED";
        }
    }

    struct State {
        std::string name;
        State* next_state;
        std::unordered_map<std::string, bool> flags;
        bool emergency = false;
    };

    class DroneTest : public rclcpp::Node {
        public:
            DroneTest();
            ~DroneTest() = default;

        private:

            State disconnected_;
            State connected_;
            State mode_set_;
            State armed_;
            State taking_off_;
            State landed_in_air_;
            State landed_;
            State emergency_;

            mavros_msgs::msg::State current_state_;
            geometry_msgs::msg::PoseStamped current_pose_;
            geometry_msgs::msg::TwistStamped current_twist_;
            mavros_msgs::msg::ExtendedState current_extended_state_;
            sensor_msgs::msg::BatteryState current_battery_state_;

            rclcpp::Client<mavros_msgs::srv::SetMode>::SharedPtr cli_set_mode_;
            rclcpp::Client<mavros_msgs::srv::CommandBool>::SharedPtr cli_arm_;
            rclcpp::Client<mavros_msgs::srv::CommandTOL>::SharedPtr cli_takeoff_;

            rclcpp::Subscription<mavros_msgs::msg::State>::SharedPtr sub_state_;
            rclcpp::Subscription<geometry_msgs::msg::PoseStamped>::SharedPtr sub_pose_;
            rclcpp::Subscription<geometry_msgs::msg::TwistStamped>::SharedPtr sub_twist_;
            rclcpp::Subscription<mavros_msgs::msg::ExtendedState>::SharedPtr sub_extended_state_;
            rclcpp::Subscription<sensor_msgs::msg::BatteryState>::SharedPtr sub_battery_state_;
            
            rclcpp::Publisher<geometry_msgs::msg::PoseStamped>::SharedPtr pub_target_pose_;
            rclcpp::Publisher<geometry_msgs::msg::TwistStamped>::SharedPtr pub_target_twist_;

            void cb_state(const mavros_msgs::msg::State& msg);
            void cb_pose(const geometry_msgs::msg::PoseStamped& msg);
            void cb_twist(const geometry_msgs::msg::TwistStamped& msg);
            void cb_extended_state(const mavros_msgs::msg::ExtendedState& msg);
            void cb_batt_state(const sensor_msgs::msg::BatteryState& msg);

            void initialize_clients();
            void initialize_subs();
            void initialize_pubs();
            void initialize_states();
            void transition();
    };
}