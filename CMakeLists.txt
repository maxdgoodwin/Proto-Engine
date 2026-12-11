cmake_minimum_required(VERSION 3.10)
project(ProtoEngine)

set(CMAKE_CXX_STANDARD 17)

find_package(PkgConfig REQUIRED)
find_package(SDL3 CONFIG REQUIRED)
find_package(SDL3_image CONFIG REQUIRED)

pkg_check_modules(ZMQ REQUIRED libzmq)

add_executable(server ./src/server.cpp ./src/Event.cpp ./src/EventManager.cpp ./src/physics.cpp ./src/timeline.cpp ./src/properties.cpp ./src/CustomAllocator.cpp ./src/SpriteMap.cpp)
add_executable(client ./src/client.cpp ./src/Event.cpp ./src/InputManager.cpp ./src/SpriteMap.cpp)

find_path(CPPZMQ_INCLUDE_DIR zmq.hpp)

if(NOT CPPZMQ_INCLUDE_DIR)
    message(FATAL_ERROR "cppzmq not found")
endif()

include_directories(${CPPZMQ_INCLUDE_DIR})

target_include_directories(server PRIVATE ${ZMQ_INCLUDE_DIRS})
target_include_directories(client PRIVATE ${ZMQ_INCLUDE_DIRS})

target_link_directories(server PRIVATE ${ZMQ_LIBRARY_DIRS})
target_link_directories(client PRIVATE ${ZMQ_LIBRARY_DIRS})

target_link_libraries(server PRIVATE ${ZMQ_LIBRARIES}
    SDL3::SDL3 
    SDL3_image::SDL3_image
    )
target_link_libraries(client PRIVATE ${ZMQ_LIBRARIES}
    SDL3::SDL3 
    SDL3_image::SDL3_image)