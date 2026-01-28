cmake_minimum_required(VERSION 3.8)
project(dynamic_cloud)
<<<<<<< HEAD

set(CMAKE_BUILD_TYPE "RELEASE")

# 1. 显式查找 Eigen3 和 PCL (解决依赖断链问题)
find_package(Eigen3 REQUIRED)
find_package(PCL REQUIRED)
find_package(ament_cmake_auto REQUIRED)

# 2. 自动查找 package.xml 中的依赖 (包括 tf2_sensor_msgs)
ament_auto_find_build_dependencies()
=======
set(CMAKE_BUILD_TYPE "RELEASE")
find_package (ament_cmake_auto REQUIRED) 
ament_auto_find_build_dependencies ()
>>>>>>> bea2704674dfcea26e035419f87a866e126f9052

include_directories(include)

set(DYNAMIC_CLOUD "dynamic_cloud")
file(GLOB_RECURSE DYNAMIC_CLOUD_SRCS "src/*.cpp")

<<<<<<< HEAD
# 3. 添加库并链接依赖
=======
>>>>>>> bea2704674dfcea26e035419f87a866e126f9052
ament_auto_add_library(${DYNAMIC_CLOUD} SHARED
    ${DYNAMIC_CLOUD_SRCS}
)

<<<<<<< HEAD
# 显式链接 Eigen 和 PCL
target_link_libraries(${DYNAMIC_CLOUD} 
    Eigen3::Eigen 
    ${PCL_LIBRARIES}
)

# 4. 注册组件
=======
target_link_libraries(${DYNAMIC_CLOUD} ${PCL_LIBRARIES})

>>>>>>> bea2704674dfcea26e035419f87a866e126f9052
rclcpp_components_register_node(${DYNAMIC_CLOUD}
    PLUGIN "tdt_radar::DynamicCloud"
    EXECUTABLE ${DYNAMIC_CLOUD}_node
)

<<<<<<< HEAD
# 5. 确保节点可执行文件也链接了必要的库
target_link_libraries(dynamic_cloud_node 
    Eigen3::Eigen
    ${PCL_LIBRARIES}
)

=======
target_link_libraries(dynamic_cloud_node ${PCL_LIBRARIES})
>>>>>>> bea2704674dfcea26e035419f87a866e126f9052
install(DIRECTORY
  launch
  DESTINATION share/${PROJECT_NAME}/
)
<<<<<<< HEAD

ament_auto_package()
=======
ament_auto_package ()
>>>>>>> bea2704674dfcea26e035419f87a866e126f9052
