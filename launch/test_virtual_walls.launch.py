"""
test_virtual_walls.launch.py - Launch file for testing virtual walls

This launch file starts the C++ example wall publisher node.
It can be extended to include the full Nav2 stack and RViz for
complete testing of the virtual wall functionality.

Usage:
    ros2 launch virtual_wall_layer test_virtual_walls.launch.py

For full navigation testing, you would typically:
1. Launch your robot's bringup (including Nav2)
2. Launch this file to start publishing virtual walls
3. Use RViz to visualize the costmap and walls

Author: Virtual Wall Layer Developers
License: Apache-2.0
"""

from launch import LaunchDescription
from launch_ros.actions import Node
from launch.actions import DeclareLaunchArgument
from launch.substitutions import LaunchConfiguration


def generate_launch_description():
    """
    Generate the launch description for testing virtual walls.

    Returns:
        LaunchDescription: The complete launch description
    """

    # Declare launch arguments
    # These can be overridden when launching:
    #   ros2 launch virtual_wall_layer test_virtual_walls.launch.py use_python:=true

    use_python_arg = DeclareLaunchArgument(
        'use_python',
        default_value='false',
        description='Use Python example instead of C++ (true/false)'
    )

    # C++ Wall Publisher Node
    # This publishes a sample set of virtual walls to the /virtual_walls topic
    cpp_wall_publisher = Node(
        package='virtual_wall_layer',
        executable='publish_walls_example',
        name='wall_publisher',
        output='screen',
        parameters=[{
            # You can add node parameters here if needed
        }],
        # Only start if use_python is false
        condition=None  # Always start for simplicity
    )

    # ================================================================
    # OPTIONAL: Uncomment the sections below to add more functionality
    # ================================================================

    # Python Wall Publisher Node (alternative to C++)
    # Uncomment to use Python version instead
    #
    # python_wall_publisher = Node(
    #     package='virtual_wall_layer',
    #     executable='publish_walls_example.py',
    #     name='wall_publisher_py',
    #     output='screen',
    # )

    # RViz2 for visualization
    # Uncomment to automatically launch RViz with the costmap display
    #
    # rviz_node = Node(
    #     package='rviz2',
    #     executable='rviz2',
    #     name='rviz2',
    #     output='screen',
    #     arguments=['-d', '/path/to/your/rviz/config.rviz'],
    # )

    # Static Transform Publisher
    # Useful for testing without a full robot setup
    # Uncomment to publish a static transform from map to base_link
    #
    # static_tf = Node(
    #     package='tf2_ros',
    #     executable='static_transform_publisher',
    #     name='static_tf_map_to_base',
    #     arguments=['0', '0', '0', '0', '0', '0', 'map', 'base_link'],
    # )

    # Include Nav2 Bringup
    # Uncomment to include the full Nav2 navigation stack
    # Make sure you have nav2_bringup installed and configured
    #
    # from launch.actions import IncludeLaunchDescription
    # from launch.launch_description_sources import PythonLaunchDescriptionSource
    # from ament_index_python.packages import get_package_share_directory
    # import os
    #
    # nav2_bringup_dir = get_package_share_directory('nav2_bringup')
    # nav2_launch = IncludeLaunchDescription(
    #     PythonLaunchDescriptionSource(
    #         os.path.join(nav2_bringup_dir, 'launch', 'bringup_launch.py')
    #     ),
    #     launch_arguments={
    #         'params_file': '/path/to/your/nav2_params.yaml',
    #         'use_sim_time': 'true',
    #     }.items()
    # )

    # ================================================================
    # Build and return the launch description
    # ================================================================

    return LaunchDescription([
        # Launch arguments
        use_python_arg,

        # Nodes to launch
        cpp_wall_publisher,

        # Uncomment to add more nodes:
        # python_wall_publisher,
        # rviz_node,
        # static_tf,
        # nav2_launch,
    ])
