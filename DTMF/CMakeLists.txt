
cmake_minimum_required(VERSION 3.16)

project(DTMF LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Find source files
add_executable(DTMF test.cpp
    Coordinate/Coordinate.cpp
    Coordinate/DTMFEncoder.cpp
    Coordinate/AudioPlayer.cpp
    Communication/PicoCommunication.cpp
    Coordinate/DTMFReceiver.cpp
    Coordinate/DTMFDecoder.cpp
)

# Include directories
target_include_directories(DTMF PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/Coordinate
)

# Find PortAudio
find_package(PkgConfig QUIET)

if(PkgConfig_FOUND)
    pkg_check_modules(PORTAUDIO QUIET IMPORTED_TARGET portaudio-2.0)
endif()

if(TARGET PkgConfig::PORTAUDIO)
    target_link_libraries(DTMF PRIVATE PkgConfig::PORTAUDIO)
else()
    find_path(PORTAUDIO_INCLUDE_DIR portaudio.h REQUIRED)
    find_library(PORTAUDIO_LIBRARY NAMES portaudio REQUIRED)

    target_include_directories(DTMF PRIVATE ${PORTAUDIO_INCLUDE_DIR})
    target_link_libraries(DTMF PRIVATE ${PORTAUDIO_LIBRARY})
endif()

# Windows-specific libraries
if(WIN32)
    target_link_libraries(DTMF PRIVATE winmm ole32)
endif()

# Palle executable (stepper motor control simulation)
add_executable(Palle Palle_main.cpp)
