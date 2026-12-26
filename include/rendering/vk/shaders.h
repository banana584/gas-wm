#ifndef _GAS_INCLUDE_RENDERING_VK_SHADERS_H
#define _GAS_INCLUDE_RENDERING_VK_SHADERS_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "loading.h"
#include "devices.h"

#define _GAS_VK_SHADER_FUNC_LIST(X) \
    X(vkCreateShaderModule) \
    X(vkDestroyShaderModule)

/**
 * @struct gas_vk_shader_funcs
 * @brief Every function required for shaders.
*/
typedef struct gas_vk_shader_funcs {
    #define X(name) PFN_##name name;
    _GAS_VK_SHADER_FUNC_LIST(X)
    #undef X
} gas_vk_shader_funcs;

/**
 * @brief Discovers every function for shaders.
 * 
 * @param[in] device The device used to load functions.
 * @return The loaded shader functions.
*/
gas_vk_shader_funcs gas_vk_discover_shader_funcs(gas_vk_device* device);

typedef enum gas_vk_shader_type {
    GAS_VK_VERT_SHADER,
    GAS_VK_FRAG_SHADER,
    GAS_VK_COMP_SHADER
} gas_vk_shader_type;

/**
 * @struct gas_vk_shader
 * @brief Represents a shader loaded from a file.
*/
typedef struct gas_vk_shader {
    /**< The functions used for the shader. */
    gas_vk_shader_funcs* funcs;
    /**< The device used to create/destroy the shader. */
    gas_vk_device* device;

    gas_vk_shader_type type;

    /**< The name of the file where the shader was loaded from. */
    const char* filename;
    /**< The Vulkan shader module. */
    VkShaderModule shader;
} gas_vk_shader;

/**
 * @brief Loads a shader from a file.
 *
 * @param[in] device The device used to load the shader.
 * @param[in] filename The file to load the shader from.
 * @param[in] funcs The loaded functions to use.
 * @return The loaded shader.
*/
gas_vk_shader gas_vk_load_shader(gas_vk_device* device, const char* filename, gas_vk_shader_type type, gas_vk_shader_funcs* funcs);

/**
 * @brief Deletes a shader.
 * 
 * @param[in] shader The shader to delete.
*/
void gas_vk_delete_shader(gas_vk_shader* shader);

#endif
