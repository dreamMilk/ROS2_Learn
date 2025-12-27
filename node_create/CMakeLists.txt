cmake_minimum_required(VERSION 3.28)
project(ros2)
add_executable(ros2_node ros2_node.cpp)

find_package(rclcpp REQUIRED)
target_include_directories(ros2_node PUBLIC ${rclcpp_INCLUDE_DIRS})
target_link_libraries(ros2_node ${rclcpp_LIBRARIES})