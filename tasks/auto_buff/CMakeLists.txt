cmake_minimum_required(VERSION 3.16)

find_package(Ceres REQUIRED)

set(AUTO_BUFF_SOURCES
    buff_type.cpp
    buff_detector.cpp
    buff_solver.cpp
    buff_aimer.cpp
    buff_target.cpp
)

if(USE_OPENVINO)
  list(APPEND AUTO_BUFF_SOURCES yolo11_buff.cpp)
else()
  # No AX650 buff model yet: compile a stub that returns no detections.
  list(APPEND AUTO_BUFF_SOURCES yolo11_buff_ax.cpp)
endif()

add_library(auto_buff_obj OBJECT ${AUTO_BUFF_SOURCES})
target_link_libraries(auto_buff_obj auto_aim ${CERES_LIBRARIES})

add_library(auto_buff STATIC $<TARGET_OBJECTS:auto_buff_obj>)
target_link_libraries(auto_buff auto_aim ${CERES_LIBRARIES})

if(USE_OPENVINO)
  target_link_libraries(auto_buff_obj openvino::runtime)
  target_link_libraries(auto_buff openvino::runtime)
endif()
