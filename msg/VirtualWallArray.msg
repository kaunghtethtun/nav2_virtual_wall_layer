# Array of virtual walls
# Publish to update the virtual walls in the costmap layer
# Publishing an empty array will clear all virtual walls

std_msgs/Header header       # Standard ROS2 header with timestamp and frame_id
VirtualWall[] walls          # Array of virtual wall definitions
