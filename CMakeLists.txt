cmake_minimum_required(VERSION 3.16)
project(fast_livo)

if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# -march=native gives the best speed, but the binary (and every library it shares
# Eigen types with, e.g. vikit) must then run on the CPU it was built on.
option(FAST_LIVO_NATIVE_OPT "Optimize for the build machine's CPU (-march=native)" ON)
option(FAST_LIVO_INSTALL_CONFIG "Install the preset YAML files into share/" ON)

add_compile_options(-pthread -fexceptions)
if(CMAKE_SYSTEM_PROCESSOR MATCHES "^(arm|aarch64|ARM|AARCH64)")
  add_compile_definitions(ARM_ARCH)
  set(_arch_flags -mcpu=native -mtune=native)
else()
  add_compile_definitions(X86_ARCH)
  set(_arch_flags -march=native -mtune=native)
endif()
if(FAST_LIVO_NATIVE_OPT)
  add_compile_options("$<$<CONFIG:Release>:${_arch_flags}>")
endif()
add_compile_options("$<$<CONFIG:Release>:-O3;-funroll-loops>")

include(ProcessorCount)
ProcessorCount(N)
if(N GREATER 4)
  set(N 4)
endif()
if(N GREATER 1)
  add_compile_definitions(MP_EN MP_PROC_NUM=${N})
else()
  add_compile_definitions(MP_PROC_NUM=1)
endif()

find_package(ament_cmake REQUIRED)
find_package(rclcpp REQUIRED)
find_package(rcpputils REQUIRED)
find_package(builtin_interfaces REQUIRED)
find_package(geometry_msgs REQUIRED)
find_package(nav_msgs REQUIRED)
find_package(sensor_msgs REQUIRED)
find_package(visualization_msgs REQUIRED)
find_package(tf2 REQUIRED)
find_package(tf2_ros REQUIRED)
find_package(tf2_geometry_msgs REQUIRED)
find_package(cv_bridge REQUIRED)
find_package(image_transport REQUIRED)
find_package(pcl_conversions REQUIRED)
find_package(livox_ros_driver2 REQUIRED)
find_package(vikit_common REQUIRED)
find_package(vikit_ros REQUIRED)
find_package(Eigen3 REQUIRED)
find_package(PCL REQUIRED COMPONENTS common filters)
find_package(OpenCV REQUIRED COMPONENTS core imgproc imgcodecs)
find_package(Sophus REQUIRED)
find_package(fmt REQUIRED)
find_package(Boost REQUIRED)
find_package(OpenMP REQUIRED)

set(ros_dependencies
  rclcpp
  rcpputils
  builtin_interfaces
  geometry_msgs
  nav_msgs
  sensor_msgs
  visualization_msgs
  tf2
  tf2_ros
  tf2_geometry_msgs
  cv_bridge
  image_transport
  pcl_conversions
  livox_ros_driver2
  vikit_common
  vikit_ros
)

add_library(${PROJECT_NAME}_core SHARED
  src/frame.cpp
  src/IMU_Processing.cpp
  src/LIVMapper.cpp
  src/preprocess.cpp
  src/utils.cpp
  src/vio.cpp
  src/visual_point.cpp
  src/voxel_map.cpp
)
target_include_directories(${PROJECT_NAME}_core PUBLIC
  $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
  ${PCL_INCLUDE_DIRS}
  # vikit's exported targets point at the wrong include directory
  ${vikit_common_INCLUDE_DIRS}
  ${vikit_ros_INCLUDE_DIRS}
)
target_compile_definitions(${PROJECT_NAME}_core PUBLIC ${PCL_DEFINITIONS})
ament_target_dependencies(${PROJECT_NAME}_core ${ros_dependencies})
target_link_libraries(${PROJECT_NAME}_core
  vikit_common::vikit_common
  vikit_ros::vikit_ros
  Eigen3::Eigen
  Sophus::Sophus
  fmt::fmt
  Boost::boost
  OpenMP::OpenMP_CXX
  ${PCL_LIBRARIES}
  ${OpenCV_LIBRARIES}
)

add_executable(fastlivo_mapping src/main.cpp)
target_link_libraries(fastlivo_mapping ${PROJECT_NAME}_core)

install(TARGETS ${PROJECT_NAME}_core
  LIBRARY DESTINATION lib
  ARCHIVE DESTINATION lib
)
install(TARGETS fastlivo_mapping DESTINATION lib/${PROJECT_NAME})
install(DIRECTORY launch rviz DESTINATION share/${PROJECT_NAME})
if(FAST_LIVO_INSTALL_CONFIG)
  install(DIRECTORY config DESTINATION share/${PROJECT_NAME})
endif()

if(BUILD_TESTING)
  find_package(ament_cmake_gtest REQUIRED)
  find_package(launch_testing_ament_cmake REQUIRED)

  find_package(PCL REQUIRED COMPONENTS io)
  ament_add_gtest(test_math_utils test/test_math_utils.cpp)
  target_link_libraries(test_math_utils ${PROJECT_NAME}_core)
  ament_add_gtest(test_pcd_writer test/test_pcd_writer.cpp)
  target_link_libraries(test_pcd_writer ${PROJECT_NAME}_core ${PCL_IO_LIBRARIES})

  add_launch_test(test/test_node_startup.py TIMEOUT 120)
endif()

ament_package()
