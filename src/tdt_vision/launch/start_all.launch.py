import os
from ament_index_python.packages import get_package_share_directory

from launch_ros.descriptions import ComposableNode
from launch_ros.actions import ComposableNodeContainer, Node
from launch.actions import Shutdown
from launch import LaunchDescription
from launch.actions import IncludeLaunchDescription
from launch.launch_description_sources import PythonLaunchDescriptionSource

def generate_launch_description():

    # 1. 定义视觉算法插件 (全部放入容器，利用进程内通信加速)
    
    # 海康相机驱动插件
    camera_node = ComposableNode(
        package="tdt_vision",
        plugin="tdt_vision::NodeCamera",
        name="vision_camera_node",
        # 这里的参数可以根据实际光照调整
        parameters=[{"exposure_time": 8000.0, "gain": 18.0}],
        extra_arguments=[{"use_intra_process_comms": True}],
    )

    # YOLO 检测插件
    radar_detect_node = ComposableNode(
        package="tdt_vision",
        plugin="tdt_radar::Detect",
        name="radar_detect_node",
        extra_arguments=[{"use_intra_process_comms": True}],
    )

    # 坐标解析/解算插件 (之前漏掉的)
    radar_resolve_node = ComposableNode(
        package="tdt_vision",
        plugin="tdt_radar::Resolve",
        name="radar_resolve_node",
        extra_arguments=[{"use_intra_process_comms": True}],
    )

    # Foxglove 桥接插件
    foxglove_node = ComposableNode(
        package="foxglove_bridge",
        plugin="foxglove_bridge::FoxgloveBridge",
        name="foxglove_bridge_node",
        parameters=[{"send_buffer_limit": 1000000000}],
        extra_arguments=[{"use_intra_process_comms": True}],
    )

    # 2. 创建视觉系统主容器 (对应 rosbag 的 camera_detector_container)
    vision_container = ComposableNodeContainer(
        name="vision_system_container",
        namespace="",
        package="rclcpp_components",
        executable="component_container",
        composable_node_descriptions=[
            camera_node,
            radar_detect_node,
            radar_resolve_node,
            foxglove_node,
        ],
        output="both",
        emulate_tty=True,
        on_exit=Shutdown(),
    )

    # 3. 补全缺失的外部服务节点

    # 地图服务器 (Map Server) - 从 tdt_vision 包加载
    map_server_launch = IncludeLaunchDescription(
        PythonLaunchDescriptionSource([
            os.path.join(get_package_share_directory("tdt_vision"), "launch", "map_server_launch.py")
        ]),
    )

    # 雷达驱动和算法 (Livox & Dynamic Cloud) - 实际比赛需要
    livox_driver = IncludeLaunchDescription(
        PythonLaunchDescriptionSource([
            os.path.join(get_package_share_directory("livox_ros2_driver"), "launch", "livox_lidar_launch.py")
        ]),
    )

    # 可选：如果你需要调试地图显示的独立节点
    debug_map_node = Node(
        package='debug_map',
        executable='debug_map',
        name='debug_map_node',
        output='screen'
    )

    # 4. 汇总启动
    return LaunchDescription([
        vision_container,
        map_server_launch,
        livox_driver,
        debug_map_node
    ])