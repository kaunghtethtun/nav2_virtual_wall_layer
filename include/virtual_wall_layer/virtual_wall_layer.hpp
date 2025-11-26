/**
 * @file virtual_wall_layer.hpp
 * @brief Header file for the Virtual Wall Layer costmap plugin
 *
 * This plugin allows software-defined virtual walls to be added to the Nav2 costmap.
 * Virtual walls act as lethal obstacles that robots will avoid during navigation.
 *
 * @author Virtual Wall Layer Developers
 * @license Apache-2.0
 */

#ifndef VIRTUAL_WALL_LAYER__VIRTUAL_WALL_LAYER_HPP_
#define VIRTUAL_WALL_LAYER__VIRTUAL_WALL_LAYER_HPP_

#include <memory>
#include <mutex>
#include <string>
#include <vector>

#include "rclcpp/rclcpp.hpp"
#include "nav2_costmap_2d/costmap_layer.hpp"
#include "nav2_costmap_2d/layered_costmap.hpp"
#include "geometry_msgs/msg/point.hpp"
#include "tf2_ros/buffer.h"
#include "tf2_ros/transform_listener.h"
#include "virtual_wall_layer/msg/virtual_wall.hpp"
#include "virtual_wall_layer/msg/virtual_wall_array.hpp"

namespace virtual_wall_layer
{

/**
 * @class VirtualWallLayer
 * @brief A Nav2 costmap layer plugin that adds virtual walls to the costmap
 *
 * This class implements a costmap layer that subscribes to virtual wall messages
 * and draws them as lethal obstacles on the costmap. The walls are defined as
 * line segments with configurable thickness.
 *
 * Features:
 * - Thread-safe wall updates via mutex protection
 * - Configurable wall thickness (per-wall and default)
 * - Efficient bounds calculation
 * - Bresenham's line algorithm for rasterization
 * - Frame transformation support (optional)
 *
 * @see nav2_costmap_2d::CostmapLayer
 */
class VirtualWallLayer : public nav2_costmap_2d::CostmapLayer
{
public:
  /**
   * @brief Constructor for VirtualWallLayer
   *
   * Initializes the layer with default bounds covering no area.
   */
  VirtualWallLayer();

  /**
   * @brief Destructor for VirtualWallLayer
   *
   * Cleans up resources and unsubscribes from topics.
   */
  virtual ~VirtualWallLayer();

  /**
   * @brief Initializes the layer with parameters and subscriptions
   *
   * This method is called by the costmap when the layer is first loaded.
   * It reads parameters from the parameter server and sets up the
   * subscription to virtual wall messages.
   *
   * Parameters:
   * - enabled (bool): Whether the layer is enabled (default: true)
   * - wall_topic (string): Topic to subscribe to for wall messages (default: "/virtual_walls")
   * - default_thickness (double): Default wall thickness in meters (default: 0.1)
   *
   * @return void
   */
  virtual void onInitialize() override;

  /**
   * @brief Updates the bounds that need to be updated in the costmap
   *
   * This method calculates the area affected by virtual walls and updates
   * the bounds parameters accordingly. Only the area containing walls
   * will be marked for update.
   *
   * @param robot_x Current robot X position (unused)
   * @param robot_y Current robot Y position (unused)
   * @param robot_yaw Current robot yaw (unused)
   * @param min_x Reference to minimum X bound to update
   * @param min_y Reference to minimum Y bound to update
   * @param max_x Reference to maximum X bound to update
   * @param max_y Reference to maximum Y bound to update
   */
  virtual void updateBounds(
    double robot_x, double robot_y, double robot_yaw,
    double * min_x, double * min_y, double * max_x, double * max_y) override;

  /**
   * @brief Updates the costs in the master costmap
   *
   * This method draws all virtual walls onto the costmap using the
   * Bresenham line algorithm. Each wall is marked as a lethal obstacle.
   *
   * @param master_grid Reference to the master costmap
   * @param min_i Minimum X cell index to update
   * @param min_j Minimum Y cell index to update
   * @param max_i Maximum X cell index to update
   * @param max_j Maximum Y cell index to update
   */
  virtual void updateCosts(
    nav2_costmap_2d::Costmap2D & master_grid,
    int min_i, int min_j, int max_i, int max_j) override;

  /**
   * @brief Resets the layer to its initial state
   *
   * Clears all costs in the layer's costmap.
   */
  virtual void reset() override;

  /**
   * @brief Called when the robot's footprint changes
   *
   * Currently a no-op as virtual walls are independent of footprint.
   */
  virtual void onFootprintChanged() override;

  /**
   * @brief Activates the layer
   *
   * Called when the layer should start processing data.
   */
  void activate() override;

  /**
   * @brief Deactivates the layer
   *
   * Called when the layer should stop processing data.
   */
  void deactivate() override;

  /**
   * @brief Check if the layer should clear area on reset
   *
   * @return false (virtual walls should not clear on reset)
   */
  virtual bool isClearable() override { return false; }

private:
  /**
   * @brief Callback for virtual wall messages
   *
   * Thread-safely stores received walls for processing in updateCosts.
   *
   * @param msg Shared pointer to the received VirtualWallArray message
   */
  void wallsCallback(const virtual_wall_layer::msg::VirtualWallArray::SharedPtr msg);

  /**
   * @brief Draws a line on the costmap using Bresenham's algorithm
   *
   * Sets all cells along the line from (x0,y0) to (x1,y1) to LETHAL_OBSTACLE.
   *
   * @param x0 Starting X cell coordinate
   * @param y0 Starting Y cell coordinate
   * @param x1 Ending X cell coordinate
   * @param y1 Ending Y cell coordinate
   */
  void drawLine(int x0, int y0, int x1, int y1);

  /**
   * @brief Draws a thick line on the costmap
   *
   * Draws multiple parallel lines to create a wall with the specified thickness.
   * The thickness is achieved by drawing lines at perpendicular offsets.
   *
   * @param x0 Starting X world coordinate
   * @param y0 Starting Y world coordinate
   * @param x1 Ending X world coordinate
   * @param y1 Ending Y world coordinate
   * @param thickness Wall thickness in meters
   */
  void drawThickLine(double x0, double y0, double x1, double y1, double thickness);

  /**
   * @brief Transforms a point from one frame to another
   *
   * Currently returns the point unchanged. TF transformation code is
   * prepared but commented out for future use.
   *
   * @param point The point to transform
   * @param target_frame The target frame to transform into
   * @return The transformed point (currently unchanged)
   */
  geometry_msgs::msg::Point transformPoint(
    const geometry_msgs::msg::Point & point,
    const std::string & target_frame);

  /// Subscription to virtual wall messages
  rclcpp::Subscription<virtual_wall_layer::msg::VirtualWallArray>::SharedPtr walls_subscription_;

  /// Current set of virtual walls (protected by mutex)
  std::vector<virtual_wall_layer::msg::VirtualWall> virtual_walls_;

  /// Mutex for thread-safe access to virtual_walls_
  std::mutex walls_mutex_;

  /// Topic name for wall subscription
  std::string wall_topic_;

  /// Default wall thickness in meters
  double default_thickness_;

  /// Whether walls need to be redrawn
  bool walls_updated_;

  /// TF buffer for frame transformations
  std::shared_ptr<tf2_ros::Buffer> tf_buffer_;

  /// TF listener for receiving transforms
  std::shared_ptr<tf2_ros::TransformListener> tf_listener_;

  /// Flag to track if layer is active
  bool active_;

  /// Bounds tracking for efficient updates
  double last_min_x_, last_min_y_, last_max_x_, last_max_y_;
};

}  // namespace virtual_wall_layer

#endif  // VIRTUAL_WALL_LAYER__VIRTUAL_WALL_LAYER_HPP_
