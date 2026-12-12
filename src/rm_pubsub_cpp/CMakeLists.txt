cmake_minimum_required(VERSION 3.8)
project(rm_pubsub_cpp CXX)

if(NOT CMAKE_CXX_STANDARD)
  set(CMAKE_CXX_STANDARD 17)
  set(CMAKE_CXX_STANDARD_REQUIRED ON)
endif()

if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

find_package(ament_cmake REQUIRED)
find_package(rclcpp REQUIRED)
find_package(std_msgs REQUIRED)

# 5 种 10 Hz publisher 实现
add_executable(pub_node src/pub_node.cpp)
ament_target_dependencies(pub_node rclcpp std_msgs)

add_executable(pub_ros_timer src/pub_ros_timer.cpp)
ament_target_dependencies(pub_ros_timer rclcpp std_msgs)

add_executable(pub_wall_rate src/pub_wall_rate.cpp)
ament_target_dependencies(pub_wall_rate rclcpp std_msgs)

add_executable(pub_sleep_until src/pub_sleep_until.cpp)
ament_target_dependencies(pub_sleep_until rclcpp std_msgs)

add_executable(pub_nanosleep src/pub_nanosleep.cpp)
ament_target_dependencies(pub_nanosleep rclcpp std_msgs)

# 订阅节点（统计消息间隔 dt）
add_executable(sub_node src/sub_node.cpp)
ament_target_dependencies(sub_node rclcpp std_msgs)

install(TARGETS
  pub_node
  pub_ros_timer
  pub_wall_rate
  pub_sleep_until
  pub_nanosleep
  sub_node
  DESTINATION lib/${PROJECT_NAME}
)

ament_package()
