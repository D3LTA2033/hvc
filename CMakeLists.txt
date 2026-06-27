cmake_minimum_required(VERSION 3.20)

project(HV
    VERSION 0.1
    LANGUAGES C
    DESCRIPTION "Hybrid Virtualization C compiler and virtual machine"
)

set(CMAKE_C_STANDARD 23)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_SOURCE_DIR}/build/bin)
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_SOURCE_DIR}/build/lib)

file(GLOB_RECURSE HV_SRC CONFIGURE_DEPENDS
    "${CMAKE_SOURCE_DIR}/src/*.c"
)
file(GLOB_RECURSE HV_INCLUDE CONFIGURE_DEPENDS
    "${CMAKE_SOURCE_DIR}/include/**/*.h"
    "${CMAKE_SOURCE_DIR}/include/*.h"
)

add_executable(hvcompile ${HV_SRC})

target_include_directories(hvcompile
    PRIVATE
        ${CMAKE_SOURCE_DIR}/include
)

if (MSVC)
    target_compile_options(hvcompile PRIVATE /W4 /permissive-)
else()
    target_compile_options(hvcompile PRIVATE -Wall -Wextra -Wpedantic)
endif()

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Debug CACHE STRING
        "Choose the type of build (Debug or Release)" FORCE)
endif()

set(CMAKE_C_FLAGS_DEBUG   "-g -O0")
set(CMAKE_C_FLAGS_RELEASE "-O2")

message(STATUS "")
message(STATUS "===== HV Build Configuration =====")
message(STATUS "Project Name:     ${PROJECT_NAME}")
message(STATUS "Compiler:         ${CMAKE_C_COMPILER_ID} (${CMAKE_C_COMPILER})")
message(STATUS "Build Type:       ${CMAKE_BUILD_TYPE}")
message(STATUS "C Standard:       C${CMAKE_C_STANDARD}")
message(STATUS "Source files:     ${HV_SRC}")
message(STATUS "Header files:     ${HV_INCLUDE}")
message(STATUS "Executable:       ${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/hvcompile")
message(STATUS "==================================")
message(STATUS "")

source_group(TREE "${CMAKE_SOURCE_DIR}/src" PREFIX "Source Files" FILES ${HV_SRC})
source_group(TREE "${CMAKE_SOURCE_DIR}/include" PREFIX "Header Files" FILES ${HV_INCLUDE})