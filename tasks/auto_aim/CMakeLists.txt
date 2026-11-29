cmake_minimum_required(VERSION 3.16)

add_subdirectory(planner/tinympc)

set(AUTO_AIM_SOURCES
    armor.cpp
    classifier.cpp
    detector.cpp
    solver.cpp
    imm.cpp
    aimer.cpp
    target.cpp
    tracker.cpp
    voter.cpp
    shooter.cpp
    yolo.cpp
    yolos/yolov5.cpp
    yolos/yolov8.cpp
    yolos/yolo11.cpp
    multithread/commandgener.cpp
    planner/planner.cpp
    ${PROJECT_SOURCE_DIR}/tasks/infer/infer_backend.cpp
)

if(USE_OPENVINO)
  list(APPEND AUTO_AIM_SOURCES
    ${PROJECT_SOURCE_DIR}/tasks/infer/openvino_backend.cpp
    multithread/mt_detector.cpp
  )
endif()

if(USE_AX_ENGINE)
  list(APPEND AUTO_AIM_SOURCES ${PROJECT_SOURCE_DIR}/tasks/infer/ax_engine.cpp)
endif()

add_library(auto_aim OBJECT ${AUTO_AIM_SOURCES})

target_link_libraries(auto_aim io tinympcstatic)

if(USE_OPENVINO)
  target_link_libraries(auto_aim openvino::runtime)
endif()

if(USE_AX_ENGINE)
  target_link_libraries(auto_aim axengine)
endif()
