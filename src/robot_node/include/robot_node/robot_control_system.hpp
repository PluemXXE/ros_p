#ifndef ROBOT_NODE__ROBOT_CONTROL_SYSTEM_HPP_
#define ROBOT_NODE__ROBOT_CONTROL_SYSTEM_HPP_

#include <vector>
#include <string>
#include <memory>

#include "hardware_interface/system_interface.hpp"
#include "hardware_interface/handle.hpp"
#include "hardware_interface/hardware_info.hpp"
#include "hardware_interface/types/hardware_interface_return_values.hpp"
#include "rclcpp/rclcpp.hpp"
#include "rclcpp_lifecycle/state.hpp"
#include "robot_node/visibility_control.h"

// (ถ้าจะใช้) เพิ่ม Include สำหรับ Serial Library ของคุณ
#include <libserial/SerialPort.h>

struct data_pack
{
  double left_encoder,right_encoder;
  double imu_[3]; //xyz
};

namespace robot_node
{
class RobotControlSystem : public hardware_interface::SystemInterface
{
public:
  ROBOT_NODE_PUBLIC
  RobotControlSystem();
  ROBOT_NODE_PUBLIC
  hardware_interface::CallbackReturn on_init(const hardware_interface::HardwareInfo & info) override;

  ROBOT_NODE_PUBLIC
  std::vector<hardware_interface::StateInterface> export_state_interfaces() override;

  ROBOT_NODE_PUBLIC
  std::vector<hardware_interface::CommandInterface> export_command_interfaces() override;

  ROBOT_NODE_PUBLIC
  hardware_interface::CallbackReturn on_activate(const rclcpp_lifecycle::State & previous_state) override;

  ROBOT_NODE_PUBLIC
  hardware_interface::CallbackReturn on_deactivate(const rclcpp_lifecycle::State & previous_state) override;

  ROBOT_NODE_PUBLIC
  hardware_interface::return_type read(const rclcpp::Time & time, const rclcpp::Duration & period) override;

  ROBOT_NODE_PUBLIC
  hardware_interface::return_type write(const rclcpp::Time & time, const rclcpp::Duration & period) override;

private:
  // ตัวแปรสำหรับเก็บค่า State และ Command ที่จะแชร์กับ ros2_control
  std::vector<double> hw_commands_;
  std::vector<double> hw_positions_;
  std::vector<double> hw_velocities_;
  // ตัวแปรสำหรับ Serial Port
  LibSerial::SerialPort serial_port_;
  std::string port_name_;
  int baud_rate_;

  bool data_valid_ = false;
  rclcpp::Time last_encoder_time_;
  rclcpp::Clock::SharedPtr clock_ = std::make_shared<rclcpp::Clock>();
  rclcpp::Logger logger_;
  double counts_per_revolution_;
  #pragma pack(1)
  struct DataPack {
    float motorEncoderA;    // 4 bytes ← เปลี่ยนจาก double เป็น float
    float motorEncoderB;    // 4 bytes
    float GyroX;           // 4 bytes
    float GyroY;           // 4 bytes
    float GyroZ;           // 4 bytes
    uint8_t statusFlag;     // 1 byte
  }; // ขนาดรวม: 4*5 + 1 = 21 bytes
  #pragma pack()
  #pragma pack(push, 1)
    struct CommandPack {
        float linear_vel;    // ความเร็วเชิงเส้น (m/s)
        float angular_vel;   // ความเร็วเชิงมุม (rad/s)
        int16_t servo1;      // สำหรับ servo อื่นๆ (ถ้ามี)
        int16_t servo2;
        int16_t servo3;
    };
    #pragma pack(pop)

    // ฟังก์ชันอ่านข้อมูล
    bool readDataMCU(DataPack& data);
    void processEncoderData(const DataPack& data);
    bool sendCommandToArduino();
    void clearSerialBuffer();
};
} // namespace robot_node

#endif // ROBOT_NODE__ROBOT_CONTROL_SYSTEM_HPP_