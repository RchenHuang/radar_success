import os
import sys
from ament_index_python.packages import get_package_share_directory
from launch import LaunchDescription
from launch.actions import IncludeLaunchDescription, DeclareLaunchArgument
from launch.conditions import IfCondition
from launch.launch_description_sources import PythonLaunchDescriptionSource
from launch.substitutions import LaunchConfiguration
from launch_ros.actions import ComposableNodeContainer, Node
from launch_ros.descriptions import ComposableNode
from launch.actions import Shutdown

# 添加 tdt_vision 的引用路径
sys.path.append(os.path.join(get_package_share_directory("tdt_vision"), "launch"))

def generate_launch_description():
    
    # ========================================================================
    # 0. 参数配置
    # ========================================================================
    # 【修改点】默认改为 True，因为你需要驱动来加载外参矩阵
    driver_arg = DeclareLaunchArgument(
        'launch_driver', 
        default_value='True',
        description='是否启动 Livox 硬件驱动 (用于加载外参矩阵)'
    )
    should_launch_driver = LaunchConfiguration('launch_driver')

    # ========================================================================
    # 1. 硬件驱动部分 (负责加载矩阵变换)
    # ========================================================================
    # 获取 livox_ros2_driver 的 share 目录，确保能找到配置文件
    livox_pkg_dir = get_package_share_directory('livox_ros2_driver')
    
    # 自动定位 config 文件路径 (比相对路径更安全)
    # 假设你的 config 文件在 install/livox_ros2_driver/share/livox_ros2_driver/config 下
    # 如果你的 config 在源码目录，请手动修改下面的 user_config_path
    user_config_path = os.path.join(livox_pkg_dir, 'config', 'livox_lidar_config.json')
    
    livox_ros2_params = [
        {"xfer_format": 0},
        {"multi_topic": 0},
        {"data_src": 0},
        {"publish_freq": 10.0},
        {"output_data_type": 0},
        {"frame_id": 'livox_frame'},
        {"lvx_file_path": '/home/livox/livox_test.lvx'},
        {"user_config_path": user_config_path},  # 这里加载包含矩阵的配置文件
        {"cmdline_input_bd_code": 'livox0000000001'}
    ]

    livox_driver_node = Node(
        package='livox_ros2_driver',
        executable='livox_ros2_driver_node',
        name='livox_lidar_publisher',
        output='screen',
        parameters=livox_ros2_params,
        condition=IfCondition(should_launch_driver) # 只要 launch_driver 为 True 就会启动
    )

    # ========================================================================
    # 2. 视觉与回放部分
    # ========================================================================
    def get_rosbag_player_node(package, plugin):
        return ComposableNode(
            package=package,
            plugin=plugin,
            name="rosbag_player_node",
            parameters=[
                {
                    # ⚠️ 请确认你的 Rosbag 路径是否正确
                    "rosbag_file":"/home/sgant/Documents/T-DT_Radar-main/rosbag/rosbag.db3"
                }
            ],
            extra_arguments=[{"use_intra_process_comms": True}],
        )

    def get_foxglove_node(package, plugin):
        return ComposableNode(
            package=package,
            plugin=plugin,
            name="foxglove_bridge_node",
            parameters=[{"send_buffer_limit": 1000000000}],
            extra_arguments=[
                {"use_intra_process_comms": True},
                {"use_multi_threaded_executor": True},
            ],
        )

    def get_radar_detect_node(package, plugin):
        return ComposableNode(
            package=package,
            plugin=plugin,
            name="radar_detect_node",
            extra_arguments=[{"use_intra_process_comms": True}],
        )

    def get_radar_resolve_node(package, plugin):
        return ComposableNode(
            package=package,
            plugin=plugin,
            name="radar_resolve_node",
            extra_arguments=[{"use_intra_process_comms": True}],
        )

    radar_detect_node = get_radar_detect_node("tdt_vision", "tdt_radar::Detect")
    radar_resolve_node = get_radar_resolve_node("tdt_vision", "tdt_radar::Resolve")
    foxglove_node = get_foxglove_node("foxglove_bridge", "foxglove_bridge::FoxgloveBridge")
    ros_bag_player_node = get_rosbag_player_node('rosbag_player', 'RosbagPlayer')

    # 视觉容器
    vision_container = ComposableNodeContainer(
        name="camera_detector_container",
        namespace="",
        package="rclcpp_components",
        executable="component_container",
        composable_node_descriptions=[
            radar_detect_node,
            radar_resolve_node,
            foxglove_node,
            ros_bag_player_node,
        ],
        output="both",
        emulate_tty=True,
        on_exit=Shutdown(),
    )

    # 地图服务
    plugin_map_launch_cmd = IncludeLaunchDescription(
        PythonLaunchDescriptionSource(
            [
                os.path.join(
                    get_package_share_directory("tdt_vision"),
                    "launch",
                    "map_server_launch.py",
                )
            ]
        ),
    )

    # ========================================================================
    # 3. 雷达算法部分 (动态滤波、聚类等)
    # ========================================================================
    def get_localization_node(package, plugin):
        return ComposableNode(
            package=package,
            plugin=plugin,
            name='localization_node',
            extra_arguments=[{'use_intra_process_comms': True},
                             {'use_multi_threaded_executor': True}],
        )
        
    def get_dynamic_cloud_node(package, plugin):
        return ComposableNode(
            package=package,
            plugin=plugin,
            name='dynamic_cloud_node',
            extra_arguments=[{'use_intra_process_comms': True}]
        )
        
    def get_cluster_node(package, plugin):
        return ComposableNode(
            package=package,
            plugin=plugin,
            name='cluster_node',
            extra_arguments=[{'use_intra_process_comms': True}]
        )
        
    def get_kalman_filter_node(package, plugin):
        return ComposableNode(
            package=package,
            plugin=plugin,
            name='kalman_filter_node',
            extra_arguments=[{'use_intra_process_comms': True}]
        )

    localization_node = get_localization_node('localization', 'tdt_radar::Localization')
    dynamic_cloud_node = get_dynamic_cloud_node('dynamic_cloud', 'tdt_radar::DynamicCloud')
    cluster_node = get_cluster_node('cluster', 'tdt_radar::Cluster')
    kalman_filter_node = get_kalman_filter_node('kalman_filter', 'tdt_radar::KalmanFilter')

    # 雷达算法容器
    lidar_algo_container = ComposableNodeContainer(
        name='lidar_container',
        namespace='',
        package='rclcpp_components',
        executable='component_container',
        composable_node_descriptions=[
            localization_node,
            dynamic_cloud_node,
            cluster_node,
            kalman_filter_node
        ],
        output='both',
        emulate_tty=True
    )

    # ========================================================================
    # 4. 启动列表
    # ========================================================================
    return LaunchDescription([
        driver_arg,            # 1. 开关
        livox_driver_node,     # 2. 驱动 (包含矩阵)
        vision_container,      # 3. 视觉/Rosbag
        plugin_map_launch_cmd, # 4. 地图
        lidar_algo_container   # 5. 雷达算法
    ])