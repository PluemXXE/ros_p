cmake_minimum_required(VERSION 3.8)
project(robot_node)

if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

# --- 1. ค้นหา Dependencies ทั้งหมดก่อน ---
find_package(ament_cmake REQUIRED)
find_package(rclcpp REQUIRED)
find_package(hardware_interface REQUIRED)
find_package(pluginlib REQUIRED)
find_package(PkgConfig REQUIRED)
pkg_check_modules(LIBSERIAL REQUIRED libserial)


# --- 2. (สำคัญ) "สร้าง" Target ของเราขึ้นมาก่อน ---
add_library(robot_node SHARED
  src/robot_control_system.cpp
)


# --- 3. (สำคัญ) "ตั้งค่า" คุณสมบัติให้กับ Target ที่เพิ่งสร้าง ---
#    (บล็อกนี้ต้องอยู่หลัง add_library เสมอ)

# บอก Compiler ว่า Header ของเราเอง และของ libserial อยู่ที่ไหน
target_include_directories(robot_node PUBLIC
  $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
  $<INSTALL_INTERFACE:include>
  ${LIBSERIAL_INCLUDE_DIRS}
)

# Link Library กับ Dependencies ของ ROS
ament_target_dependencies(robot_node PUBLIC
  rclcpp
  hardware_interface
  pluginlib
)

# Link Library กับ libserial
target_link_libraries(robot_node PUBLIC 
  ${LIBSERIAL_LIBRARIES}
)


# --- 4. ส่วนที่เหลือ (Install และ Export) ---
pluginlib_export_plugin_description_file(hardware_interface robot_node.xml)

install(TARGETS robot_node
  EXPORT export_robot_node
  ARCHIVE DESTINATION lib
  LIBRARY DESTINATION lib
  RUNTIME DESTINATION bin
)
install(DIRECTORY include/
  DESTINATION include
)
ament_export_targets(export_robot_node HAS_LIBRARY_TARGET)
ament_export_dependencies(
  rclcpp
  hardware_interface
  pluginlib
)
ament_package()