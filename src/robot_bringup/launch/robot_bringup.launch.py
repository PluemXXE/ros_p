import os
from ament_index_python.packages import get_package_share_directory
from launch import LaunchDescription
from launch.actions import DeclareLaunchArgument
from launch.substitutions import LaunchConfiguration
from launch_ros.actions import Node
import xacro
import launch # <--- อย่าลืม import launch

def generate_launch_description():

    use_rviz = LaunchConfiguration('use_rviz')
    declared_arguments = [DeclareLaunchArgument('use_rviz',default_value='true',description='Whether to start RVIZ')]

    pkg_robot_description = get_package_share_directory('robot_description')
    pkg_robot_bringup = get_package_share_directory('robot_bringup')

    urdf_file = os.path.join(pkg_robot_description, 'urdf', 'robot_core.urdf.xacro')
    controllers_file = os.path.join(pkg_robot_bringup, 'config', 'controllers.yaml')
    rviz_config_file = os.path.join(pkg_robot_description, 'rviz', 'robot_view.rviz') #<-- ผมย้าย rviz config ไปที่ description ตามโครงสร้างที่ดี
    

    robot_description_config = xacro.process_file(urdf_file)
    robot_description = {'robot_description': robot_description_config.toxml()}

    # --- 4. Nodes to Launch ---

    # (สำคัญ) ros2_control Node
    control_node = Node(
        package='controller_manager',
        executable='ros2_control_node',
        parameters=[robot_description, controllers_file], #<-- โหลดทั้ง URDF และ Controller YAML.
        remappings=[
            ('/robot_controller/odom', '/odom'),  # ← Remap odom topic
        ],
        output='screen'
    )
    
    # Robot State Publisher Node
    robot_state_publisher_node = Node(
        package='robot_state_publisher',
        executable='robot_state_publisher',
        output='both',
        parameters=[robot_description]
    )

    # RVIZ Node
    rviz_node = Node(
        package='rviz2',
        executable='rviz2',
        name='rviz2',
        output='log',
        arguments=['-d', rviz_config_file],
        condition=launch.conditions.IfCondition(use_rviz)
    )

    # Spawner for Joint State Broadcaster
    joint_state_broadcaster_spawner = Node(
        package='controller_manager',
        executable='spawner',
        arguments=['joint_state_broadcaster', '--controller-manager', '/controller_manager'],
    )
    
    # Spawner for Diff Drive Controller
    robot_controller_spawner = Node(
        package='controller_manager',
        executable='spawner',
        arguments=['robot_controller', '--controller-manager', '/controller_manager'],
    )
    # Lidar = Node(
    #         package='rplidar_ros',
    #         executable='rplidar_node',
    #         name='rplidar_node',
    #         output='screen',
    #         parameters=[{
    #             'serial_port': '/dev/ttyUSB0',  # ตรวจสอบ port ให้ตรงกับของจริง
    #             'serial_baudrate': 115200,
    #             'frame_id': 'Lidar',  # ต้องตรงกับใน URDF ของคุณ
    #             'inverted': False,
    #             'angle_compensate': True,
    #             'scan_mode': 'Standard'
    #         }]
    # )


    return LaunchDescription(declared_arguments + [
        control_node,
        robot_state_publisher_node,
        joint_state_broadcaster_spawner,
        robot_controller_spawner,
        rviz_node,
        # Lidar

    ])