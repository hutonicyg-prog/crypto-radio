cmake_minimum_required(VERSION 3.20)
project(CryptoRadio LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Компиляторные флаги
if(MSVC)
    add_compile_options(/W4 /utf-8)
elseif(CMAKE_CXX_COMPILER_ID STREQUAL "GNU" OR CMAKE_CXX_COMPILER_ID STREQUAL "Clang")
    add_compile_options(-Wall -Wextra -pedantic -finput-charset=UTF-8)
endif()

# Включаемые файлы
include_directories(${CMAKE_CURRENT_SOURCE_DIR}/include)

# Исходные файлы
set(SOURCES
    src/main.cpp
    src/chacha20.cpp
    src/gost_kuznechik.cpp
    src/lz77.cpp
    src/radio_channel.cpp
    src/terminal_emulator.cpp
)

# Создаём исполняемый файл
add_executable(CryptoRadio ${SOURCES})

# Установка директории запуска
if(MSVC)
    set_property(TARGET CryptoRadio PROPERTY VS_DEBUGGER_WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/build")
endif()

# Копирование выходного файла
set_target_properties(CryptoRadio PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY_RELEASE "${CMAKE_BINARY_DIR}/Release"
    RUNTIME_OUTPUT_DIRECTORY_DEBUG "${CMAKE_BINARY_DIR}/Debug"
)
