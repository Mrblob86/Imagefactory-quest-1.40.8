cmake_minimum_required(VERSION 3.22)
include(qpm_defines.cmake)
project(${COMPILE_ID})

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED 20)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

add_compile_options(-frtti -fexceptions -O3 -fdeclspec -Wno-invalid-offsetof)
add_compile_definitions(VERSION=\"${MOD_VERSION}\" MOD_ID=\"${MOD_ID}\" UNITY_2021)

file(GLOB_RECURSE cpp_files ${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp)
file(GLOB_RECURSE hook_files
    ${CMAKE_CURRENT_SOURCE_DIR}/extern/includes/beatsaber-hook/shared/inline-hook/*.c
    ${CMAKE_CURRENT_SOURCE_DIR}/extern/includes/beatsaber-hook/shared/inline-hook/*.cpp)

add_library(${COMPILE_ID} SHARED ${cpp_files} ${hook_files})
target_include_directories(${COMPILE_ID} PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(${COMPILE_ID} PRIVATE log z)

include(extern.cmake)

add_custom_command(TARGET ${COMPILE_ID} POST_BUILD
    COMMAND ${CMAKE_STRIP} -d --strip-all $<TARGET_FILE:${COMPILE_ID}>)
