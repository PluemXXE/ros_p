import os
from ament_index_python.packages import get_package_share_directory
from launch import LaunchDescription
from launch.actions import IncludeLaunchDescription,RegisterEventHandler
from launch.event_handlers import OnProcessExit
from launch.launch_description_sources import PythonLaunchDescriptionSource
from launch.substitutions import Command
from launch_ros.parameter_descriptions import ParameterValue
from launch_ros.actions import Node
import xacro

def generate_launch_description():
    pkg_robot_sim = get_package_share_directory("robot_sim")

    # Process the URDF file
    xacro_file = os.path.join(pkg_robot_sim, "urdf", "RobotSim.urdf.xacro")
    
    # robot_description_config = xacro.process_file(xacro_file)
    robot_description = ParameterValue(
    Command(['xacro ', xacro_file]),
    value_type=str
    )
    rviz2_config = os.path.join(get_package_share_directory('robot_description'),'rviz','view_rviz2.rviz')

    # Gazebo
    gazebo = IncludeLaunchDescription(
        PythonLaunchDescriptionSource([os.path.join(
            get_package_share_directory('gazebo_ros'), 'launch'), '/gazebo.launch.py']),
        )

    # Robot State Publisher
    robot_state_publisher_node = Node(
        package="robot_state_publisher",
        executable="robot_state_publisher",
        output="screen",
        parameters=[{
            "robot_description": robot_description,
            "use_sim_time": True
        }],
    )


    joint_state_publisher_node = Node(
        package='joint_state_publisher',
        executable='joint_state_publisher',
        output='screen',
    )

    spawn_entity_node = Node(
        package='gazebo_ros',
        executable='spawn_entity.py',
        arguments=['-topic', 'robot_description', '-entity', 'my_robot'],
        output='screen'
                        )
    
    rviz2_node = Node(
        package='rviz2',
        executable='rviz2',
        arguments=['d', rviz2_config],
    )

    joint_state_broad = Node(
        package='controller_manager',
        executable='spawner',
        arguments=['joint_state_broadcaster'],
    )
    diff_drive_controler = Node(
        package='controller_manager',
        executable='spawner',
        arguments=['robot_controller'],
    )
    
    on_spawn_exit_handler = RegisterEventHandler(
        OnProcessExit(target_action=spawn_entity_node, on_exit=[joint_state_broad])
    )
    on_joint_state_handler= RegisterEventHandler(
        OnProcessExit(target_action=joint_state_broad,on_exit=[diff_drive_controler])
    )
    # on_diff_controller = RegisterEventHandler(
    #     OnProcessExit(target_action=diff_drive_controler,on_exit=[])
    # )


    return LaunchDescription([
        gazebo,
        robot_state_publisher_node,
        joint_state_publisher_node,
        rviz2_node,
        spawn_entity_node,##
        on_spawn_exit_handler,
        on_joint_state_handler,
    ])