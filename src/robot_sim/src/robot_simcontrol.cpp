#include "robot_sim/robot_simcontrol.hpp"

#include <string>
#include <vector>

#include "hardware_interface/types/hardware_interface_type_values.hpp"
#include "rclcpp/rclcpp.hpp"
#include "pluginlib/class_list_macros.hpp"


namespace robot_sim
{

RobotSimControl::RobotSimControl()
  : logger_(rclcpp::get_logger("RobotSimControl"))
{
    node_ = std::make_shared<rclcpp::Node>("robot_sim_hardware");

}

hardware_interface::CallbackReturn RobotSimControl::on_init(const hardware_interface::HardwareInfo & info)
{
  if (hardware_interface::SystemInterface::on_init(info) != hardware_interface::CallbackReturn::SUCCESS)
  {
    return hardware_interface::CallbackReturn::ERROR;
  }

  RCLCPP_INFO(logger_, "Configuring...");

  hw_positions_.resize(info_.joints.size(), std::numeric_limits<double>::quiet_NaN());
  hw_velocities_.resize(info_.joints.size(), std::numeric_limits<double>::quiet_NaN());
  hw_commands_.resize(info_.joints.size(), std::numeric_limits<double>::quiet_NaN());

  // เก็บชื่อ joint จากการ config
  joint_names_.clear();
  for (const auto & joint : info_.joints) {
    joint_names_.push_back(joint.name);
    RCLCPP_INFO(logger_, "Found joint: %s", joint.name.c_str());
  }

  // Subscribe to Gazebo joint states
joint_state_sub_ = node_->create_subscription<sensor_msgs::msg::JointState>(
  "/joint_states", 10,
  [this](const sensor_msgs::msg::JointState::SharedPtr msg) {
    RCLCPP_INFO(logger_, "Received joint_states with %zu joints", msg->name.size());
    
    // เก็บค่า joint states จาก Gazebo
    for (size_t i = 0; i < msg->name.size(); i++) {
      RCLCPP_INFO(logger_, "Joint %s: pos=%.3f, vel=%.3f", 
                  msg->name[i].c_str(), msg->position[i], msg->velocity[i]);
      
      // ใช้ชื่อ joint จากการ config
      if (msg->name[i] == joint_names_[0]) {  // Left_Joint
        hw_positions_[0] = msg->position[i];
        hw_velocities_[0] = msg->velocity[i];
        RCLCPP_INFO(logger_, "Updated Left_Joint: pos=%.3f", hw_positions_[0]);
      }
      if (msg->name[i] == joint_names_[1]) {  // Right_Joint
        hw_positions_[1] = msg->position[i];
        hw_velocities_[1] = msg->velocity[i];
        RCLCPP_INFO(logger_, "Updated Right_Joint: pos=%.3f", hw_positions_[1]);
      }
    }
  });
  
  // Publisher สำหรับส่งคำสั่งไป Gazebo
  // ใช้ชื่อ topic ตามที่ Gazebo ใช้จริง
  left_wheel_cmd_pub_ = node_->create_publisher<std_msgs::msg::Float64>(
    "/Left_Joint/cmd_vel", 10);  // ← แก้ชื่อตาม joint name
  right_wheel_cmd_pub_ = node_->create_publisher<std_msgs::msg::Float64>(
    "/Right_Joint/cmd_vel", 10); // ← แก้ชื่อตาม joint name

  RCLCPP_INFO(logger_, "Finished Configuration");
  return hardware_interface::CallbackReturn::SUCCESS;
}

// ฟังก์ชันอื่นๆ เหมือนเดิม...
std::vector<hardware_interface::StateInterface> RobotSimControl::export_state_interfaces()
{
  std::vector<hardware_interface::StateInterface> state_interfaces;
  for (size_t i = 0; i < info_.joints.size(); i++)
  {
    state_interfaces.emplace_back(hardware_interface::StateInterface(
      info_.joints[i].name, hardware_interface::HW_IF_POSITION, &hw_positions_[i]));
    state_interfaces.emplace_back(hardware_interface::StateInterface(
      info_.joints[i].name, hardware_interface::HW_IF_VELOCITY, &hw_velocities_[i]));
  }
  return state_interfaces;
}

std::vector<hardware_interface::CommandInterface> RobotSimControl::export_command_interfaces()
{
  std::vector<hardware_interface::CommandInterface> command_interfaces;
  for (size_t i = 0; i < info_.joints.size(); i++)
  {
    command_interfaces.emplace_back(hardware_interface::CommandInterface(
      info_.joints[i].name, hardware_interface::HW_IF_VELOCITY, &hw_commands_[i]));
  }
  return command_interfaces;
}

hardware_interface::CallbackReturn RobotSimControl::on_activate(const rclcpp_lifecycle::State & /*previous_state*/)
{
  RCLCPP_INFO(logger_, "Activating ...please wait...");

  for (size_t i = 0; i < hw_positions_.size(); i++)
  {
    hw_positions_[i] = 0.0;
    hw_velocities_[i] = 0.0;
    hw_commands_[i] = 0.0;
  }

  RCLCPP_INFO(logger_, "Successfully activated!");
  return hardware_interface::CallbackReturn::SUCCESS;
}

hardware_interface::CallbackReturn RobotSimControl::on_deactivate(const rclcpp_lifecycle::State & /*previous_state*/)
{
  RCLCPP_INFO(logger_, "Deactivating ...please wait...");
  RCLCPP_INFO(logger_, "Successfully deactivated!");
  return hardware_interface::CallbackReturn::SUCCESS;
}

// แก้ไขฟังก์ชัน read: ไม่ต้องคำนวณเอง เพราะรับค่าจาก Gazebo แล้ว
hardware_interface::return_type RobotSimControl::read(const rclcpp::Time & /*time*/, const rclcpp::Duration & /*period*/)
{
  // ไม่ต้องทำอะไรที่นี่ เพราะค่าถูกอัพเดทจาก subscription callback แล้ว
  RCLCPP_INFO(logger_, "Read positions: Left: %.2f, Right: %.2f", hw_positions_[0], hw_positions_[1]);
  return hardware_interface::return_type::OK;
}

// ฟังก์ชัน write เหมือนเดิม
hardware_interface::return_type RobotSimControl::write(const rclcpp::Time & /*time*/, const rclcpp::Duration & /*period*/)
{
  if (std::isnan(hw_commands_[0]) || std::isnan(hw_commands_[1])) {
    return hardware_interface::return_type::OK;
  }
  
  // ส่งคำสั่งล้อซ้าย
  auto left_msg = std_msgs::msg::Float64();
  left_msg.data = hw_commands_[0]*100;
  left_wheel_cmd_pub_->publish(left_msg);
  
  // ส่งคำสั่งล้อขวา  
  auto right_msg = std_msgs::msg::Float64();
  right_msg.data = hw_commands_[1]*100;
  right_wheel_cmd_pub_->publish(right_msg);

  RCLCPP_INFO(logger_, "Writing commands: Left: %.2f, Right: %.2f", hw_commands_[0], hw_commands_[1]);
  return hardware_interface::return_type::OK;
}

}  // namespace robot_sim

PLUGINLIB_EXPORT_CLASS(
  robot_sim::RobotSimControl,
  hardware_interface::SystemInterface
)