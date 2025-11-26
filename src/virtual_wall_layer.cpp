/**
 * @file virtual_wall_layer.cpp
 * @brief Implementation of the Virtual Wall Layer costmap plugin
 *
 * This file implements the VirtualWallLayer class which adds software-defined
 * virtual walls to the Nav2 costmap system.
 *
 * @author Virtual Wall Layer Developers
 * @license Apache-2.0
 */

#include "virtual_wall_layer/virtual_wall_layer.hpp"

#include <algorithm>
#include <cmath>
#include <string>
#include <vector>

#include "pluginlib/class_list_macros.hpp"
#include "nav2_costmap_2d/costmap_math.hpp"

// Register this class as a plugin
PLUGINLIB_EXPORT_CLASS(virtual_wall_layer::VirtualWallLayer, nav2_costmap_2d::Layer)

namespace virtual_wall_layer
{

VirtualWallLayer::VirtualWallLayer()
: walls_updated_(false),
  active_(false),
  last_min_x_(std::numeric_limits<double>::max()),
  last_min_y_(std::numeric_limits<double>::max()),
  last_max_x_(std::numeric_limits<double>::lowest()),
  last_max_y_(std::numeric_limits<double>::lowest())
{
  // Constructor - initialize with invalid bounds
}

VirtualWallLayer::~VirtualWallLayer()
{
  // Destructor - cleanup handled by smart pointers
}

void VirtualWallLayer::onInitialize()
{
  RCLCPP_INFO(logger_, "Initializing VirtualWallLayer plugin");

  // Get the node from the parent
  auto node = node_.lock();
  if (!node) {
    RCLCPP_ERROR(logger_, "Failed to get node handle during initialization");
    return;
  }

  // Declare and get parameters
  declareParameter("enabled", rclcpp::ParameterValue(true));
  declareParameter("wall_topic", rclcpp::ParameterValue("/virtual_walls"));
  declareParameter("default_thickness", rclcpp::ParameterValue(0.1));

  node->get_parameter(name_ + ".enabled", enabled_);
  node->get_parameter(name_ + ".wall_topic", wall_topic_);
  node->get_parameter(name_ + ".default_thickness", default_thickness_);

  RCLCPP_INFO(logger_, "VirtualWallLayer parameters:");
  RCLCPP_INFO(logger_, "  enabled: %s", enabled_ ? "true" : "false");
  RCLCPP_INFO(logger_, "  wall_topic: %s", wall_topic_.c_str());
  RCLCPP_INFO(logger_, "  default_thickness: %.3f meters", default_thickness_);

  // Set up TF buffer and listener for potential frame transformations
  tf_buffer_ = std::make_shared<tf2_ros::Buffer>(node->get_clock());
  tf_listener_ = std::make_shared<tf2_ros::TransformListener>(*tf_buffer_);

  // Set up QoS profile with transient_local durability for reliable delivery
  // This ensures late-joining subscribers receive the last message
  rclcpp::QoS qos_profile(10);
  qos_profile.transient_local();
  qos_profile.reliable();

  // Create subscription to virtual wall messages
  walls_subscription_ = node->create_subscription<virtual_wall_layer::msg::VirtualWallArray>(
    wall_topic_,
    qos_profile,
    std::bind(&VirtualWallLayer::wallsCallback, this, std::placeholders::_1));

  RCLCPP_INFO(logger_, "VirtualWallLayer subscribed to topic: %s", wall_topic_.c_str());

  // Mark the costmap as needing update
  current_ = true;

  RCLCPP_INFO(logger_, "VirtualWallLayer initialization complete");
}

void VirtualWallLayer::wallsCallback(const virtual_wall_layer::msg::VirtualWallArray::SharedPtr msg)
{
  // Thread-safe update of virtual walls
  std::lock_guard<std::mutex> lock(walls_mutex_);

  RCLCPP_INFO(logger_, "Received %zu virtual walls", msg->walls.size());

  // Store the walls for processing in updateCosts
  virtual_walls_.clear();
  virtual_walls_.reserve(msg->walls.size());

  for (const auto & wall : msg->walls) {
    // Log each wall for debugging
    RCLCPP_DEBUG(logger_,
      "Wall from (%.2f, %.2f) to (%.2f, %.2f), thickness: %.3f",
      wall.start.x, wall.start.y,
      wall.end.x, wall.end.y,
      wall.thickness);

    virtual_walls_.push_back(wall);
  }

  // Mark that walls have been updated and need to be redrawn
  walls_updated_ = true;

  RCLCPP_INFO(logger_, "Virtual walls updated successfully");
}

void VirtualWallLayer::updateBounds(
  double /*robot_x*/, double /*robot_y*/, double /*robot_yaw*/,
  double * min_x, double * min_y, double * max_x, double * max_y)
{
  if (!enabled_) {
    return;
  }

  // Lock the walls for thread-safe access
  std::lock_guard<std::mutex> lock(walls_mutex_);

  if (virtual_walls_.empty()) {
    // No walls, nothing to update
    return;
  }

  // Calculate bounds based on all wall endpoints
  double layer_min_x = std::numeric_limits<double>::max();
  double layer_min_y = std::numeric_limits<double>::max();
  double layer_max_x = std::numeric_limits<double>::lowest();
  double layer_max_y = std::numeric_limits<double>::lowest();

  for (const auto & wall : virtual_walls_) {
    // Get thickness (use default if not set or zero)
    double thickness = (wall.thickness > 0.0f) ?
      static_cast<double>(wall.thickness) : default_thickness_;

    // Expand bounds to include both endpoints with thickness padding
    layer_min_x = std::min(layer_min_x, std::min(wall.start.x, wall.end.x) - thickness);
    layer_min_y = std::min(layer_min_y, std::min(wall.start.y, wall.end.y) - thickness);
    layer_max_x = std::max(layer_max_x, std::max(wall.start.x, wall.end.x) + thickness);
    layer_max_y = std::max(layer_max_y, std::max(wall.start.y, wall.end.y) + thickness);
  }

  // Store for later reference
  last_min_x_ = layer_min_x;
  last_min_y_ = layer_min_y;
  last_max_x_ = layer_max_x;
  last_max_y_ = layer_max_y;

  // Update the bounds passed by reference
  *min_x = std::min(*min_x, layer_min_x);
  *min_y = std::min(*min_y, layer_min_y);
  *max_x = std::max(*max_x, layer_max_x);
  *max_y = std::max(*max_y, layer_max_y);

  RCLCPP_DEBUG(logger_,
    "updateBounds: [%.2f, %.2f] to [%.2f, %.2f]",
    layer_min_x, layer_min_y, layer_max_x, layer_max_y);
}

void VirtualWallLayer::updateCosts(
  nav2_costmap_2d::Costmap2D & master_grid,
  int min_i, int min_j, int max_i, int max_j)
{
  if (!enabled_) {
    return;
  }

  // Lock the walls for thread-safe access
  std::lock_guard<std::mutex> lock(walls_mutex_);

  RCLCPP_DEBUG(logger_,
    "updateCosts: processing %zu walls in region [%d,%d] to [%d,%d]",
    virtual_walls_.size(), min_i, min_j, max_i, max_j);

  // Get the costmap information
  unsigned int size_x = master_grid.getSizeInCellsX();
  unsigned int size_y = master_grid.getSizeInCellsY();

  // Draw each virtual wall
  for (const auto & wall : virtual_walls_) {
    // Get wall thickness (use default if not set or zero)
    double thickness = (wall.thickness > 0.0f) ?
      static_cast<double>(wall.thickness) : default_thickness_;

    // Transform points if needed (currently just passes through)
    geometry_msgs::msg::Point start = transformPoint(wall.start, layered_costmap_->getGlobalFrameID());
    geometry_msgs::msg::Point end = transformPoint(wall.end, layered_costmap_->getGlobalFrameID());

    // Draw the wall with thickness
    drawThickLine(start.x, start.y, end.x, end.y, thickness);

    RCLCPP_DEBUG(logger_,
      "Drew wall from (%.2f, %.2f) to (%.2f, %.2f) with thickness %.3f",
      start.x, start.y, end.x, end.y, thickness);
  }

  // Update the master grid with our costs
  // Use updateWithMax to combine our layer with others
  if (!updateWithMax(master_grid, min_i, min_j, max_i, max_j)) {
    // If updateWithMax fails, manually copy costs
    unsigned char * master_array = master_grid.getCharMap();
    for (int j = min_j; j < max_j; j++) {
      for (int i = min_i; i < max_i; i++) {
        int index = master_grid.getIndex(i, j);
        unsigned char cost = costmap_[index];
        if (cost != nav2_costmap_2d::NO_INFORMATION) {
          master_array[index] = std::max(master_array[index], cost);
        }
      }
    }
  }

  // Mark walls as processed
  walls_updated_ = false;
}

void VirtualWallLayer::drawThickLine(
  double x0, double y0, double x1, double y1, double thickness)
{
  // Calculate the direction vector of the line
  double dx = x1 - x0;
  double dy = y1 - y0;
  double length = std::hypot(dx, dy);

  if (length < 1e-6) {
    // Line is too short, just mark the single cell
    unsigned int mx, my;
    if (worldToMap(x0, y0, mx, my)) {
      setCost(mx, my, nav2_costmap_2d::LETHAL_OBSTACLE);
    }
    return;
  }

  // Normalize the direction vector
  dx /= length;
  dy /= length;

  // Calculate perpendicular vector for thickness
  double perp_x = -dy;
  double perp_y = dx;

  // Get the resolution of the costmap
  double resolution = layered_costmap_->getCostmap()->getResolution();

  // Calculate number of parallel lines needed for thickness
  // We draw lines at intervals of resolution/2 for smooth coverage
  double half_thickness = thickness / 2.0;
  int num_lines = static_cast<int>(std::ceil(thickness / (resolution * 0.5)));
  num_lines = std::max(1, num_lines);  // At least one line

  // Draw parallel lines to create thickness
  for (int i = 0; i < num_lines; ++i) {
    // Calculate offset from center line
    double offset = -half_thickness + (thickness * i / std::max(1, num_lines - 1));
    if (num_lines == 1) {
      offset = 0.0;  // Single line at center
    }

    // Calculate offset points
    double offset_x0 = x0 + perp_x * offset;
    double offset_y0 = y0 + perp_y * offset;
    double offset_x1 = x1 + perp_x * offset;
    double offset_y1 = y1 + perp_y * offset;

    // Convert world coordinates to map coordinates
    unsigned int start_mx, start_my, end_mx, end_my;

    bool start_in_map = worldToMap(offset_x0, offset_y0, start_mx, start_my);
    bool end_in_map = worldToMap(offset_x1, offset_y1, end_mx, end_my);

    if (!start_in_map && !end_in_map) {
      // Both endpoints outside map, skip this line
      RCLCPP_DEBUG(logger_,
        "Line segment outside costmap bounds, skipping");
      continue;
    }

    // Draw the line even if only partially in bounds
    // The drawLine function will handle clipping
    drawLine(
      static_cast<int>(start_mx), static_cast<int>(start_my),
      static_cast<int>(end_mx), static_cast<int>(end_my));
  }
}

void VirtualWallLayer::drawLine(int x0, int y0, int x1, int y1)
{
  // Bresenham's line algorithm for rasterizing the line
  // This efficiently determines which cells the line passes through

  // Get costmap dimensions for bounds checking
  int size_x = static_cast<int>(getSizeInCellsX());
  int size_y = static_cast<int>(getSizeInCellsY());

  // Calculate the differences
  int dx = std::abs(x1 - x0);
  int dy = std::abs(y1 - y0);

  // Determine step direction
  int sx = (x0 < x1) ? 1 : -1;
  int sy = (y0 < y1) ? 1 : -1;

  // Initialize error term
  int err = dx - dy;

  // Current position
  int x = x0;
  int y = y0;

  while (true) {
    // Set the cell to lethal obstacle if within bounds
    if (x >= 0 && x < size_x && y >= 0 && y < size_y) {
      setCost(static_cast<unsigned int>(x), static_cast<unsigned int>(y),
        nav2_costmap_2d::LETHAL_OBSTACLE);
    }

    // Check if we've reached the end
    if (x == x1 && y == y1) {
      break;
    }

    // Calculate error for next step
    int e2 = 2 * err;

    // Step in x direction
    if (e2 > -dy) {
      err -= dy;
      x += sx;
    }

    // Step in y direction
    if (e2 < dx) {
      err += dx;
      y += sy;
    }
  }
}

geometry_msgs::msg::Point VirtualWallLayer::transformPoint(
  const geometry_msgs::msg::Point & point,
  const std::string & /*target_frame*/)
{
  // Currently returns the point unchanged
  // TF transformation support is prepared but commented out for simplicity

  /*
  // Uncomment this block to enable frame transformation
  try {
    geometry_msgs::msg::PointStamped input_point;
    input_point.header.frame_id = "map";  // Source frame
    input_point.point = point;

    geometry_msgs::msg::PointStamped output_point;
    tf_buffer_->transform(input_point, output_point, target_frame);

    return output_point.point;
  } catch (const tf2::TransformException & ex) {
    RCLCPP_WARN(logger_, "Transform failed: %s", ex.what());
    return point;
  }
  */

  return point;
}

void VirtualWallLayer::reset()
{
  RCLCPP_INFO(logger_, "Resetting VirtualWallLayer");

  // Reset the costmap to unknown/free space
  resetMaps();

  // Reset bounds
  last_min_x_ = std::numeric_limits<double>::max();
  last_min_y_ = std::numeric_limits<double>::max();
  last_max_x_ = std::numeric_limits<double>::lowest();
  last_max_y_ = std::numeric_limits<double>::lowest();

  // Mark walls for redraw
  walls_updated_ = true;
}

void VirtualWallLayer::onFootprintChanged()
{
  // Virtual walls are independent of the robot's footprint
  // No action needed
  RCLCPP_DEBUG(logger_, "Footprint changed - no action needed for virtual walls");
}

void VirtualWallLayer::activate()
{
  RCLCPP_INFO(logger_, "Activating VirtualWallLayer");
  active_ = true;
}

void VirtualWallLayer::deactivate()
{
  RCLCPP_INFO(logger_, "Deactivating VirtualWallLayer");
  active_ = false;
}

}  // namespace virtual_wall_layer
