from launch import LaunchDescription
from launch.actions import DeclareLaunchArgument
from launch.substitutions import LaunchConfiguration, PathJoinSubstitution
from launch_ros.actions import Node
from launch_ros.substitutions import FindPackageShare


def generate_launch_description():
    fcu_url = LaunchConfiguration('fcu_url')

    mavros_share = FindPackageShare('mavros')
    apm_config = PathJoinSubstitution([mavros_share, 'launch', 'apm_config.yaml'])
    apm_pluginlists = PathJoinSubstitution([mavros_share, 'launch', 'apm_pluginlists.yaml'])

    return LaunchDescription([
        DeclareLaunchArgument('fcu_url', default_value='tcp://127.0.0.1:5762',
                              description='FCU connection (SITL SERIAL1)'),

        Node(
            package='mavros',
            executable='mavros_node',
            output='screen',
            parameters=[
                apm_config,
                apm_pluginlists,
                {
                    'fcu_url': fcu_url
                },
            ],
        ),

        Node(
            package='drone_test',
            executable='drone_test_node',
            output='screen',
            emulate_tty=True,
        ),

    ])
