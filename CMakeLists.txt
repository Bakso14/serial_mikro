cmake_minimum_required(VERSION 3.8)
project(serial_mikro)

if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

# find dependencies
find_package(ament_cmake REQUIRED)
find_package(rclcpp REQUIRED)
find_package(std_msgs REQUIRED)
find_package(geometry_msgs REQUIRED)

include_directories(
  include
)

add_executable(test_motors src/test_motors.cpp)
ament_target_dependencies(test_motors rclcpp std_msgs geometry_msgs)

install(TARGETS 
  test_motors
  DESTINATION lib/${PROJECT_NAME}/
)

ament_package()
