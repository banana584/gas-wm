cmake_minimum_required(VERSION 3.19)
project(gas-compositor VERSION 1.0.0 LANGUAGES C)

option(ENABLE_ASAN "Enable AddressSanitizer" OFF)

if(ENABLE_ASAN)
    add_compile_options(-fsanitize=address -fno-omit-frame-pointer)
    add_link_options(-fsanitize=address)
endif()

find_package(PkgConfig REQUIRED)
pkg_check_modules(LUA REQUIRED lua5.4)
pkg_check_modules(LIBSEAT REQUIRED libseat)
pkg_check_modules(EGL REQUIRED IMPORTED_TARGET egl)
pkg_check_modules(DRM REQUIRED IMPORTED_TARGET libdrm)
pkg_check_modules(GBM REQUIRED IMPORTED_TARGET gbm)

function(config_target target)
    target_include_directories(${target} PRIVATE include)
    target_compile_features(${target} PRIVATE c_std_11)
    set_target_properties(${target} PROPERTIES C_STANDARD 11 C_STANDARD_REQUIRED ON C_EXTENSIONS ON)
    target_compile_options(${target} PRIVATE -Wall -Wextra -Werror)
endfunction()

find_program(GLSLC glslc REQUIRED)

set(SHADER_SOURCE_DIR "${CMAKE_SOURCE_DIR}/shaders")
set(SHADER_BINARY_DIR "${CMAKE_BINARY_DIR}/shaders")
set(SHADER_OUTPUT_DIR "$<TARGET_FILE_DIR:compositor>/shaders")

file(MAKE_DIRECTORY ${SHADER_BINARY_DIR}/gl)
file(MAKE_DIRECTORY ${SHADER_BINARY_DIR}/vk)

foreach(SHADER tri.vert tri.frag)
    set(SOURCE_SHADER "${SHADER_SOURCE_DIR}/vk/${SHADER}")
    set(SPIRV_SHADER "${SHADER_BINARY_DIR}/vk/${SHADER}.spv")
    add_custom_command(OUTPUT "${SPIRV_SHADER}" COMMAND ${GLSLC} "${SOURCE_SHADER}" -o "${SPIRV_SHADER}" DEPENDS "${SOURCE_SHADER}" VERBATIM)

    list(APPEND SPIRV_FILES "${SPIRV_SHADER}")
    list(APPEND GLSL_FILES "${SHADER_SOURCE_DIR}/gl/${SHADER}")
endforeach()

add_custom_target(shaders ALL DEPENDS ${SPIRV_FILES})

add_custom_command(TARGET shaders POST_BUILD COMMAND ${CMAKE_COMMAND} -E make_directory "${SHADER_OUTPUT_DIR}/gl" COMMAND ${CMAKE_COMMAND} -E copy_if_different ${GLSL_FILES} "${SHADER_OUTPUT_DIR}/gl" VERBATIM)

add_library(malloc SHARED
    src/allocators/heap.c
    src/allocators/malloc.c
)
config_target(malloc)

add_library(logger SHARED
    src/logger/logger.c
)
config_target(logger)

add_library(data_structures SHARED
    src/data_structures/vector.c
    src/data_structures/slot_map.c
    src/data_structures/ring.c
    src/data_structures/queue.c
    src/data_structures/hashmap.c
    src/data_structures/heap.c
)
config_target(data_structures)

add_library(events SHARED
    src/events/handler.c
)
config_target(events)

add_library(devices SHARED
    src/input/devices.c
)
config_target(devices)
target_link_libraries(devices PRIVATE events udev)

add_library(config SHARED
    src/config/lua.c
    src/config/keys.c
)
config_target(config)
target_include_directories(config PUBLIC ${LUA_INCLUDE_DIRS})
target_link_libraries(config PUBLIC ${LUA_LIBRARIES})

add_library(drm SHARED
    src/rendering/drm/drm.c
)
config_target(drm)
target_link_libraries(drm PRIVATE events PkgConfig::DRM PkgConfig::GBM)

add_library(gl SHARED
    src/rendering/gl/shaders.c
    src/rendering/gl/programs.c
    src/rendering/gl/buffers.c
    src/rendering/gl/vertex_arrays.c
    src/rendering/gl/textures.c
    src/rendering/gl/loading.c
    src/rendering/gl/drawing.c
)
config_target(gl)
target_link_libraries(gl PRIVATE data_structures PkgConfig::EGL drm)

add_library(vk SHARED
    src/rendering/vk/loading.c
    src/rendering/vk/devices.c
    src/rendering/vk/shaders.c
    src/rendering/vk/pipelines.c
    src/rendering/vk/buffers.c
    src/rendering/vk/command_buffers.c
    src/rendering/vk/bindings.c
    src/rendering/vk/textures.c
    src/rendering/vk/drawing.c
)
config_target(vk)
target_link_libraries(vk PRIVATE ${CMAKE_DL_LIBS} PkgConfig::DRM PkgConfig::GBM)

add_library(files SHARED
    src/files/files.c
)
config_target(files)

add_library(packages SHARED
    src/packages/packages.c
)
config_target(packages)

add_executable(compositor
    src/main.c
)
config_target(compositor)
target_link_libraries(compositor PRIVATE udev config devices events logger gl vk drm files PkgConfig::EGL)

add_executable(pkg
    src/pkgs.c
)
config_target(pkg)
target_link_libraries(pkg PRIVATE packages)
