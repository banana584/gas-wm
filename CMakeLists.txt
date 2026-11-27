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

function(config_target target)
    target_include_directories(${target} PRIVATE include)
    target_compile_features(${target} PRIVATE c_std_11)
    set_target_properties(${target} PROPERTIES C_STANDARD 11 C_STANDARD_REQUIRED ON C_EXTENSIONS OFF)
    target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic -Werror)
endfunction()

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

add_library(gl SHARED
    src/rendering/gl/shaders.c
    src/rendering/gl/programs.c
    src/rendering/gl/buffers.c
    src/rendering/gl/vertex_arrays.c
    src/rendering/gl/textures.c
    src/rendering/gl/loading.c
    src/rendering/gl/drawing.c
)
config_target(config)
target_link_libraries(gl PRIVATE data_structures PkgConfig::EGL)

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
config_target(config)
target_link_libraries(vk PRIVATE ${CMAKE_DL_LIBS})

add_executable(compositor
    src/main.c
)
config_target(compositor)
target_link_libraries(compositor PRIVATE udev config devices events logger)
