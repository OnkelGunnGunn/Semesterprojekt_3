cmake_minimum_required(VERSION 3.10)

project(Coordinate)

set(CMAKE_CXX_STANDARD 17)

# Add your source files
add_executable(robot_pov
    src/Robot_pov.cpp
    src/AudioPlayer.cpp
    src/CommunicationProtocol.cpp
    src/Coordinate.cpp
    src/DTMFDecoder.cpp
    src/DTMFEncoder.cpp
    src/DTMFReceiver.cpp
)

add_executable(dtmf_sounds
    src/DTMF_Sounds.cpp
    src/AudioPlayer.cpp
    src/CommunicationProtocol.cpp
    src/Coordinate.cpp
    src/DTMFDecoder.cpp
    src/DTMFEncoder.cpp
    src/DTMFReceiver.cpp
)

find_package(PkgConfig REQUIRED)
pkg_check_modules(LIBGPIOD IMPORTED_TARGET libgpiod)

target_include_directories(robot_pov PUBLIC include)
target_include_directories(dtmf_sounds PUBLIC include)

# The motor library needs libgpiod, which is present on the robot.
if (LIBGPIOD_FOUND)
    add_library(palle STATIC src/Palle.cpp)
    target_include_directories(palle PUBLIC include)
    target_link_libraries(palle PUBLIC PkgConfig::LIBGPIOD)
    target_link_libraries(robot_pov PRIVATE palle)
endif()
