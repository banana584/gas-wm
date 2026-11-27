#ifndef _GAS_INCLUDE_RENDERING_VK_COMMAND_BUFFERS_H
#define _GAS_INCLUDE_RENDERING_VK_COMMAND_BUFFERS_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "loading.h"
#include "devices.h"

#define _GAS_VK_CMD_POOL_FUNC_LIST(X) \
    X(vkCreateCommandPool) \
    X(vkDestroyCommandPool) \
    X(vkResetCommandPool)

#define _GAS_VK_CMD_BUFFER_FUNC_LIST(X) \
    X(vkAllocateCommandBuffers) \
    X(vkBeginCommandBuffer) \
    X(vkEndCommandBuffer) \
    X(vkQueueSubmit) \
    X(vkQueueWaitIdle) \
    X(vkResetCommandBuffer) \
    X(vkFreeCommandBuffers)

#define X(name) PFN_##name name;

/**
 * @struct gas_vk_cmd_pool_funcs
 * @brief Every function required for command pools.
*/
typedef struct gas_vk_cmd_pool_funcs {
    _GAS_VK_CMD_POOL_FUNC_LIST(X)
} gas_vk_cmd_pool_funcs;

/**
 * @struct gas_vk_cmd_buffer_funcs
 * @brief Every function required for command buffers.
*/
typedef struct gas_vk_cmd_buffer_funcs {
    _GAS_VK_CMD_BUFFER_FUNC_LIST(X)
} gas_vk_cmd_buffer_funcs;

#undef X

/**
 * @brief Loads every function required for command pools.
 *
 * @param[in] device The device used to load functions.
 * 
 * @return The loaded command pool functions.
*/
gas_vk_cmd_pool_funcs gas_vk_discover_cmd_pool_funcs(gas_vk_device* device);

/**
 * @brief Loads every function required for command buffers.
 *
 * @param[in] device The device used to load functions.
 *
 * @return The loaded command buffer functions.
*/
gas_vk_cmd_buffer_funcs gas_vk_discover_cmd_buffer_funcs(gas_vk_device* device);

/**
 * @struct gas_vk_cmd_pool
 * @brief A command pool used to create command buffers.
*/
typedef struct gas_vk_cmd_pool {
    /**< Functions used for the command pool. */
    gas_vk_cmd_pool_funcs* funcs;
    /**< Device used to create/destroy the command pool. */
    gas_vk_device* device;

    /**< Vulkan command pool. */
    VkCommandPool pool;
} gas_vk_cmd_pool;

/**
 * @brief Creates a command pool.
 *
 * @param[in] device The device used to create the command pool.
 * @param[in] funcs The loaded functions for the command pool.
 *
 * @return The created command pool.
*/
gas_vk_cmd_pool gas_vk_create_cmd_pool(gas_vk_device* device, gas_vk_cmd_pool_funcs* funcs);

/**
 * @brief Deletes a command pool.
 *
 * @param[in] pool The pool to delete.
*/
void gas_vk_delete_cmd_pool(gas_vk_cmd_pool* pool);

/**
 * @brief Resets all the command buffers from a command pool. Command buffers are still allocated, just with no commands recorded.
 *
 * @param[in] pool The command pool to reset.
*/
void gas_vk_reset_cmd_pool(gas_vk_cmd_pool* pool);

/**
 * @struct gas_vk_cmd_buffer
 * @brief A command buffer that can be used to execute commands on the GPU.
*/
typedef struct gas_vk_cmd_buffer {
    /**< Functions to be used for the command buffer. */
    gas_vk_cmd_buffer_funcs* funcs;
    /**< Device used to create/destroy the command buffer. */
    gas_vk_device* device;
    /**< Command pool used to allocate the command buffer. */
    gas_vk_cmd_pool* pool;

    /**< Vulkan command buffer. */
    VkCommandBuffer buffer;
} gas_vk_cmd_buffer;

/**
 * @brief Creates a command buffer.
 *
 * @param[in] device The device used to create the command buffer.
 * @param[in] pool The command pool used to allocate the command buffer.
 * @param[in] funcs The loaded functions for the command buffer.
 *
 * @return The created command buffer.
*/
gas_vk_cmd_buffer gas_vk_create_cmd_buffer(gas_vk_device* device, gas_vk_cmd_pool* pool, gas_vk_cmd_buffer_funcs* funcs);

/**
 * @brief Deletes a command buffer.
 *
 * @param[in] buffer The command buffer to delete.
*/
void gas_vk_delete_cmd_buffer(gas_vk_cmd_buffer* buffer);

/**
 * @brief Begins recording commands into a command buffer.
 *
 * @param[in] buffer The command buffer to record into.
*/
void gas_vk_begin_cmd_buffer(gas_vk_cmd_buffer* buffer);

/**
 * @brief Ends a recording for a command buffer.
 *
 * @param[in] buffer The command buffer to end recording into.
*/
void gas_vk_end_cmd_buffer(gas_vk_cmd_buffer* buffer);

/**
 * @brief Submits a command buffer for GPU execution.
 *
 * @param[in] buffer The command buffer to execute.
*/
void gas_vk_submit_cmd_buffer(gas_vk_cmd_buffer* buffer);

/**
 * @brief Resets all recorded commands from a command buffer.
 *
 * @param[in] buffer The command buffer to reset.
*/
void gas_vk_reset_cmd_buffer(gas_vk_cmd_buffer* buffer);

#endif
