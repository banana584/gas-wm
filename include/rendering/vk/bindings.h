#ifndef _GAS_INCLUDE_RENDERING_VK_BINDINGS_H
#define _GAS_INCLUDE_RENDERING_VK_BINDINGS_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "loading.h"
#include "devices.h"
#include "pipelines.h"
#include "command_buffers.h"

#define _GAS_VK_BINDING_FUNC_LIST(X) \
    X(vkAllocateDescriptorSets) \
    X(vkFreeDescriptorSets) \
    X(vkCreateDescriptorSetLayout) \
    X(vkCmdBindDescriptorSets) \
    X(vkDestroyDescriptorSetLayout)

#define _GAS_VK_BINDING_POOL_FUNC_LIST(X) \
    X(vkCreateDescriptorPool) \
    X(vkDestroyDescriptorPool)

#define X(name) PFN_##name name;

/**
 * @struct gas_vk_binding_funcs
 * @brief Every function required for using bindings.
 *
 * @see gas_vk_discover_binding_funcs
*/
typedef struct gas_vk_binding_funcs {
    _GAS_VK_BINDING_FUNC_LIST(X)
} gas_vk_binding_funcs;

/**
 * @struct gas_vk_binding_pool_funcs
 * @brief Every function required for using binding pools.
 *
 * @see gas_vk_discover_binding_pool_funcs
*/
typedef struct gas_vk_binding_pool_funcs {
    _GAS_VK_BINDING_POOL_FUNC_LIST(X)
} gas_vk_binding_pool_funcs;

#undef X

/**
 * @brief Finds every vulkan function required for bindings.
 *
 * @param[in] device The device used to load functions.
 * @return Every function loaded for bindings.
*/
gas_vk_binding_funcs gas_vk_discover_binding_funcs(gas_vk_device* device);

/**
 * @brief Finds every vulkan function required for binding pools.
 *
 * @param[in] device The device used to load functions.
 * @return Every function loaded for binding pools.
*/
gas_vk_binding_pool_funcs gas_vk_discover_binding_pool_funcs(gas_vk_device* device);

/**
 * @brief Creates a layout for shader input to be used in bindings.
 *
 * @param[in] device The device used to create the layout.
 * @param[in] binding_count The amount of bindings in the layout.
 * @param[in] bindings An array of size binding_count that specifies the binding numbers.
 * @param[in] types An array of size binding_count that specifies the type of each binding.
 * @param[in] descriptor_counts An array of size binding_count that specifies how many descriptors there are for each binding.
 * @param[in] stage The shader stage the layout is being used for.
 * @param[in] funcs The loaded binding funcs to be used.
 *
 * @return The descriptor set layout created by vulkan
*/
VkDescriptorSetLayout gas_vk_create_binding_layout(gas_vk_device* device, size_t binding_count, uint32_t* bindings, VkDescriptorType* types, uint32_t* descriptor_counts, VkShaderStageFlags stage, gas_vk_binding_funcs* funcs);

/**
 * @brief Deletes a layout for bindings.
 *
 * @param[in] device The device used for deleting the layout. Must be the same as the device used to create the layout.
 * @param[in] layout The layout to delete.
 * @param[in] funcs The loaded binding funcs to be used.
*/
void gas_vk_delete_binding_layout(gas_vk_device* device, VkDescriptorSetLayout layout, gas_vk_binding_funcs* funcs);

/**
 * @struct gas_vk_binding_pool
 * @brief A pool that is used to create bindings.
*/
typedef struct gas_vk_binding_pool {
    /**< The device used to create/destroy the pool. */
    gas_vk_device* device;
    /**< The functions used in the pool. */
    gas_vk_binding_pool_funcs* funcs;

    /**< Vulkan representation of the pool. */
    VkDescriptorPool pool;
} gas_vk_binding_pool;

/**
 * @brief Creates a pool used to create bindings.
 *
 * @param[in] device The device to create the pool with.
 * @param[in] count The amount of sizes specified.
 * @param[in] sizes An array of size count specifying the amount of each type of descriptor to be allocated.
 * @param[in] max_bindings The max amount of bindings that can be created with this pool.
 * @param[in] funcs The loaded binding pool funcs to be used.
 * 
 * @return The created pool.
*/
gas_vk_binding_pool gas_vk_create_binding_pool(gas_vk_device* device, size_t count, VkDescriptorPoolSize* sizes, size_t max_bindings, gas_vk_binding_pool_funcs* funcs);

/**
 * @brief Deletes a binding pool.
 *
 * @param[in] pool The pool to delete.
*/
void gas_vk_delete_binding_pool(gas_vk_binding_pool* pool);

/**
 * @struct gas_vk_binding
 * @brief Represents a binding for shaders.
 *
 * Can be used on items such as buffers or textures, so that they can be used in shaders.
*/
typedef struct gas_vk_binding {
    /**< The device used to create/destroy the binding. */
    gas_vk_device* device;
    /**< The functions used in the binding. */
    gas_vk_binding_funcs* funcs;
    /**< The pool used to create the binding. */
    gas_vk_binding_pool* pool;

    /**< The descriptor allocated by vulkan. */
    VkDescriptorSet descriptor;
    uint32_t binding;
} gas_vk_binding;

/**
 * @brief Creates a binding to be used with objects and shaders.
 *
 * @param[in] device The device used to create/destroy the binding.
 * @param[in] layout The layout describing shader input.
 * @param[in] pool The pool used to allocate the binding.
 * @param[in] funcs The loaded binding funcs to be used.
 *
 * @return The created binding.
*/
gas_vk_binding gas_vk_create_binding(gas_vk_device* device, uint32_t point, VkDescriptorSetLayout layout, gas_vk_binding_pool* pool, gas_vk_binding_funcs* funcs);

void gas_vk_bind_binding(gas_vk_binding* binding, gas_vk_pipeline* pipeline, gas_vk_cmd_buffer* buffer);

/**
 * @brief Deletes a binding.
 *
 * @param[in] The binding to delete.
*/
void gas_vk_delete_binding(gas_vk_binding* binding);

#endif
