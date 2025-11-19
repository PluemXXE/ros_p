cmake_minimum_required(VERSION 3.8)
project(robot_sim)

if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

# 1. ค้นหา Dependencies
find_package(ament_cmake REQUIRED)
find_package(rclcpp REQUIRED)
find_package(hardware_interface REQUIRED)
find_package(pluginlib REQUIRED)

# 2. สร้าง Library ขึ้นมาก่อน
add_library(robot_sim SHARED
  src/robot_simcontrol.cpp
)

# 3. สร้าง Visibility Header สำหรับ Target "robot_sim"
# ส่วนนี้จะสร้างไฟล์ include/robot_sim/visibility_control.h ขึ้นมา
# และยังทำให้ CMake รู้จัก Definition ที่เกี่ยวข้องกับ visibility ด้วย
include(GenerateExportHeader)
generate_export_header(robot_sim
  BASE_NAME robot_sim
  EXPORT_MACRO_NAME ROBOT_SIM_EXPORT
  EXPORT_FILE_NAME include/robot_sim/visibility_control.h
)

# 4. บอก Target "robot_sim" ว่าจะหา Header ได้จากที่ไหน
target_include_directories(robot_sim PUBLIC
  $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
  $<INSTALL_INTERFACE:include>
)

# 5. ลิงก์ Dependencies เข้ากับ Target ของเรา
ament_target_dependencies(robot_sim
  rclcpp
  hardware_interface
  pluginlib
)

# *** จุดที่แก้ไข ***
# บอกให้คอมไพเลอร์กำหนด ROBOT_SIM_BUILDING_DLL เมื่อทำการคอมไพล์ Target นี้
# ซึ่งจะทำให้ visibility_control.h เลือกใช้โหมด EXPORT
target_compile_definitions(robot_sim PRIVATE "ROBOT_SIM_BUILDING_DLL")
pluginlib_export_plugin_description_file(hardware_interface robot_sim_control_plugin.xml)

# 6. ติดตั้งทุกอย่าง
install(TARGETS
  robot_sim
  ARCHIVE DESTINATION lib
  LIBRARY DESTINATION lib
  RUNTIME DESTINATION bin
)

install(
    DIRECTORY include/
    DESTINATION include
)

install(
  DIRECTORY launch config urdf meshes
  DESTINATION share/${PROJECT_NAME}
)

install(
  FILES robot_sim_control_plugin.xml
  DESTINATION share/${PROJECT_NAME}
)

# ส่วน Testing และ ament_package()
if(BUILD_TESTING)
  find_package(ament_lint_auto REQUIRED)
  set(ament_cmake_copyright_FOUND TRUE)
  set(ament_cmake_cpplint_FOUND TRUE)
  ament_lint_auto_find_test_dependencies()
endif()

ament_package()