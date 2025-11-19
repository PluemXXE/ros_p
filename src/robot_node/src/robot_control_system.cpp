#include "robot_node/robot_control_system.hpp"

#include <chrono>
#include <cmath>
#include <limits>
#include <memory>
#include <vector>
#include <sstream>

#include "hardware_interface/types/hardware_interface_type_values.hpp"
#include "rclcpp/rclcpp.hpp"

namespace robot_node
{
  RobotControlSystem::RobotControlSystem()
  : logger_(rclcpp::get_logger("RobotControlSystem"))
    {
    RCLCPP_INFO(logger_, "Constructing RobotControlSystem Hardware Interface...");
    } // <--- (สำคัญมาก) เพิ่ม '}' ปิดท้าย Constructor ที่นี่
LibSerial::BaudRate convert_baud_rate(int baud_rate)
{
    // สร้าง map เพื่อแปลง int เป็น enum
    const std::map<int, LibSerial::BaudRate> baud_rate_map = {
        {9600, LibSerial::BaudRate::BAUD_9600},
        {19200, LibSerial::BaudRate::BAUD_19200},
        {38400, LibSerial::BaudRate::BAUD_38400},
        {57600, LibSerial::BaudRate::BAUD_57600},
        {115200, LibSerial::BaudRate::BAUD_115200},
        {230400, LibSerial::BaudRate::BAUD_230400}
    };

    auto it = baud_rate_map.find(baud_rate);
    if (it != baud_rate_map.end()) {
        return it->second;
    } else {
        // ถ้าหาไม่เจอ ให้โยน exception
        throw std::runtime_error("Unsupported baud rate");
    }
}
hardware_interface::CallbackReturn RobotControlSystem::on_init(
    const hardware_interface::HardwareInfo & info)
    {
    if (hardware_interface::SystemInterface::on_init(info) != hardware_interface::CallbackReturn::SUCCESS)
    {
        return hardware_interface::CallbackReturn::ERROR;
    }

  logger_ = rclcpp::get_logger("RobotControlSystem");
  RCLCPP_INFO(logger_, "Initializing RobotControlSystem Hardware Interface...");

  // --- อ่านพารามิเตอร์จาก URDF ---
  port_name_ = info_.hardware_parameters["port_name"];
  baud_rate_ = std::stoi(info_.hardware_parameters["baud_rate"]);
  counts_per_revolution_ = std::stod(info_.hardware_parameters["counts_per_revolution"]);

  // --- เตรียมขนาดของ Vector ---
  hw_positions_.resize(info_.joints.size(), std::numeric_limits<double>::quiet_NaN());
  hw_velocities_.resize(info_.joints.size(), std::numeric_limits<double>::quiet_NaN());
  hw_commands_.resize(info_.joints.size(), std::numeric_limits<double>::quiet_NaN());

  // --- ตรวจสอบ Interface ที่จำเป็น ---
  for (const hardware_interface::ComponentInfo & joint : info_.joints)
  {
    // ต้องมี Command Interface สำหรับ Velocity
    if (joint.command_interfaces.size() != 1 || joint.command_interfaces[0].name != hardware_interface::HW_IF_VELOCITY)
    {
      RCLCPP_FATAL(logger_, "Joint '%s' must have exactly one command interface named 'velocity'.", joint.name.c_str());
      return hardware_interface::CallbackReturn::ERROR;
    }
    // ต้องมี State Interface สำหรับ Position และ Velocity
    if (joint.state_interfaces.size() != 2 || joint.state_interfaces[0].name != hardware_interface::HW_IF_POSITION || joint.state_interfaces[1].name != hardware_interface::HW_IF_VELOCITY)
    {
      RCLCPP_FATAL(logger_, "Joint '%s' must have exactly two state interfaces named 'position' and 'velocity'.", joint.name.c_str());
      return hardware_interface::CallbackReturn::ERROR;
    }
  }

  RCLCPP_INFO(logger_, "Initialization successful.");
  return hardware_interface::CallbackReturn::SUCCESS;
}

std::vector<hardware_interface::StateInterface> RobotControlSystem::export_state_interfaces()
{
  std::vector<hardware_interface::StateInterface> state_interfaces;
  for (uint i = 0; i < info_.joints.size(); i++)
  {
    state_interfaces.emplace_back(hardware_interface::StateInterface(
      info_.joints[i].name, hardware_interface::HW_IF_POSITION, &hw_positions_[i]));
    state_interfaces.emplace_back(hardware_interface::StateInterface(
      info_.joints[i].name, hardware_interface::HW_IF_VELOCITY, &hw_velocities_[i]));
  }
  return state_interfaces;
}

std::vector<hardware_interface::CommandInterface> RobotControlSystem::export_command_interfaces()
{
  std::vector<hardware_interface::CommandInterface> command_interfaces;
  for (uint i = 0; i < info_.joints.size(); i++)
  {
    command_interfaces.emplace_back(hardware_interface::CommandInterface(
      info_.joints[i].name, hardware_interface::HW_IF_VELOCITY, &hw_commands_[i]));
  }
  return command_interfaces;
}

hardware_interface::CallbackReturn RobotControlSystem::on_activate(
  const rclcpp_lifecycle::State & /*previous_state*/)
{
  RCLCPP_INFO(logger_, "Activating Hardware Interface...");
  // ตั้งค่าเริ่มต้นให้ State ทั้งหมดเป็น 0
  for (uint i = 0; i < hw_positions_.size(); i++)
  {
    hw_positions_[i] = 0.0;
    hw_velocities_[i] = 0.0;
    hw_commands_[i] = 0.0;
  }
  
   try {
    serial_port_.Open(port_name_);

    // --- (สำคัญ) เรียกใช้ฟังก์ชัน Helper เพื่อแปลงค่า ---
    serial_port_.SetBaudRate(convert_baud_rate(baud_rate_));
    
  } catch (const LibSerial::OpenFailed&) {
    RCLCPP_FATAL(logger_, "Failed to open serial port %s", port_name_.c_str());
    return hardware_interface::CallbackReturn::ERROR;
  } catch (const std::runtime_error& e) { // <-- แก้ไข catch block ให้ถูกต้อง
    RCLCPP_FATAL(logger_, "Failed to set baud rate %d on serial port %s: %s", baud_rate_, port_name_.c_str(), e.what());
    return hardware_interface::CallbackReturn::ERROR;
  }
  
  RCLCPP_INFO(logger_, "Successfully activated and opened serial port %s at %d baud.", port_name_.c_str(), baud_rate_);
  return hardware_interface::CallbackReturn::SUCCESS;
}

hardware_interface::CallbackReturn RobotControlSystem::on_deactivate(
  const rclcpp_lifecycle::State & /*previous_state*/)
{
  RCLCPP_INFO(logger_, "Deactivating Hardware Interface...");
  serial_port_.Close();
  RCLCPP_INFO(logger_, "Successfully deactivated and closed serial port.");
  return hardware_interface::CallbackReturn::SUCCESS;
}


hardware_interface::return_type RobotControlSystem::read( const rclcpp::Time & /*time*/, const rclcpp::Duration & /*period*/)
{
    DataPack sensor_data;
    
    static int read_fail_count = 0;
    static int read_success_count = 0;
    
    if (readDataMCU(sensor_data)) {
        processEncoderData(sensor_data);
        data_valid_ = true;
        last_encoder_time_ = clock_->now();
        read_success_count++;
        read_fail_count = 0;
        
        // RCLCPP_INFO_THROTTLE(logger_, *clock_, 100, 
        //                    "Encoders: A=%.2fmm, B=%.2fmm, Positions: L=%.3frad, R=%.3frad (Success: %d)",
        //                    sensor_data.motorEncoderA, sensor_data.motorEncoderB,
        //                    hw_positions_[0], hw_positions_[1], read_success_count);
    } else {
        data_valid_ = false;
        read_fail_count++;
        
        // ถ้าล้มเหลวติดต่อกันหลายครั้ง ให้เคลียร์ buffer
        // if (read_fail_count > 10) {
        //     RCLCPP_WARN(logger_, "Multiple read failures (%d), clearing buffer", read_fail_count);
        //     clearSerialBuffer();
        //     read_fail_count = 0;
        // }
        
        RCLCPP_DEBUG_THROTTLE(logger_, *clock_, 1000, 
                          "No encoder data (Fail count: %d)", read_fail_count);
    }
    
    return hardware_interface::return_type::OK;
}


hardware_interface::return_type RobotControlSystem::write(const rclcpp::Time & /*time*/, const rclcpp::Duration & /*period*/)
{ 
    // if(hw_commands_[0] == 0&& hw_commands_[1] == 0)
    // {
      // sendCommandToArduino();  
    // }
    sendCommandToArduino();
    return hardware_interface::return_type::OK;
}
bool RobotControlSystem::readDataMCU(DataPack& data)
{
    try {
        // ตรวจสอบว่ามีข้อมูลใน buffer
        size_t available_bytes = serial_port_.GetNumberOfBytesAvailable();
        
        if (available_bytes > 0) {
            RCLCPP_DEBUG(logger_, "Available bytes: %zu", available_bytes);
            
            std::string line;
            // ลด timeout และใช้วิธีอ่านทีละบรรทัด
            serial_port_.ReadLine(line, '\n', 50); // timeout 50ms
            
            if (!line.empty()) {
                // ลบ carriage return ถ้ามี
                if (!line.empty() && line.back() == '\r') {
                    line.pop_back();
                }
                
                RCLCPP_DEBUG(logger_, "Raw line received: '%s'", line.c_str());
                
                size_t comma_pos = line.find(',');
                if (comma_pos != std::string::npos && comma_pos > 0) {
                    std::string encoderA_str = line.substr(0, comma_pos);
                    std::string encoderB_str = line.substr(comma_pos + 1);
                    
                    try {
                        data.motorEncoderA = std::stof(encoderA_str);
                        data.motorEncoderB = std::stof(encoderB_str);
                        
                        RCLCPP_DEBUG(logger_, "Successfully parsed - A: %.6f, B: %.6f", 
                                    data.motorEncoderA, data.motorEncoderB);
                        return true;
                    } catch (const std::exception& e) {
                        RCLCPP_ERROR(logger_, "Failed to parse numbers from '%s': %s", line.c_str(), e.what());
                    }
                } else {
                    RCLCPP_WARN(logger_, "Invalid format or no comma in: '%s'", line.c_str());
                }
            }
        } else {
            RCLCPP_DEBUG_THROTTLE(logger_, *clock_, 2000, "No data available from serial port");
        }
    } catch (const std::exception& e) {
        RCLCPP_ERROR_THROTTLE(logger_, *clock_, 1000, "Serial read error: %s", e.what());
    }
    return false;
}

void RobotControlSystem::processEncoderData(const DataPack& data)
{
    // ตรวจสอบค่าก่อนแปลง
    RCLCPP_DEBUG(logger_, "Raw encoder values: A=%f, B=%f", 
                 data.motorEncoderA, data.motorEncoderB);
    
    // แปลงจาก millimeter เป็น radians
    const double wheel_radius = 0.0325;
    
    hw_positions_[0] = (data.motorEncoderA / 1000.0) / wheel_radius;
    hw_positions_[1] = (data.motorEncoderB / 1000.0) / wheel_radius;
    
    hw_velocities_[0] = 0.0;
    hw_velocities_[1] = 0.0;
}
 void RobotControlSystem::clearSerialBuffer() {
        try {
            size_t available = serial_port_.GetNumberOfBytesAvailable();
            if (available > 0) {
                RCLCPP_DEBUG(logger_, "Clearing %zu bytes from serial buffer", available);
                std::string dummy;
                while (serial_port_.IsDataAvailable()) {
                    serial_port_.ReadLine(dummy, '\n', 10);
                }
            }
        } catch (const std::exception& e) {
            RCLCPP_WARN(logger_, "Error clearing buffer: %s", e.what());
        }
    }
bool RobotControlSystem::sendCommandToArduino()
{
    try {
        // Debug ละเอียดก่อนส่ง
        // RCLCPP_INFO(logger_, "=== DEBUG SEND COMMAND ===");
        // RCLCPP_INFO(logger_, "hw_commands_[0] (linear): %.10f", hw_commands_[0]);
        // RCLCPP_INFO(logger_, "hw_commands_[1] (angular): %.10f", hw_commands_[1]);
        // RCLCPP_INFO(logger_, "hw_commands_ size: %zu", hw_commands_.size());
        
        // ตรวจสอบว่าค่ามาจากไหน
        // for(size_t i = 0; i < hw_commands_.size(); i++) {
            // RCLCPP_INFO(logger_, "hw_commands_[%zu]: %.10f", i, hw_commands_[i]);
        // }
        RCLCPP_INFO_THROTTLE(logger_, *clock_, 100, "hw_commands_[%u]: %.10f hw_commands_[%u]: %.10f", 0, hw_commands_[0], 1, hw_commands_[1]);
        // ใช้ text protocol
        std::stringstream cmd;
        cmd << std::fixed << std::setprecision(6) 
            << hw_commands_[0] << "," << hw_commands_[1] << "\n";
        
        std::string cmd_str = cmd.str();
        
        // RCLCPP_INFO(logger_, "Actual string being sent: '%s'", cmd_str.c_str());
        // RCLCPP_INFO(logger_, "String length: %zu", cmd_str.length());
        
        // ส่งแบบ string
        serial_port_.Write(cmd_str);
        serial_port_.DrainWriteBuffer();
        
        // RCLCPP_INFO(logger_, "=== END DEBUG ===");
        
        return true;

    } catch (const std::exception& e) {
        RCLCPP_ERROR_THROTTLE(logger_, *clock_, 1000, 
                            "Command write error: %s", e.what());
        return false;
    }
}
}  // namespace robot_node

#include "pluginlib/class_list_macros.hpp"
PLUGINLIB_EXPORT_CLASS(
  robot_node::RobotControlSystem, hardware_interface::SystemInterface)