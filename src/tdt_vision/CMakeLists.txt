cmake_minimum_required(VERSION 3.8)
project(tdt_vision)

set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_STANDARD 20)
<<<<<<< HEAD
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

# 1. 显式查找基础依赖（包含之前提到的 Eigen3 修复）
find_package(Eigen3 REQUIRED)
find_package(PCL REQUIRED)
find_package(OpenCV REQUIRED)
find_package(ament_cmake_auto REQUIRED)
find_package(cv_bridge REQUIRED)
find_package(sensor_msgs REQUIRED)

# 2. 修复 CUDA 查找逻辑
# 修复 find_program 的参数错误
find_program(NVCC_PATH nvcc PATHS /usr/local/cuda/bin)
if(NVCC_PATH)
    set(CMAKE_CUDA_COMPILER ${NVCC_PATH})
endif()

# 设置 CUDA 算力
if(NOT DEFINED CMAKE_CUDA_ARCHITECTURES)
    set(CMAKE_CUDA_ARCHITECTURES 75) # T1000 用 75，如果是 30 系列显卡改 86
endif()

enable_language(CUDA)

# 3. 查找依赖并引入
=======

set(CMAKE_POSITION_INDEPENDENT_CODE ON)

>>>>>>> bea2704674dfcea26e035419f87a866e126f9052
include_directories(  
  "detect/include"
  "resolve/include"
  "calibrate/include"
  "camera/include"
<<<<<<< HEAD
  ${CUDA_INCLUDE_DIRS}
)

link_directories(/opt/MVS/lib/64)
link_directories(/usr/lib/x86_64-linux-gnu)

ament_auto_find_build_dependencies()

# 4. 子目录与 TensorRT
add_subdirectory(utils)
include_directories(${PROJECT_SOURCE_DIR}/utils/include)

# 引入 TensorRT 配置 (保持你原有的逻辑，但确保路径正确)
include(${PROJECT_SOURCE_DIR}/cmake/modules/libnvinferConfig.cmake)
message("Using Cuda Version: ${CUDA_VERSION} and TensorRT Version: ${nvinfer_VERSION}")
add_definitions(-D use_tensorrt)
include_directories(${nvinfer_INCLUDE_DIRS})

add_subdirectory(infer)
include_directories(${PROJECT_SOURCE_DIR}/infer/include)

# 5. 目标构建：Radar Detect
=======
)
link_directories(/opt/MVS/lib/64)
find_package(ament_cmake_auto REQUIRED)
find_package(cv_bridge REQUIRED)
find_package(sensor_msgs REQUIRED)
ament_auto_find_build_dependencies()


option(CUDA_USE_STATIC_CUDA_RUNTIME OFF)
set(CMAKE_BUILD_TYPE Debug)
set(CMAKE_CUDA_COMPILER /usr/local/cuda/bin/nvcc)
include_directories(/usr/local/cuda/include)
link_directories(/usr/local/cuda/lib64)

find_package(ament_cmake_auto REQUIRED)
ament_auto_find_build_dependencies()

add_subdirectory(utils)
include_directories(${PROJECT_SOURCE_DIR}/utils/include)

>>>>>>> bea2704674dfcea26e035419f87a866e126f9052
set(RADAR_DETECT "radar_detect")
file(GLOB_RECURSE RADAR_DETECT_SRCS "detect/src/*.cpp")
ament_auto_add_library(${RADAR_DETECT} SHARED
    ${RADAR_DETECT_SRCS}
)
<<<<<<< HEAD
=======
find_package(CUDA)
include(${PROJECT_SOURCE_DIR}/cmake/modules/libnvinferConfig.cmake)
message("Using Cuda Version: ${CUDA_VERSION} and TensorRT Version: ${nvinfer_VERSION}")
add_definitions(-D use_tensorrt)

if(NOT CMAKE_CUDA_ARCHITECTURES)
  set(CMAKE_CUDA_ARCHITECTURES 86)
endif()

enable_language(CUDA)
include_directories(${CUDA_INCLUDE_DIRS})
include_directories(${nvinfer_INCLUDE_DIRS})

add_subdirectory(infer)
include_directories(${PROJECT_SOURCE_DIR}/infer/include)
>>>>>>> bea2704674dfcea26e035419f87a866e126f9052

target_link_libraries(${RADAR_DETECT}
    pluginlib::pluginlib   
    utils
    infer 
    ${nvinfer_LIBRARY} 
    cudart 
    nvonnxparser 
    fmt 
    ${PCL_LIBRARIES}
<<<<<<< HEAD
    Eigen3::Eigen
)

=======
    )
>>>>>>> bea2704674dfcea26e035419f87a866e126f9052
rclcpp_components_register_node(${RADAR_DETECT}
    PLUGIN "tdt_radar::Detect"
    EXECUTABLE ${RADAR_DETECT}_node
)

<<<<<<< HEAD
# 6. 其他模块 (Resolve, Calibrate, Camera)
set(RADAR_RESOLVE "radar_resolve")
file(GLOB_RECURSE RADAR_RESOLVE_SRCS "resolve/src/*.cpp")
ament_auto_add_library(${RADAR_RESOLVE} SHARED ${RADAR_RESOLVE_SRCS})
rclcpp_components_register_node(${RADAR_RESOLVE} PLUGIN "tdt_radar::Resolve" EXECUTABLE ${RADAR_RESOLVE}_node)

set(RADAR_CALIBRATE "radar_calibrate")
file(GLOB_RECURSE RADAR_CALIBRATE_SRCS "calibrate/src/*.cpp")
ament_auto_add_library(${RADAR_CALIBRATE} SHARED ${RADAR_CALIBRATE_SRCS})
rclcpp_components_register_node(${RADAR_CALIBRATE} PLUGIN "tdt_radar::Calibrate" EXECUTABLE ${RADAR_CALIBRATE}_node)

set(RADAR_CAMERA "radar_camera")
ament_auto_add_library(${RADAR_CAMERA} SHARED camera/src/camera.cpp)
target_link_libraries(${RADAR_CAMERA}
    MvCameraControl
    ${OpenCV_LIBRARIES}
=======
set(RADAR_RESOLVE "radar_resolve")
file(GLOB_RECURSE RADAR_RESOLVE_SRCS "resolve/src/*.cpp")

ament_auto_add_library(${RADAR_RESOLVE} SHARED
    ${RADAR_RESOLVE_SRCS}
)
rclcpp_components_register_node(${RADAR_RESOLVE}
    PLUGIN "tdt_radar::Resolve"
    EXECUTABLE ${RADAR_RESOLVE}_node
)

set(RADAR_CALIBRATE "radar_calibrate")
file(GLOB_RECURSE RADAR_CALIBRATE_SRCS "calibrate/src/*.cpp")
ament_auto_add_library(${RADAR_CALIBRATE} SHARED
    ${RADAR_CALIBRATE_SRCS}
)
rclcpp_components_register_node(${RADAR_CALIBRATE}
    PLUGIN "tdt_radar::Calibrate"
    EXECUTABLE ${RADAR_CALIBRATE}_node
)


set(RADAR_CAMERA "radar_camera")
ament_auto_add_library(${RADAR_CAMERA} SHARED
    camera/src/camera.cpp
)
target_link_libraries(${RADAR_CAMERA}
    MvCameraControl
    ${OpenCV_LIBS}
>>>>>>> bea2704674dfcea26e035419f87a866e126f9052
)
ament_target_dependencies(${RADAR_CAMERA}
    rclcpp
    rclcpp_components
    sensor_msgs
    cv_bridge
)
<<<<<<< HEAD
rclcpp_components_register_node(${RADAR_CAMERA} PLUGIN "tdt_vision::NodeCamera" EXECUTABLE ${RADAR_CAMERA}_node)

# 7. 安装与导出
pluginlib_export_plugin_description_file(tdt_vision tdt_vision_plugin.xml)
install(FILES tdt_vision_plugin.xml DESTINATION share/${PROJECT_NAME})
ament_auto_package(INSTALL_TO_SHARE launch)
=======
rclcpp_components_register_node(${RADAR_CAMERA}
    PLUGIN "tdt_vision::NodeCamera"
    EXECUTABLE ${RADAR_CAMERA}_node
)
pluginlib_export_plugin_description_file(tdt_vision tdt_vision_plugin.xml)
install(FILES tdt_vision_plugin.xml DESTINATION share/${PROJECT_NAME})
ament_auto_package(
    INSTALL_TO_SHARE
    launch
)
>>>>>>> bea2704674dfcea26e035419f87a866e126f9052
