#ifndef ROBOT_SIM__ROBOT_SIMCONTROL_HPP_
#define ROBOT_SIM__ROBOT_SIMCONTROL_HPP_

#include <vector>
#include <string>
#include <memory>

// แก้ไข #2: เพิ่ม include สำหรับ visibility control
#include "robot_sim/visibility_control.h"

#include "hardware_interface/system_interface.hpp"
#include "hardware_interface/handle.hpp"
#include "hardware_interface/hardware_info.hpp"
#include "hardware_interface/types/hardware_interface_return_values.hpp"
#include "rclcpp/rclcpp.hpp"
#include "rclcpp_lifecycle/state.hpp"
#include "sensor_msgs/msg/joint_state.hpp"
#include "std_msgs/msg/float64.hpp"

// แนะนำ: เปลี่ยน namespace ให้ตรงกับชื่อ package
namespace robot_sim 
{
class RobotSimControl : public hardware_interface::SystemInterface
{
public:
  // ใช้ ROBOT_SIM_PUBLIC ตามที่ visibility_control.h นิยามไว้
  ROBOT_SIM_PUBLIC
  RobotSimControl(); // แก้ไข #1: ชื่อ constructor ต้องตรงกับชื่อ class

  ROBOT_SIM_PUBLIC
  hardware_interface::CallbackReturn on_init(const hardware_interface::HardwareInfo & info) override;

  ROBOT_SIM_PUBLIC
  std::vector<hardware_interface::StateInterface> export_state_interfaces() override;

  ROBOT_SIM_PUBLIC
  std::vector<hardware_interface::CommandInterface> export_command_interfaces() override;

  ROBOT_SIM_PUBLIC
  hardware_interface::CallbackReturn on_activate(const rclcpp_lifecycle::State & previous_state) override;

  ROBOT_SIM_PUBLIC
  hardware_interface::CallbackReturn on_deactivate(const rclcpp_lifecycle::State & previous_state) override;

  ROBOT_SIM_PUBLIC
  hardware_interface::return_type read(const rclcpp::Time & time, const rclcpp::Duration & period) override;

  ROBOT_SIM_PUBLIC
  hardware_interface::return_type write(const rclcpp::Time & time, const rclcpp::Duration & period) override;

private:
  // ตัวแปรสำหรับเก็บค่า State และ Command ที่จะแชร์กับ ros2_control
  std::vector<double> hw_commands_;
  std::vector<double> hw_positions_;
  std::vector<double> hw_velocities_;
  
  // ตัวแปรสำหรับ Serial Port
  // (จะเพิ่มเข้ามาทีหลังตอน implement .cpp)

  // (แนะนำ) ตัวแปรสำหรับ Kinematics
  double counts_per_revolution_;
  rclcpp::Logger logger_;
    std::vector<std::string> joint_names_;
  std::shared_ptr<rclcpp::Node> node_;
  rclcpp::Subscription<sensor_msgs::msg::JointState>::SharedPtr joint_state_sub_;
  rclcpp::Publisher<std_msgs::msg::Float64>::SharedPtr left_wheel_cmd_pub_;
  rclcpp::Publisher<std_msgs::msg::Float64>::SharedPtr right_wheel_cmd_pub_;

};
} // namespace robot_sim // แนะนำ: เปลี่ยนให้ตรงกัน

#endif // ROBOT_SIM__ROBOT_SIMCONTROL_HPP_