cmake_minimum_required(VERSION 3.8)
project(virtual_wall_layer)

# Default to C++17
if(NOT CMAKE_CXX_STANDARD)
  set(CMAKE_CXX_STANDARD 17)
endif()

# Compile with warnings
if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

# Find dependencies
find_package(ament_cmake REQUIRED)
find_package(rclcpp REQUIRED)
find_package(nav2_costmap_2d REQUIRED)
find_package(pluginlib REQUIRED)
find_package(geometry_msgs REQUIRED)
find_package(std_msgs REQUIRED)
find_package(tf2_ros REQUIRED)
find_package(tf2_geometry_msgs REQUIRED)
find_package(rosidl_default_generators REQUIRED)

# Generate messages
rosidl_generate_interfaces(${PROJECT_NAME}
  "msg/VirtualWall.msg"
  "msg/VirtualWallArray.msg"
  DEPENDENCIES geometry_msgs std_msgs
)

# Build the virtual wall layer plugin as a shared library
add_library(${PROJECT_NAME} SHARED
  src/virtual_wall_layer.cpp
)

target_include_directories(${PROJECT_NAME} PUBLIC
  $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
  $<INSTALL_INTERFACE:include>
)

ament_target_dependencies(${PROJECT_NAME}
  rclcpp
  nav2_costmap_2d
  pluginlib
  geometry_msgs
  std_msgs
  tf2_ros
  tf2_geometry_msgs
)

# Link the generated message library to the plugin
rosidl_get_typesupport_target(cpp_typesupport_target ${PROJECT_NAME} rosidl_typesupport_cpp)
target_link_libraries(${PROJECT_NAME} ${cpp_typesupport_target})

# Build the C++ example executable
add_executable(publish_walls_example
  examples/publish_walls_example.cpp
)

ament_target_dependencies(publish_walls_example
  rclcpp
  geometry_msgs
  std_msgs
)

target_link_libraries(publish_walls_example ${cpp_typesupport_target})

# Export the plugin using pluginlib
pluginlib_export_plugin_description_file(nav2_costmap_2d plugins.xml)

# Install the shared library
install(TARGETS ${PROJECT_NAME}
  ARCHIVE DESTINATION lib
  LIBRARY DESTINATION lib
  RUNTIME DESTINATION bin
)

# Install the executable
install(TARGETS publish_walls_example
  DESTINATION lib/${PROJECT_NAME}
)

# Install header files
install(DIRECTORY include/
  DESTINATION include
)

# Install config files
install(DIRECTORY config/
  DESTINATION share/${PROJECT_NAME}/config
)

# Install launch files
install(DIRECTORY launch/
  DESTINATION share/${PROJECT_NAME}/launch
)

# Install Python examples
install(PROGRAMS
  examples/publish_walls_example.py
  DESTINATION lib/${PROJECT_NAME}
)

# Install plugin description file
install(FILES plugins.xml
  DESTINATION share/${PROJECT_NAME}
)

# Testing
if(BUILD_TESTING)
  find_package(ament_lint_auto REQUIRED)
  ament_lint_auto_find_test_dependencies()
endif()

ament_export_include_directories(include)
ament_export_libraries(${PROJECT_NAME})
ament_export_dependencies(
  rclcpp
  nav2_costmap_2d
  pluginlib
  geometry_msgs
  std_msgs
  tf2_ros
  tf2_geometry_msgs
)

ament_package()
