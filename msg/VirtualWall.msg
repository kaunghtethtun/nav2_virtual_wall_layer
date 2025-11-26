# Represents a single virtual wall as a line segment
# The wall is drawn between the start and end points
# with the specified thickness

geometry_msgs/Point start    # Start point of the wall line segment
geometry_msgs/Point end      # End point of the wall line segment
float32 thickness            # Wall thickness in meters (default: 0.1 if 0 or unset)
