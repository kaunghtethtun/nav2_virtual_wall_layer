# 🤖 Virtual Wall Layer - ROS2 Nav2 Costmap Plugin

[![ROS2 Humble](https://img.shields.io/badge/ROS2-Humble-blue.svg)](https://docs.ros.org/en/humble/)
[![License](https://img.shields.io/badge/License-Apache%202.0-green.svg)](LICENSE)

A production-ready ROS2 Nav2 costmap layer plugin that implements software-defined virtual walls. These virtual walls act as obstacles in the costmap without requiring physical barriers, enabling dynamic restriction of robot movement areas.

## ✨ Features

- 🔒 **Thread-safe operation** - Safe concurrent access with mutex protection
- 📏 **Configurable thickness** - Set wall thickness per-wall or use defaults
- 🗺️ **Works with global and local costmaps** - Full Nav2 integration
- 🔌 **Easy integration** - Just add to your Nav2 configuration
- ⚡ **Real-time updates** - Walls can be added/removed dynamically
- 🚫 **No physical sensors needed** - Pure software-defined obstacles
- 🎯 **Efficient algorithms** - Bresenham's line rasterization
- 📡 **QoS reliability** - Transient local durability for late-joining subscribers

---

## 📑 Table of Contents

- [Features](#-features)
- [Demo](#-demo)
- [Requirements](#-requirements)
- [Installation](#-installation)
- [Configuration](#-configuration)
- [Usage](#-usage)
- [Integration with Your Robot System](#-integration-with-your-robot-system)
- [Examples](#-examples)
- [Troubleshooting](#-troubleshooting)
- [Architecture](#-architecture)
- [API Reference](#-api-reference)
- [Advanced Usage](#-advanced-usage)
- [Contributing](#-contributing)
- [License](#-license)
- [Resources](#-resources)
- [FAQ](#-faq)
- [Acknowledgments](#-acknowledgments)
- [Contact & Support](#-contact--support)

---

## 🎬 Demo

When the virtual wall layer is active, you'll see in RViz:

```
┌────────────────────────────────────────┐
│            Costmap in RViz             │
│                                        │
│    ████████████████████████            │
│    █                      █            │
│    █    Robot can move    █            │
│    █    freely in here    █            │
│    █         ↗            █            │
│    █       /              █            │
│    █     /  Virtual       █            │
│    █   /    Wall          █            │
│    █ /                    █            │
│    ████████████████████████            │
│                                        │
│    █ = Lethal obstacle (wall)          │
└────────────────────────────────────────┘
```

*Add screenshots/GIFs of your robot respecting virtual walls here!*

---

## 📋 Requirements

- **ROS2 Humble** (tested and supported)
- **Nav2 Navigation Stack** (nav2_costmap_2d)
- **C++17** compatible compiler
- **Python 3.8+** (for Python examples)

---

## 📦 Installation

Follow these steps to install the virtual wall layer package:

### Step 1: Create/Navigate to Workspace

```bash
# Create a new workspace (or use existing)
mkdir -p ~/ros2_ws/src
cd ~/ros2_ws/src
```

✅ **What you should see:** New directories created, or you're in your existing workspace.

### Step 2: Clone Repository

```bash
# Clone the virtual wall layer repository
git clone https://github.com/kaunghtethtun/nav2_virtual_wall_layer.git
```

✅ **What you should see:**
```
Cloning into 'nav2_virtual_wall_layer'...
remote: Enumerating objects: ...
```

💡 **Pro tip:** If you have SSH set up, use:
```bash
git clone git@github.com:kaunghtethtun/nav2_virtual_wall_layer.git
```

### Step 3: Navigate to Workspace Root

```bash
cd ~/ros2_ws
```

✅ **What you should see:** You're now in the workspace root directory.

### Step 4: Install Dependencies

```bash
# Install dependencies using rosdep
rosdep update
rosdep install --from-paths src --ignore-src -r -y
```

✅ **What you should see:**
```
#All required rosdeps installed successfully
```

💡 **Pro tip:** If rosdep is not installed:
```bash
sudo apt install python3-rosdep
sudo rosdep init  # Only needed once
```

### Step 5: Build the Package

```bash
# Build with colcon
colcon build --packages-select virtual_wall_layer
```

✅ **What you should see:**
```
Starting >>> virtual_wall_layer
Finished <<< virtual_wall_layer [X.XXs]

Summary: 1 package finished [X.XXs]
```

⚠️ **If you see warnings:** Some deprecation warnings from dependencies are normal. As long as the build succeeds, you're good!

### Step 6: Source the Workspace

```bash
# Source the setup file
source ~/ros2_ws/install/setup.bash
```

✅ **What you should see:** No output (silence is success).

💡 **Pro tip:** Add to your `.bashrc` for automatic sourcing:
```bash
echo "source ~/ros2_ws/install/setup.bash" >> ~/.bashrc
```

### Step 7: Verify Installation

```bash
# Check that the plugin is registered
ros2 pkg list | grep virtual_wall_layer
```

✅ **What you should see:**
```
virtual_wall_layer
```

```bash
# Verify the plugin can be loaded
ros2 pkg prefix virtual_wall_layer
```

✅ **What you should see:** Path to your installed package.

---

## ⚙️ Configuration

Configure Nav2 to use the virtual wall layer:

### Step 1: Locate Your Nav2 Parameter File

Find your robot's Nav2 parameter file. Common locations:
- `~/robot_ws/src/your_robot_pkg/config/nav2_params.yaml`
- `/opt/ros/humble/share/nav2_bringup/params/nav2_params.yaml` (default)

### Step 2: Open the Parameter File

```bash
# Open with your preferred editor
nano ~/your_ws/src/your_robot/config/nav2_params.yaml
```

### Step 3: Find the Costmap Plugin Configuration

Look for sections like:
```yaml
global_costmap:
  global_costmap:
    ros__parameters:
      plugins: ["static_layer", "obstacle_layer", "inflation_layer"]
```

### Step 4: Add virtual_wall_layer to the Plugins List

**Before:**
```yaml
plugins: ["static_layer", "obstacle_layer", "inflation_layer"]
```

**After:**
```yaml
plugins: ["static_layer", "virtual_wall_layer", "obstacle_layer", "inflation_layer"]
```

⚠️ **IMPORTANT:** Place `virtual_wall_layer` BEFORE `inflation_layer` so inflation is applied to virtual walls!

### Step 5: Add the Plugin Configuration

Add this section under the costmap's `ros__parameters`:

```yaml
      virtual_wall_layer:
        plugin: "virtual_wall_layer::VirtualWallLayer"
        enabled: true
        wall_topic: "/virtual_walls"
        default_thickness: 0.1
```

### Step 6: Repeat for Local Costmap

Add the same configuration to `local_costmap` if you want walls in local planning too.

### Step 7: Save and Close

Save the file (Ctrl+O in nano, then Ctrl+X to exit).

### Step 8: Verify Configuration

```bash
# Check for YAML syntax errors (optional but recommended)
python3 -c "import yaml; yaml.safe_load(open('path/to/nav2_params.yaml'))"
```

✅ **What you should see:** No output means valid YAML.

### Complete Configuration Example

Here's a full example showing both global and local costmaps:

```yaml
global_costmap:
  global_costmap:
    ros__parameters:
      update_frequency: 1.0
      publish_frequency: 1.0
      global_frame: map
      robot_base_frame: base_link
      use_sim_time: true
      robot_radius: 0.22
      resolution: 0.05
      track_unknown_space: true
      
      # Plugin list - virtual_wall_layer BEFORE inflation_layer
      plugins: ["static_layer", "virtual_wall_layer", "obstacle_layer", "inflation_layer"]
      
      static_layer:
        plugin: "nav2_costmap_2d::StaticLayer"
        map_subscribe_transient_local: true
      
      virtual_wall_layer:
        plugin: "virtual_wall_layer::VirtualWallLayer"
        enabled: true
        wall_topic: "/virtual_walls"
        default_thickness: 0.1
      
      obstacle_layer:
        plugin: "nav2_costmap_2d::ObstacleLayer"
        enabled: true
        observation_sources: scan
        scan:
          topic: /scan
          max_obstacle_height: 2.0
          clearing: true
          marking: true
          data_type: "LaserScan"
      
      inflation_layer:
        plugin: "nav2_costmap_2d::InflationLayer"
        cost_scaling_factor: 3.0
        inflation_radius: 0.55

local_costmap:
  local_costmap:
    ros__parameters:
      update_frequency: 5.0
      publish_frequency: 2.0
      global_frame: odom
      robot_base_frame: base_link
      use_sim_time: true
      rolling_window: true
      width: 3
      height: 3
      resolution: 0.05
      robot_radius: 0.22
      
      plugins: ["voxel_layer", "virtual_wall_layer", "inflation_layer"]
      
      voxel_layer:
        plugin: "nav2_costmap_2d::VoxelLayer"
        enabled: true
        observation_sources: scan
        scan:
          topic: /scan
          max_obstacle_height: 2.0
          clearing: true
          marking: true
          data_type: "LaserScan"
      
      virtual_wall_layer:
        plugin: "virtual_wall_layer::VirtualWallLayer"
        enabled: true
        wall_topic: "/virtual_walls"
        default_thickness: 0.1
      
      inflation_layer:
        plugin: "nav2_costmap_2d::InflationLayer"
        cost_scaling_factor: 3.0
        inflation_radius: 0.55
```

### Parameter Reference

| Parameter | Type | Default | Description |
|-----------|------|---------|-------------|
| `enabled` | bool | `true` | Enable/disable the layer |
| `wall_topic` | string | `"/virtual_walls"` | Topic for receiving wall definitions |
| `default_thickness` | double | `0.1` | Default wall thickness in meters |

---

## 🚀 Usage

### Quick Test

Test the virtual wall layer with these three terminals:

**Terminal 1 - Start Nav2 (or your robot's navigation stack):**
```bash
# If using Nav2 bringup (adjust for your setup)
ros2 launch nav2_bringup bringup_launch.py use_sim_time:=true
```

**Terminal 2 - Start the wall publisher:**
```bash
# C++ version
ros2 run virtual_wall_layer publish_walls_example

# OR Python version
ros2 run virtual_wall_layer publish_walls_example.py
```

**Terminal 3 - Visualize in RViz:**
```bash
ros2 run rviz2 rviz2
```

In RViz, add displays:
1. Click "Add" → "By topic" → `/global_costmap/costmap` → "Map"
2. Set the "Color Scheme" to "costmap" for better visualization
3. You should see the virtual walls appear as obstacles!

✅ **Expected output from wall publisher:**
```
[INFO] [wall_publisher]: Starting Virtual Wall Publisher Example
[INFO] [wall_publisher]: Publisher created on topic: /virtual_walls
[INFO] [wall_publisher]: Published 5 virtual walls
```

### Publishing from Your Software

#### C++ Example

```cpp
#include "rclcpp/rclcpp.hpp"
#include "virtual_wall_layer/msg/virtual_wall.hpp"
#include "virtual_wall_layer/msg/virtual_wall_array.hpp"

class MyRobotController : public rclcpp::Node
{
public:
  MyRobotController() : Node("my_robot_controller")
  {
    // Set up QoS with transient_local durability
    rclcpp::QoS qos(10);
    qos.transient_local();
    qos.reliable();
    
    wall_publisher_ = this->create_publisher<virtual_wall_layer::msg::VirtualWallArray>(
      "/virtual_walls", qos);
  }
  
  void publish_walls()
  {
    auto msg = virtual_wall_layer::msg::VirtualWallArray();
    msg.header.stamp = this->now();
    msg.header.frame_id = "map";
    
    // Create a wall
    virtual_wall_layer::msg::VirtualWall wall;
    wall.start.x = 0.0;
    wall.start.y = 0.0;
    wall.end.x = 2.0;
    wall.end.y = 0.0;
    wall.thickness = 0.1;
    msg.walls.push_back(wall);
    
    wall_publisher_->publish(msg);
  }
  
private:
  rclcpp::Publisher<virtual_wall_layer::msg::VirtualWallArray>::SharedPtr wall_publisher_;
};
```

#### Python Example

```python
import rclpy
from rclpy.node import Node
from rclpy.qos import QoSProfile, QoSDurabilityPolicy, QoSReliabilityPolicy
from virtual_wall_layer.msg import VirtualWall, VirtualWallArray

class MyRobotController(Node):
    def __init__(self):
        super().__init__('my_robot_controller')
        
        # Set up QoS with transient_local durability
        qos = QoSProfile(
            depth=10,
            durability=QoSDurabilityPolicy.TRANSIENT_LOCAL,
            reliability=QoSReliabilityPolicy.RELIABLE
        )
        
        self.wall_publisher = self.create_publisher(
            VirtualWallArray, '/virtual_walls', qos)
    
    def publish_walls(self):
        msg = VirtualWallArray()
        msg.header.stamp = self.get_clock().now().to_msg()
        msg.header.frame_id = 'map'
        
        # Create a wall
        wall = VirtualWall()
        wall.start.x = 0.0
        wall.start.y = 0.0
        wall.end.x = 2.0
        wall.end.y = 0.0
        wall.thickness = 0.1
        msg.walls.append(wall)
        
        self.wall_publisher.publish(msg)

def main():
    rclpy.init()
    node = MyRobotController()
    node.publish_walls()
    rclpy.spin(node)
    rclpy.shutdown()

if __name__ == '__main__':
    main()
```

### Dynamic Wall Updates

#### Adding Walls
Publish a new `VirtualWallArray` message with all walls you want active. Each message replaces the previous set.

#### Removing All Walls
Publish an empty `VirtualWallArray`:

```python
# Python
msg = VirtualWallArray()
msg.header.stamp = self.get_clock().now().to_msg()
msg.header.frame_id = 'map'
msg.walls = []  # Empty array clears all walls
self.wall_publisher.publish(msg)
```

```cpp
// C++
auto msg = virtual_wall_layer::msg::VirtualWallArray();
msg.header.stamp = this->now();
msg.header.frame_id = "map";
msg.walls.clear();  // Empty clears all walls
wall_publisher_->publish(msg);
```

#### Update Frequency Best Practices
- **Static walls:** Publish once with transient_local QoS
- **Dynamic walls:** Update at 1-10 Hz depending on needs
- **Performance:** Avoid updates faster than costmap update rate

---

## 🔧 Integration with Your Robot System

### Where to Add the Publisher

```
┌─────────────────────────────────────────────────┐
│               Your Robot System                  │
│                                                  │
│  ┌──────────────┐    ┌──────────────────────┐   │
│  │  Task        │    │  Virtual Wall        │   │
│  │  Manager     │───>│  Publisher           │   │
│  │              │    │  (Your code)         │   │
│  └──────────────┘    └──────────┬───────────┘   │
│                                 │               │
│                    /virtual_walls               │
│                                 │               │
│                                 v               │
│  ┌──────────────────────────────────────────┐   │
│  │              Nav2 Costmap                 │   │
│  │  ┌────────────────────────────────────┐   │   │
│  │  │  virtual_wall_layer (this plugin)  │   │   │
│  │  └────────────────────────────────────┘   │   │
│  └──────────────────────────────────────────┘   │
└─────────────────────────────────────────────────┘
```

### Coordinate System Considerations

- Walls are defined in the frame specified by `header.frame_id`
- Use `"map"` for global/fixed walls
- Use `"odom"` for walls relative to odometry
- Use `"base_link"` for walls relative to the robot

### Frame Selection Guidance

| Use Case | Frame | Example |
|----------|-------|---------|
| Permanent restricted areas | `map` | No-go zones in a warehouse |
| Dynamic obstacles relative to world | `map` | Temporary construction area |
| Robot-relative boundaries | `base_link` | Keep-out zone around robot |

### Performance Tips

**DO:**
- ✅ Use transient_local QoS for reliability
- ✅ Batch multiple walls in one message
- ✅ Update only when walls change
- ✅ Use appropriate thickness (0.05-0.2m typical)

**DON'T:**
- ❌ Update faster than costmap update frequency
- ❌ Create walls with zero thickness (use default instead)
- ❌ Publish walls every control loop iteration
- ❌ Create thousands of tiny wall segments

### Message Format

```yaml
# VirtualWallArray message example
header:
  stamp:
    sec: 1234567890
    nanosec: 123456789
  frame_id: "map"
walls:
  - start:
      x: 0.0
      y: 0.0
      z: 0.0
    end:
      x: 2.0
      y: 0.0
      z: 0.0
    thickness: 0.1
  - start:
      x: 2.0
      y: 0.0
      z: 0.0
    end:
      x: 2.0
      y: 2.0
      z: 0.0
    thickness: 0.15
```

---

## 📝 Examples

### Example 1: Rectangular Boundary

Create a rectangular no-go zone:

```python
def create_rectangular_boundary(self, x, y, width, height, thickness=0.1):
    """Create a rectangular boundary at position (x,y) with given dimensions."""
    msg = VirtualWallArray()
    msg.header.stamp = self.get_clock().now().to_msg()
    msg.header.frame_id = 'map'
    
    # Bottom
    msg.walls.append(self.make_wall(x, y, x + width, y, thickness))
    # Right
    msg.walls.append(self.make_wall(x + width, y, x + width, y + height, thickness))
    # Top
    msg.walls.append(self.make_wall(x + width, y + height, x, y + height, thickness))
    # Left
    msg.walls.append(self.make_wall(x, y + height, x, y, thickness))
    
    return msg
```

```
Visualization:
    (x, y+h) ████████████ (x+w, y+h)
             █          █
             █  NO GO   █
             █   ZONE   █
             █          █
       (x,y) ████████████ (x+w, y)
```

**Expected behavior:** Robot will plan paths around the rectangle, never entering it.

### Example 2: Doorway Blocker

Block a doorway dynamically:

```python
class DoorwayBlocker(Node):
    def __init__(self):
        super().__init__('doorway_blocker')
        qos = QoSProfile(depth=10, durability=QoSDurabilityPolicy.TRANSIENT_LOCAL)
        self.publisher = self.create_publisher(VirtualWallArray, '/virtual_walls', qos)
        
        # Doorway position
        self.doorway_x = 5.0
        self.doorway_y_start = 2.0
        self.doorway_y_end = 3.0
    
    def block_doorway(self):
        """Block the doorway with a virtual wall."""
        msg = VirtualWallArray()
        msg.header.stamp = self.get_clock().now().to_msg()
        msg.header.frame_id = 'map'
        
        wall = VirtualWall()
        wall.start.x = self.doorway_x
        wall.start.y = self.doorway_y_start
        wall.end.x = self.doorway_x
        wall.end.y = self.doorway_y_end
        wall.thickness = 0.2
        msg.walls.append(wall)
        
        self.publisher.publish(msg)
        self.get_logger().info('Doorway BLOCKED')
    
    def unblock_doorway(self):
        """Remove the doorway wall."""
        msg = VirtualWallArray()
        msg.header.stamp = self.get_clock().now().to_msg()
        msg.header.frame_id = 'map'
        msg.walls = []  # Empty array clears all walls
        
        self.publisher.publish(msg)
        self.get_logger().info('Doorway OPEN')
```

**Use cases:**
- Block doorways during certain hours
- Prevent robot from entering rooms under maintenance
- Dynamic traffic control

### Example 3: L-Shaped Restricted Area

Create an L-shaped no-go zone:

```python
def create_l_shaped_zone(self):
    """Create an L-shaped restricted area."""
    msg = VirtualWallArray()
    msg.header.stamp = self.get_clock().now().to_msg()
    msg.header.frame_id = 'map'
    
    # Outer boundary of L-shape
    #     ████
    #     █  █
    #     █  ████████
    #     █         █
    #     ███████████
    
    walls_coords = [
        (0, 0, 3, 0),      # Bottom
        (3, 0, 3, 1),      # Right lower
        (3, 1, 1, 1),      # Inner horizontal
        (1, 1, 1, 2),      # Inner vertical
        (1, 2, 0, 2),      # Top
        (0, 2, 0, 0),      # Left
    ]
    
    for x1, y1, x2, y2 in walls_coords:
        wall = VirtualWall()
        wall.start.x = float(x1)
        wall.start.y = float(y1)
        wall.end.x = float(x2)
        wall.end.y = float(y2)
        wall.thickness = 0.1
        msg.walls.append(wall)
    
    return msg
```

```
Visualization:
    (0,2) ████ (1,2)
          █  █
          █  ████████████ (3,1)
          █              █
    (0,0) ████████████████ (3,0)
```

---

## 🔍 Troubleshooting

### Problem 1: Plugin Not Loading

**Symptoms:**
- Nav2 fails to start
- Error: "Could not find class..."
- Costmap doesn't include virtual walls

**Solutions:**

1. Verify the plugin is installed:
```bash
ros2 pkg list | grep virtual_wall_layer
# Should output: virtual_wall_layer
```

2. Check the plugin registration:
```bash
ros2 pkg prefix virtual_wall_layer
cat $(ros2 pkg prefix virtual_wall_layer)/share/virtual_wall_layer/plugins.xml
```

3. Verify the library exists:
```bash
ls -la $(ros2 pkg prefix virtual_wall_layer)/lib/libvirtual_wall_layer.so
```

4. Rebuild and re-source:
```bash
cd ~/ros2_ws
colcon build --packages-select virtual_wall_layer
source install/setup.bash
```

**Common causes:**
- Workspace not sourced
- Build errors during compilation
- Wrong plugin class name in config

### Problem 2: Walls Not Appearing

**Symptoms:**
- Plugin loads but no walls visible
- Costmap shows no changes
- Wall publisher is running

**Solutions:**

1. Check topic connection:
```bash
ros2 topic list | grep virtual_walls
ros2 topic echo /virtual_walls
```

2. Verify QoS compatibility:
```bash
ros2 topic info /virtual_walls --verbose
```

3. Check the wall coordinates are within costmap bounds:
```bash
ros2 param get /global_costmap/global_costmap width
ros2 param get /global_costmap/global_costmap height
ros2 param get /global_costmap/global_costmap origin_x
ros2 param get /global_costmap/global_costmap origin_y
```

4. Enable debug logging:
```bash
ros2 run <your_node> --ros-args --log-level debug
```

**Common causes:**
- QoS mismatch between publisher and subscriber
- Walls outside costmap bounds
- Wrong frame_id in wall message

### Problem 3: Robot Ignores Walls

**Symptoms:**
- Walls appear in costmap
- Robot still plans through them
- Inflation not applied

**Solutions:**

1. Check plugin order in config:
```yaml
# CORRECT - inflation_layer AFTER virtual_wall_layer
plugins: ["static_layer", "virtual_wall_layer", "inflation_layer"]

# WRONG - inflation_layer BEFORE
plugins: ["static_layer", "inflation_layer", "virtual_wall_layer"]
```

2. Verify the layer is enabled:
```bash
ros2 param get /global_costmap/global_costmap virtual_wall_layer.enabled
```

3. Check if walls are marked as LETHAL_OBSTACLE in costmap visualization

**Common causes:**
- Plugin order incorrect (inflation before walls)
- Layer disabled
- Planner using different costmap

### Problem 4: Build Errors

**Symptoms:**
- Compilation fails
- Missing dependencies
- Message generation errors

**Solutions:**

1. Update rosdep and install dependencies:
```bash
rosdep update
rosdep install --from-paths src --ignore-src -r -y
```

2. Clean and rebuild:
```bash
cd ~/ros2_ws
rm -rf build install log
colcon build --packages-select virtual_wall_layer
```

3. Check ROS2 environment:
```bash
echo $ROS_DISTRO  # Should be "humble"
printenv | grep ROS
```

**Common causes:**
- Missing dependencies
- Stale build artifacts
- Wrong ROS2 distribution

### Problem 5: Performance Issues

**Symptoms:**
- Navigation is slow
- High CPU usage
- Costmap updates lag

**Solutions:**

1. Reduce wall update frequency
2. Minimize number of walls
3. Increase wall thickness (fewer cells to compute)
4. Check costmap update rate matches needs

```yaml
global_costmap:
  global_costmap:
    ros__parameters:
      update_frequency: 1.0  # Reduce if needed
```

**Common causes:**
- Updating walls too frequently
- Too many wall segments
- Costmap update rate too high

### Problem 6: Walls Disappear After Restart

**Symptoms:**
- Walls work initially
- After Nav2 restart, walls are gone
- Need to republish walls

**Solutions:**

This is expected behavior! The plugin subscribes with transient_local QoS, but:

1. Ensure your publisher uses transient_local QoS:
```python
qos = QoSProfile(
    depth=10,
    durability=QoSDurabilityPolicy.TRANSIENT_LOCAL,
    reliability=QoSReliabilityPolicy.RELIABLE
)
```

2. Keep your wall publisher node running
3. Or republish walls when Nav2 starts

**For persistent walls:** Create a launch file that starts the wall publisher before Nav2.

---

## 🏗️ Architecture

### Nav2 Layered Costmap System

```
┌─────────────────────────────────────────────────────────┐
│                   Master Costmap                         │
│  (Combined result of all layers)                         │
├─────────────────────────────────────────────────────────┤
│                                                          │
│   ┌─────────────┐  ┌─────────────┐  ┌─────────────┐    │
│   │   Static    │  │   Virtual   │  │  Obstacle   │    │
│   │   Layer     │  │   Wall      │  │   Layer     │    │
│   │             │  │   Layer     │  │             │    │
│   └─────────────┘  └─────────────┘  └─────────────┘    │
│          │                │                │            │
│          v                v                v            │
│   ┌─────────────────────────────────────────────────┐  │
│   │              Inflation Layer                     │  │
│   │   (Expands obstacles for safe navigation)        │  │
│   └─────────────────────────────────────────────────┘  │
│                                                          │
└─────────────────────────────────────────────────────────┘
                           │
                           v
                    Path Planner
```

### Plugin Lifecycle

```
1. onInitialize()
   │
   ├─> Declare parameters
   ├─> Get parameter values
   ├─> Set up TF buffer
   └─> Create subscription to /virtual_walls
   
2. wallsCallback() [When walls received]
   │
   ├─> Lock mutex
   ├─> Store walls
   └─> Mark for update
   
3. updateBounds() [Each costmap cycle]
   │
   ├─> Lock mutex
   ├─> Calculate affected area
   └─> Update bounds
   
4. updateCosts() [Each costmap cycle]
   │
   ├─> Lock mutex
   ├─> For each wall:
   │   ├─> Transform coordinates (if needed)
   │   └─> Draw thick line
   └─> Merge with master costmap
   
5. reset() [On costmap reset]
   │
   └─> Clear local costmap data
```

### Thread Safety

The plugin uses a `std::mutex` to protect the virtual walls vector:

- **Why needed:** The callback runs in a different thread than updateBounds/updateCosts
- **Where used:** All accesses to `virtual_walls_` vector
- **How:** `std::lock_guard<std::mutex>` for automatic unlock

### Cost Values

| Cost | Value | Meaning |
|------|-------|---------|
| `FREE_SPACE` | 0 | Robot can move freely |
| `INSCRIBED_INFLATED_OBSTACLE` | 253 | Robot center would hit obstacle |
| `LETHAL_OBSTACLE` | 254 | Definite collision |
| `NO_INFORMATION` | 255 | Unknown |

Virtual walls use `LETHAL_OBSTACLE` (254).

### Bresenham's Algorithm

The plugin uses Bresenham's line algorithm for efficient line rasterization:

```
Goal: Draw line from (0,0) to (6,4)

    4 │        ■ ■ ■
    3 │      ■ ■
    2 │    ■ ■
    1 │  ■ ■
    0 │■ ■
      └─────────────
        0 1 2 3 4 5 6

Algorithm:
- Uses integer math only (fast)
- Determines which cells line passes through
- Works for any slope
```

---

## 📚 API Reference

### VirtualWall Message

| Field | Type | Description |
|-------|------|-------------|
| `start` | `geometry_msgs/Point` | Start point of wall line segment |
| `end` | `geometry_msgs/Point` | End point of wall line segment |
| `thickness` | `float32` | Wall thickness in meters (0 = use default) |

### VirtualWallArray Message

| Field | Type | Description |
|-------|------|-------------|
| `header` | `std_msgs/Header` | Standard header with timestamp and frame_id |
| `walls` | `VirtualWall[]` | Array of virtual wall definitions |

### Parameters

| Parameter | Type | Default | Description |
|-----------|------|---------|-------------|
| `enabled` | bool | `true` | Enable/disable the layer |
| `wall_topic` | string | `"/virtual_walls"` | Topic name for wall subscription |
| `default_thickness` | double | `0.1` | Default thickness in meters |

### Subscribed Topics

| Topic | Type | Description |
|-------|------|-------------|
| `/virtual_walls` | `VirtualWallArray` | Virtual wall definitions |

### Plugin Class

**virtual_wall_layer::VirtualWallLayer**

Inherits from: `nav2_costmap_2d::CostmapLayer`

**Public Methods:**
- `onInitialize()` - Initialize the layer
- `updateBounds()` - Calculate affected costmap region
- `updateCosts()` - Draw walls on costmap
- `reset()` - Reset the layer
- `activate()` / `deactivate()` - Lifecycle management

---

## 🔬 Advanced Usage

### Custom Wall Thickness Per Wall

Each wall can have its own thickness:

```python
# Thin wall
wall1 = VirtualWall()
wall1.thickness = 0.05  # 5cm

# Thick wall
wall2 = VirtualWall()
wall2.thickness = 0.3   # 30cm

# Use default thickness
wall3 = VirtualWall()
wall3.thickness = 0.0   # Uses default_thickness parameter
```

### Multi-Robot Systems

**Approach 1: Shared walls (same topic)**
```yaml
# All robots subscribe to the same topic
wall_topic: "/virtual_walls"
```

**Approach 2: Per-robot walls (namespaced)**
```yaml
# Robot 1
wall_topic: "/robot1/virtual_walls"

# Robot 2
wall_topic: "/robot2/virtual_walls"
```

### Integration with SLAM

Virtual walls work alongside SLAM-generated maps:

1. SLAM provides the static map through `static_layer`
2. Virtual walls add dynamic restrictions through `virtual_wall_layer`
3. Both are combined in the master costmap

### Gazebo Simulation

Virtual walls work identically in simulation:

1. Configure Nav2 as normal with virtual_wall_layer
2. Run your wall publisher
3. Walls appear in the costmap
4. Robot avoids them during navigation

Note: Virtual walls are NOT physical - the simulated robot can physically pass through them. They only affect planning.

### Saving/Loading Wall Configurations

```python
import yaml
from virtual_wall_layer.msg import VirtualWall, VirtualWallArray

def save_walls_to_file(walls_msg, filename):
    """Save walls to YAML file."""
    data = {
        'frame_id': walls_msg.header.frame_id,
        'walls': []
    }
    for wall in walls_msg.walls:
        data['walls'].append({
            'start': [wall.start.x, wall.start.y],
            'end': [wall.end.x, wall.end.y],
            'thickness': wall.thickness
        })
    
    with open(filename, 'w') as f:
        yaml.dump(data, f)

def load_walls_from_file(filename, node):
    """Load walls from YAML file."""
    with open(filename, 'r') as f:
        data = yaml.safe_load(f)
    
    msg = VirtualWallArray()
    msg.header.stamp = node.get_clock().now().to_msg()
    msg.header.frame_id = data['frame_id']
    
    for wall_data in data['walls']:
        wall = VirtualWall()
        wall.start.x = wall_data['start'][0]
        wall.start.y = wall_data['start'][1]
        wall.end.x = wall_data['end'][0]
        wall.end.y = wall_data['end'][1]
        wall.thickness = wall_data['thickness']
        msg.walls.append(wall)
    
    return msg
```

### Curved Walls (Approximation)

Virtual walls are line segments, but curves can be approximated:

```python
import math

def create_arc_wall(center_x, center_y, radius, start_angle, end_angle, num_segments=10):
    """Create an arc using multiple line segments."""
    walls = []
    angle_step = (end_angle - start_angle) / num_segments
    
    for i in range(num_segments):
        angle1 = start_angle + i * angle_step
        angle2 = start_angle + (i + 1) * angle_step
        
        x1 = center_x + radius * math.cos(angle1)
        y1 = center_y + radius * math.sin(angle1)
        x2 = center_x + radius * math.cos(angle2)
        y2 = center_y + radius * math.sin(angle2)
        
        wall = VirtualWall()
        wall.start.x = x1
        wall.start.y = y1
        wall.end.x = x2
        wall.end.y = y2
        wall.thickness = 0.1
        walls.append(wall)
    
    return walls
```

---

## 🤝 Contributing

We welcome contributions! Here's how to get involved:

### Reporting Issues

Please include:
- ROS2 distribution and version
- Steps to reproduce
- Expected vs actual behavior
- Error messages and logs
- Configuration files (sanitized)

### Submitting Pull Requests

1. Fork the repository
2. Create a feature branch: `git checkout -b feature/my-feature`
3. Make your changes
4. Test thoroughly
5. Commit with clear messages
6. Push to your fork
7. Open a Pull Request

### Code Style Guidelines

- Follow [ROS2 C++ Style Guide](https://docs.ros.org/en/humble/The-ROS2-Project/Contributing/Code-Style-Language-Versions.html)
- Use meaningful variable names
- Add comments for complex logic
- Include Doxygen documentation for public APIs

### Testing Checklist

Before submitting:
- [ ] Code compiles without warnings
- [ ] Plugin loads successfully
- [ ] Walls appear in costmap
- [ ] Robot respects walls during navigation
- [ ] No memory leaks
- [ ] Thread safety verified

---

## 📄 License

Copyright 2024 Virtual Wall Layer Developers

Licensed under the Apache License, Version 2.0 (the "License");
you may not use this file except in compliance with the License.
You may obtain a copy of the License at

    http://www.apache.org/licenses/LICENSE-2.0

Unless required by applicable law or agreed to in writing, software
distributed under the License is distributed on an "AS IS" BASIS,
WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
See the License for the specific language governing permissions and
limitations under the License.

---

## 🔗 Resources

- [Nav2 Documentation](https://navigation.ros.org/)
- [Costmap 2D Design](https://navigation.ros.org/configuration/packages/costmap-plugins/costmap_2d.html)
- [ROS2 Humble Documentation](https://docs.ros.org/en/humble/)
- [Writing a Costmap Plugin Tutorial](https://navigation.ros.org/plugin_tutorials/docs/writing_new_costmap2d_plugin.html)
- [Nav2 GitHub Repository](https://github.com/ros-planning/navigation2)

---

## ❓ FAQ

### Q: Does this work with ROS2 Galactic/Iron/Rolling?

**A:** This package is developed and tested on ROS2 Humble. It may work on other distributions with minor modifications, but Humble is the officially supported version.

### Q: How do I visualize walls in RViz?

**A:** Add a Map display subscribed to `/global_costmap/costmap`. The walls will appear as occupied cells. Use the "costmap" color scheme for better visibility.

### Q: Is there a limit to the number of walls?

**A:** No hard limit, but performance may degrade with thousands of walls. For typical use cases (10-100 walls), performance is excellent.

### Q: Do walls persist after rebooting the robot?

**A:** No, walls exist only in memory. Use the save/load functionality (see Advanced Usage) to persist walls, or keep your wall publisher running.

### Q: Can I create curved walls?

**A:** Virtual walls are line segments. Approximate curves using multiple short segments (see Advanced Usage section for code example).

### Q: Do walls work in Gazebo simulation?

**A:** Yes! Virtual walls affect the costmap, so the simulated robot will avoid them during navigation. Note: The simulated robot can physically pass through virtual walls - they only affect planning.

### Q: How do virtual walls interact with SLAM?

**A:** They're independent. SLAM generates the base map, virtual walls add additional restrictions. Both are combined in the final costmap.

### Q: What happens if a wall is outside the costmap bounds?

**A:** The wall is safely ignored with a debug log message. No crash or error occurs.

### Q: Can different robots have different walls?

**A:** Yes! Use namespaced topics (e.g., `/robot1/virtual_walls`) and configure each robot's `wall_topic` parameter accordingly.

### Q: How do I remove specific walls?

**A:** You can't remove individual walls. Publish a new VirtualWallArray with only the walls you want to keep. To clear all walls, publish an empty array.

### Q: What is QoS and why transient_local?

**A:** QoS (Quality of Service) defines message delivery guarantees. `transient_local` means late-joining subscribers receive the last published message, ensuring the costmap layer gets the walls even if it starts after the publisher.

### Q: Can I change parameters at runtime?

**A:** Currently, parameters are read at initialization. To change parameters, restart Nav2 with new values. Dynamic reconfigure support may be added in future versions.

### Q: Does this work with any planner?

**A:** Yes! Virtual walls are added to the costmap, which all Nav2 planners use. It works with NavFn, Smac, ThetaStar, etc.

### Q: How do I debug if walls aren't working?

**A:** Debugging checklist:
1. Check topic: `ros2 topic echo /virtual_walls`
2. Check plugin loaded: Look for "VirtualWallLayer" in Nav2 logs
3. Check coordinates are within costmap bounds
4. Verify QoS settings match
5. Enable debug logging

### Q: What's the performance impact?

**A:** Minimal. Bresenham's algorithm is O(n) where n is the number of cells in the line. For typical walls and costmap resolutions, update time is < 1ms per wall.

---

## 🙏 Acknowledgments

- **Nav2 Team** - For creating the excellent navigation framework
- **ROS2 Community** - For continuous support and contributions
- **Open Robotics** - For maintaining ROS2

---

## 📧 Contact & Support

- **GitHub Issues:** [Report bugs or request features](https://github.com/kaunghtethtun/nav2_virtual_wall_layer/issues)
- **GitHub Discussions:** [Ask questions and share ideas](https://github.com/kaunghtethtun/nav2_virtual_wall_layer/discussions)
- **Email:** dev@example.com

---

## ⭐ Star Us!

If you find this package useful, please give us a star on GitHub! ⭐

Your support helps us continue improving the virtual wall layer for the robotics community.

---

*Happy navigating! 🤖*
