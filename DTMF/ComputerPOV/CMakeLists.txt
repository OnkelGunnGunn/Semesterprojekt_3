
cmake_minimum_required(VERSION 3.15)

project(DTMFComputer)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Find PortAudio
find_package(PkgConfig QUIET)

if(PkgConfig_FOUND)
    pkg_check_modules(PORTAUDIO portaudio-2.0)
endif()

add_executable(computer
    src/Computer.cpp
    src/AudioPlayer.cpp
    src/CommunicationProtocol.cpp
    src/Coordinate.cpp
    src/DTMFDecoder.cpp
    src/DTMFEncoder.cpp
    src/DTMFReceiver.cpp
)

target_include_directories(computer PRIVATE include)

# PortAudio configuration
if(PORTAUDIO_FOUND)
    target_include_directories(computer PRIVATE ${PORTAUDIO_INCLUDE_DIRS})
    target_link_directories(computer PRIVATE ${PORTAUDIO_LIBRARY_DIRS})
    target_link_libraries(computer PRIVATE ${PORTAUDIO_LIBRARIES})
else()
    find_path(PORTAUDIO_INCLUDE_DIR portaudio.h REQUIRED)
    find_library(PORTAUDIO_LIBRARY NAMES portaudio REQUIRED)

    target_include_directories(computer PRIVATE ${PORTAUDIO_INCLUDE_DIR})
    target_link_libraries(computer PRIVATE ${PORTAUDIO_LIBRARY})
endif()

# Windows-specific libraries
if(WIN32)
    target_link_libraries(computer PRIVATE
        winmm
        ole32
    )
endif()
