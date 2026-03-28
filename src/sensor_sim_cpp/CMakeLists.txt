cmake_minimum_required(VERSION 3.8)
project(sensor_sim_cpp)

if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  add_compile_options(-Wall -Wextra -Wpedantic -O2)
endif()

find_package(ament_cmake REQUIRED)
find_package(rclcpp REQUIRED)
find_package(sensor_msgs REQUIRED)
find_package(shm_msgs REQUIRED)

add_executable(simulate_sensors src/simulate_sensors.cpp)
target_include_directories(simulate_sensors PUBLIC
  "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>"
  "$<INSTALL_INTERFACE:include>")
ament_target_dependencies(simulate_sensors rclcpp sensor_msgs)

add_executable(subscribers src/subscribers.cpp)
target_include_directories(subscribers PUBLIC
  "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>"
  "$<INSTALL_INTERFACE:include>")
ament_target_dependencies(subscribers rclcpp sensor_msgs)

add_executable(simulate_sensors_shm src/simulate_sensors_shm.cpp)
target_include_directories(simulate_sensors_shm PUBLIC
  "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>"
  "$<INSTALL_INTERFACE:include>")
ament_target_dependencies(simulate_sensors_shm rclcpp)
target_link_libraries(simulate_sensors_shm shm_msgs::shm_msgs__rosidl_typesupport_cpp)

add_executable(subscribers_shm src/subscribers_shm.cpp)
target_include_directories(subscribers_shm PUBLIC
  "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>"
  "$<INSTALL_INTERFACE:include>")
ament_target_dependencies(subscribers_shm rclcpp)
target_link_libraries(subscribers_shm shm_msgs::shm_msgs__rosidl_typesupport_cpp)

install(TARGETS
  simulate_sensors
  subscribers
  simulate_sensors_shm
  subscribers_shm
  DESTINATION lib/${PROJECT_NAME})

install(DIRECTORY include/
  DESTINATION include)

ament_package()
