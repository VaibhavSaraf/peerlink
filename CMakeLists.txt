cmake_minimum_required(VERSION 3.22)
project(peerlink LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Debug CACHE STRING "Build type" FORCE)
endif()

find_package(Threads REQUIRED)

# Everything except main() lives in a library, so tests can link to it later.
add_library(peerlink_core STATIC
  src/platform.cpp
  src/socket.cpp
  src/tcp.cpp
)
target_include_directories(peerlink_core PUBLIC include)
target_link_libraries(peerlink_core PUBLIC Threads::Threads)

if(WIN32)
  target_link_libraries(peerlink_core PUBLIC ws2_32)
  # Stop <windows.h> from adding min/max macros and the old winsock.h.
  target_compile_definitions(peerlink_core PUBLIC NOMINMAX WIN32_LEAN_AND_MEAN)
endif()

if(MSVC)
  target_compile_options(peerlink_core PUBLIC /W4 /permissive-)
else()
  target_compile_options(peerlink_core PUBLIC -Wall -Wextra -Wpedantic)
endif()

add_executable(peerlink src/main.cpp)
target_link_libraries(peerlink PRIVATE peerlink_core)
