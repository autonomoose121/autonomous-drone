from launch import LaunchDescription
from launch.actions import DeclareLaunchArgument, IncludeLaunchDescription
from launch.conditions import IfCondition
from launch_xml.launch_description_sources import XMLLaunchDescriptionSource
from launch.substitutions import LaunchConfiguration, PathJoinSubstitution
from launch_ros.actions import Node
from launch_ros.substitutions import FindPackageShare


def generate_launch_description():
    # Argument values
    fcu_url = LaunchConfiguration('fcu_url')
    start_lichtblick = LaunchConfiguration('lichtblick')

    # Paths
    mavros_share = FindPackageShare('mavros')
    apm_config = PathJoinSubstitution([mavros_share, 'launch', 'apm_config.yaml'])
    apm_pluginlists = PathJoinSubstitution([mavros_share, 'launch', 'apm_pluginlists.yaml'])

    # Launch arguments
    fcu_url_arg = DeclareLaunchArgument(
        'fcu_url', default_value='tcp://127.0.0.1:5762',
        description='FCU connection (SITL SERIAL1)')
    lichtblick_arg = DeclareLaunchArgument(
        'lichtblick', default_value='true',
        description='Start foxglove_bridge so Lichtblick can connect')

    foxglovebridge = IncludeLaunchDescription(
        XMLLaunchDescriptionSource(PathJoinSubstitution(
            [FindPackageShare('foxglove_bridge'), 'launch', 'foxglove_bridge_launch.xml'])),
        condition=IfCondition(start_lichtblick),
    )

    mavros = Node(
        package='mavros',
        executable='mavros_node',
        output='screen',
        parameters=[apm_config, apm_pluginlists, {'fcu_url': fcu_url}],
    )

    drone_test = Node(
        package='drone_test',
        executable='drone_test_node',
        output='screen',
        emulate_tty=True,
    )

    return LaunchDescription([
        fcu_url_arg,
        lichtblick_arg,
        foxglovebridge,
        mavros,
        drone_test,
    ])
