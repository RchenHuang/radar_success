cmake_minimum_required(VERSION 3.8)
project(debug_map)

find_package (ament_cmake_auto REQUIRED) 
<<<<<<< HEAD
=======
find_package(OpenCV REQUIRED)
>>>>>>> bea2704674dfcea26e035419f87a866e126f9052
ament_auto_find_build_dependencies ()

ament_auto_add_executable(debug_map debug_map.cpp)

ament_auto_add_executable(display_node display.cpp)

ament_target_dependencies(display_node
  rclcpp
  cv_bridge
  vision_interface
  sensor_msgs
<<<<<<< HEAD
  # opencv4
)

target_link_libraries(display_node ${OpenCV_LIBRARIES})
target_include_directories(display_node PUBLIC ${OpenCV_INCLUDE_DIRS})

=======
)

target_link_libraries(display_node ${OpenCV_LIBRARIES})
>>>>>>> bea2704674dfcea26e035419f87a866e126f9052
install(TARGETS 
  debug_map
  display_node 
  DESTINATION lib/${PROJECT_NAME}
)

ament_auto_package ()
