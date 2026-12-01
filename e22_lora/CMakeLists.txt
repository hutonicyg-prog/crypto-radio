cmake_minimum_required(VERSION 3.20)
project(E22_LoRa LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Компиляторные флаги
if(MSVC)
    add_compile_options(/W4 /utf-8)
elseif(CMAKE_CXX_COMPILER_ID STREQUAL "GNU" OR CMAKE_CXX_COMPILER_ID STREQUAL "Clang")
    add_compile_options(-Wall -Wextra -pedantic)
endif()

# Включаемые файлы
include_directories(${CMAKE_CURRENT_SOURCE_DIR}/include)

# Исходные файлы для TX
set(TX_SOURCES
    src/e22_driver.cpp
    src/e22_tx.cpp
)

# Исходные файлы для RX
set(RX_SOURCES
    src/e22_driver.cpp
    src/e22_rx.cpp
)

# Создаём исполняемые файлы
add_executable(e22_tx ${TX_SOURCES})
add_executable(e22_rx ${RX_SOURCES})

# Установка выходных директорий
set_target_properties(e22_tx PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY_RELEASE "${CMAKE_BINARY_DIR}/Release"
    RUNTIME_OUTPUT_DIRECTORY_DEBUG "${CMAKE_BINARY_DIR}/Debug"
)

set_target_properties(e22_rx PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY_RELEASE "${CMAKE_BINARY_DIR}/Release"
    RUNTIME_OUTPUT_DIRECTORY_DEBUG "${CMAKE_BINARY_DIR}/Debug"
)
