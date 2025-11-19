import os
from launch import LaunchDescription
from launch.actions import DeclareLaunchArgument, IncludeLaunchDescription
from launch.launch_description_sources import PythonLaunchDescriptionSource
from launch.substitutions import LaunchConfiguration, PathJoinSubstitution
from launch_ros.actions import Node
from launch_ros.substitutions import FindPackageShare

def generate_launch_description():
    
    return LaunchDescription([
        # RPLidar A1 Node
        Node(
            package='rplidar_ros',
            executable='rplidar_node',
            name='rplidar_node',
            output='screen',
            parameters=[{
                'serial_port': '/dev/ttyUSB0',  # ตรวจสอบ port ให้ตรงกับของจริง
                'serial_baudrate': 115200,
                'frame_id': 'Lidar',  # ต้องตรงกับใน URDF ของคุณ
                'inverted': False,
                'angle_compensate': True,
                'scan_mode': 'Standard'
            }]
        ),
        
        # SLAM Toolbox Node
        Node(
            package='slam_toolbox',
            executable='async_slam_toolbox_node',
            name='slam_toolbox',
            output='screen',
            parameters=[{
                'params_file': PathJoinSubstitution([
                    FindPackageShare('robot_bringup'),
                    'config',
                    'slam_config.yaml'
                ])
            }]
        ),
        
        # RViz2 (optional)
        # Node(
        #     package='rviz2',
        #     executable='rviz2',
        #     name='rviz2',
        #     arguments=['-d', PathJoinSubstitution([
        #         FindPackageShare('your_package_name'),
        #         'config',
        #         'slam.rviz'
        #     ])]
        # ),
    ])