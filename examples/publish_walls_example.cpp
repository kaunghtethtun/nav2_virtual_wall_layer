/**
 * @file publish_walls_example.cpp
 * @brief Example C++ node that publishes virtual walls
 *
 * This example demonstrates how to create a ROS2 node that publishes
 * virtual wall definitions to the virtual_wall_layer plugin. It creates
 * a rectangular boundary with a diagonal wall inside.
 *
 * Usage:
 *   ros2 run virtual_wall_layer publish_walls_example
 *
 * @author Virtual Wall Layer Developers
 * @license Apache-2.0
 */

#include <chrono>
#include <memory>
#include <string>
#include <vector>

#include "rclcpp/rclcpp.hpp"
#include "geometry_msgs/msg/point.hpp"
#include "virtual_wall_layer/msg/virtual_wall.hpp"
#include "virtual_wall_layer/msg/virtual_wall_array.hpp"

using namespace std::chrono_literals;

/**
 * @class WallPublisher
 * @brief A ROS2 node that publishes virtual wall definitions
 *
 * This class demonstrates the proper way to publish virtual walls
 * to the virtual_wall_layer costmap plugin. It uses transient_local
 * QoS to ensure the walls are received even by late-joining subscribers.
 */
class WallPublisher : public rclcpp::Node
{
public:
  /**
   * @brief Constructs the WallPublisher node
   *
   * Sets up the publisher with proper QoS settings and creates a timer
   * to periodically publish the wall definitions.
   */
  WallPublisher()
  : Node("wall_publisher")
  {
    RCLCPP_INFO(this->get_logger(), "Starting Virtual Wall Publisher Example");

    // Configure QoS profile for reliable delivery with transient_local durability
    // This ensures:
    // 1. Messages are delivered reliably (not dropped)
    // 2. Late-joining subscribers receive the last published message
    rclcpp::QoS qos_profile(10);
    qos_profile.transient_local();
    qos_profile.reliable();

    // Create the publisher for virtual walls
    publisher_ = this->create_publisher<virtual_wall_layer::msg::VirtualWallArray>(
      "/virtual_walls",  // Topic name - must match the layer's wall_topic parameter
      qos_profile);

    // Create a timer to publish walls periodically
    // In a real application, you might publish once or on demand instead
    timer_ = this->create_wall_timer(
      1000ms,  // Publish every 1 second
      std::bind(&WallPublisher::publish_walls, this));

    RCLCPP_INFO(this->get_logger(), "Publisher created on topic: /virtual_walls");
  }

private:
  /**
   * @brief Helper function to create a Point message
   *
   * @param x X coordinate in meters
   * @param y Y coordinate in meters
   * @param z Z coordinate in meters (default: 0.0)
   * @return geometry_msgs::msg::Point The created point message
   */
  geometry_msgs::msg::Point make_point(double x, double y, double z = 0.0)
  {
    geometry_msgs::msg::Point point;
    point.x = x;
    point.y = y;
    point.z = z;
    return point;
  }

  /**
   * @brief Helper function to create a VirtualWall message
   *
   * @param start_x Start X coordinate
   * @param start_y Start Y coordinate
   * @param end_x End X coordinate
   * @param end_y End Y coordinate
   * @param thickness Wall thickness in meters (0 = use default)
   * @return virtual_wall_layer::msg::VirtualWall The created wall message
   */
  virtual_wall_layer::msg::VirtualWall make_wall(
    double start_x, double start_y,
    double end_x, double end_y,
    float thickness = 0.0f)
  {
    virtual_wall_layer::msg::VirtualWall wall;
    wall.start = make_point(start_x, start_y);
    wall.end = make_point(end_x, end_y);
    wall.thickness = thickness;
    return wall;
  }

  /**
   * @brief Timer callback that publishes the virtual walls
   *
   * This function creates a VirtualWallArray message containing
   * example walls and publishes it to the topic.
   */
  void publish_walls()
  {
    // Create the message to hold all walls
    auto msg = virtual_wall_layer::msg::VirtualWallArray();

    // Set the header with current timestamp and frame
    msg.header.stamp = this->now();
    msg.header.frame_id = "map";  // Must match your costmap's global frame

    // ================================================================
    // Example 1: Create a 2m x 2m rectangular boundary
    // ================================================================
    // The rectangle is centered at (0, 0) with corners at:
    //   (-1, -1), (1, -1), (1, 1), (-1, 1)
    //
    //  (-1, 1) -------- (1, 1)
    //     |              |
    //     |    Robot     |
    //     |    Area      |
    //     |              |
    // (-1, -1) ------- (1, -1)

    // Bottom wall: from (-1, -1) to (1, -1)
    msg.walls.push_back(make_wall(-1.0, -1.0, 1.0, -1.0, 0.1f));

    // Right wall: from (1, -1) to (1, 1)
    msg.walls.push_back(make_wall(1.0, -1.0, 1.0, 1.0, 0.1f));

    // Top wall: from (1, 1) to (-1, 1)
    msg.walls.push_back(make_wall(1.0, 1.0, -1.0, 1.0, 0.1f));

    // Left wall: from (-1, 1) to (-1, -1)
    msg.walls.push_back(make_wall(-1.0, 1.0, -1.0, -1.0, 0.1f));

    // ================================================================
    // Example 2: Add a diagonal wall inside the rectangle
    // ================================================================
    // This creates a barrier from bottom-left to top-right
    // with a thicker wall (0.15m) for visibility
    //
    //  (-1, 1) -------- (1, 1)
    //     |         /    |
    //     |       /      |
    //     |     /        |
    //     |   /          |
    // (-1, -1) ------- (1, -1)

    msg.walls.push_back(make_wall(-0.5, -0.5, 0.5, 0.5, 0.15f));

    // Publish the walls
    publisher_->publish(msg);

    RCLCPP_INFO(this->get_logger(),
      "Published %zu virtual walls", msg.walls.size());
  }

  /// Publisher for virtual wall messages
  rclcpp::Publisher<virtual_wall_layer::msg::VirtualWallArray>::SharedPtr publisher_;

  /// Timer for periodic publishing
  rclcpp::TimerBase::SharedPtr timer_;
};

/**
 * @brief Main entry point for the wall publisher example
 *
 * Initializes ROS2, creates the publisher node, and spins until shutdown.
 *
 * @param argc Argument count
 * @param argv Argument values
 * @return int Exit code (0 for success)
 */
int main(int argc, char * argv[])
{
  // Initialize ROS2
  rclcpp::init(argc, argv);

  // Create and spin the node
  auto node = std::make_shared<WallPublisher>();

  RCLCPP_INFO(node->get_logger(),
    "Wall Publisher is running. Press Ctrl+C to stop.");

  rclcpp::spin(node);

  // Clean shutdown
  rclcpp::shutdown();

  return 0;
}
