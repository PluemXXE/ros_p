import os
from ament_index_python.packages import get_package_share_directory
from launch import LaunchDescription
from launch.actions import DeclareLaunchArgument
from launch.substitutions import LaunchConfiguration
from launch_ros.actions import Node

def generate_launch_description():
    
    # ตรวจสอบ path ให้ถูกต้อง
    pkg_share = get_package_share_directory('robot_bringup')
    config_dir = os.path.join(pkg_share, 'config')
    
    return LaunchDescription([
        # Cartographer Node
        Node(
            package='cartographer_ros',
            executable='cartographer_node',
            name='cartographer_node',
            output='screen',
            parameters=[{'use_sim_time': False}],
            arguments=[
                '-configuration_directory', config_dir,
                '-configuration_basename', 'cartographer_2d.lua'
            ],
            remappings=[
                ('scan', '/scan'),
                ('odom', '/odom'),
            ]
        ),
        
        # Cartographer Occupancy Grid Node - ชื่อ executable ใหม่
        Node(
            package='cartographer_ros',
            executable='cartographer_occupancy_grid_node',  # ← ชื่อที่ถูกต้อง
            name='occupancy_grid_node',
            output='screen',
            parameters=[{'use_sim_time': False}],
            arguments=['-resolution', '0.05', '-publish_period_sec', '1.0']
        ),
    ])