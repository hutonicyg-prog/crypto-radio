cmake_minimum_required(VERSION 3.20)
project(CryptoRadioProject LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include_directories(${CMAKE_SOURCE_DIR}/include)

set(SOURCES
    src/chacha20.cpp
    src/gost_kuznechik.cpp
    src/lz77.cpp
    src/radio_channel.cpp
    src/terminal_emulator.cpp
    src/main.cpp
)

add_executable(CryptoRadio ${SOURCES})

# On Windows, use Sleep for delay
if(WIN32)
    target_link_libraries(CryptoRadio PRIVATE winmm)
endif()
