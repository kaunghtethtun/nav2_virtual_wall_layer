#!/usr/bin/env python3
"""
publish_walls_example.py - Example Python node that publishes virtual walls

This example demonstrates how to create a ROS2 Python node that publishes
virtual wall definitions to the virtual_wall_layer plugin. It creates
a rectangular boundary with a diagonal wall inside.

Usage:
    ros2 run virtual_wall_layer publish_walls_example.py

Author: Virtual Wall Layer Developers
License: Apache-2.0
"""

import rclpy
from rclpy.node import Node
from rclpy.qos import QoSProfile, QoSDurabilityPolicy, QoSReliabilityPolicy
from geometry_msgs.msg import Point
from std_msgs.msg import Header
from virtual_wall_layer.msg import VirtualWall, VirtualWallArray


class WallPublisher(Node):
    """
    A ROS2 node that publishes virtual wall definitions.

    This class demonstrates the proper way to publish virtual walls
    to the virtual_wall_layer costmap plugin. It uses transient_local
    QoS to ensure the walls are received even by late-joining subscribers.

    Attributes:
        publisher_: The ROS2 publisher for VirtualWallArray messages
        timer_: Timer for periodic publishing
    """

    def __init__(self):
        """
        Initialize the WallPublisher node.

        Sets up the publisher with proper QoS settings and creates a timer
        to periodically publish the wall definitions.
        """
        super().__init__('wall_publisher')

        self.get_logger().info('Starting Virtual Wall Publisher Example (Python)')

        # Configure QoS profile for reliable delivery with transient_local durability
        # This ensures:
        # 1. Messages are delivered reliably (not dropped)
        # 2. Late-joining subscribers receive the last published message
        qos_profile = QoSProfile(
            depth=10,
            durability=QoSDurabilityPolicy.TRANSIENT_LOCAL,
            reliability=QoSReliabilityPolicy.RELIABLE
        )

        # Create the publisher for virtual walls
        self.publisher_ = self.create_publisher(
            VirtualWallArray,
            '/virtual_walls',  # Topic name - must match the layer's wall_topic parameter
            qos_profile
        )

        # Create a timer to publish walls periodically
        # In a real application, you might publish once or on demand instead
        self.timer_ = self.create_timer(
            1.0,  # Publish every 1 second
            self.publish_walls
        )

        self.get_logger().info('Publisher created on topic: /virtual_walls')

    def make_point(self, x: float, y: float, z: float = 0.0) -> Point:
        """
        Helper function to create a Point message.

        Args:
            x: X coordinate in meters
            y: Y coordinate in meters
            z: Z coordinate in meters (default: 0.0)

        Returns:
            Point: The created point message
        """
        point = Point()
        point.x = x
        point.y = y
        point.z = z
        return point

    def make_wall(
        self,
        start_x: float,
        start_y: float,
        end_x: float,
        end_y: float,
        thickness: float = 0.0
    ) -> VirtualWall:
        """
        Helper function to create a VirtualWall message.

        Args:
            start_x: Start X coordinate
            start_y: Start Y coordinate
            end_x: End X coordinate
            end_y: End Y coordinate
            thickness: Wall thickness in meters (0 = use default)

        Returns:
            VirtualWall: The created wall message
        """
        wall = VirtualWall()
        wall.start = self.make_point(start_x, start_y)
        wall.end = self.make_point(end_x, end_y)
        wall.thickness = thickness
        return wall

    def publish_walls(self):
        """
        Timer callback that publishes the virtual walls.

        This function creates a VirtualWallArray message containing
        example walls and publishes it to the topic.
        """
        # Create the message to hold all walls
        msg = VirtualWallArray()

        # Set the header with current timestamp and frame
        msg.header = Header()
        msg.header.stamp = self.get_clock().now().to_msg()
        msg.header.frame_id = 'map'  # Must match your costmap's global frame

        # ================================================================
        # Example 1: Create a 2m x 2m rectangular boundary
        # ================================================================
        # The rectangle is centered at (0, 0) with corners at:
        #   (-1, -1), (1, -1), (1, 1), (-1, 1)
        #
        #  (-1, 1) -------- (1, 1)
        #     |              |
        #     |    Robot     |
        #     |    Area      |
        #     |              |
        # (-1, -1) ------- (1, -1)

        # Bottom wall: from (-1, -1) to (1, -1)
        msg.walls.append(self.make_wall(-1.0, -1.0, 1.0, -1.0, 0.1))

        # Right wall: from (1, -1) to (1, 1)
        msg.walls.append(self.make_wall(1.0, -1.0, 1.0, 1.0, 0.1))

        # Top wall: from (1, 1) to (-1, 1)
        msg.walls.append(self.make_wall(1.0, 1.0, -1.0, 1.0, 0.1))

        # Left wall: from (-1, 1) to (-1, -1)
        msg.walls.append(self.make_wall(-1.0, 1.0, -1.0, -1.0, 0.1))

        # ================================================================
        # Example 2: Add a diagonal wall inside the rectangle
        # ================================================================
        # This creates a barrier from bottom-left to top-right
        # with a thicker wall (0.15m) for visibility
        #
        #  (-1, 1) -------- (1, 1)
        #     |         /    |
        #     |       /      |
        #     |     /        |
        #     |   /          |
        # (-1, -1) ------- (1, -1)

        msg.walls.append(self.make_wall(-0.5, -0.5, 0.5, 0.5, 0.15))

        # Publish the walls
        self.publisher_.publish(msg)

        self.get_logger().info(f'Published {len(msg.walls)} virtual walls')


def main(args=None):
    """
    Main entry point for the wall publisher example.

    Initializes ROS2, creates the publisher node, and spins until shutdown.

    Args:
        args: Command line arguments (default: None)
    """
    # Initialize ROS2
    rclpy.init(args=args)

    # Create the node
    node = WallPublisher()

    node.get_logger().info('Wall Publisher is running. Press Ctrl+C to stop.')

    try:
        # Spin the node
        rclpy.spin(node)
    except KeyboardInterrupt:
        node.get_logger().info('Shutting down...')
    finally:
        # Clean up
        node.destroy_node()
        rclpy.shutdown()


if __name__ == '__main__':
    main()
