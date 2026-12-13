#ifndef _GAS_INCLUDE_RENDERING_VK_BUFFERS_H
#define _GAS_INCLUDE_RENDERING_VK_BUFFERS_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "loading.h"
#include "devices.h"
#include "bindings.h"

#define _GAS_VK_BUFFER_FUNC_LIST(X) \
    X(vkGetPhysicalDeviceMemoryProperties) \
    X(vkGetBufferMemoryRequirements) \
    X(vkAllocateMemory) \
    X(vkCreateBuffer) \
    X(vkBindBufferMemory) \
    X(vkDestroyBuffer) \
    X(vkFreeMemory) \
    X(vkUpdateDescriptorSets) \
    X(vkMapMemory) \
    X(vkUnmapMemory)

#define X(name) PFN_##name name;

/**
 * @struct gas_vk_buffer_funcs
 * @brief Every function required for using buffers. 
*/
typedef struct gas_vk_buffer_funcs {
    _GAS_VK_BUFFER_FUNC_LIST(X)
} gas_vk_buffer_funcs;

#undef X

/**
 * @brief Loads every function required for buffers.
 *
 * @param[in] device The device used to load functions.
 *
 * @return The loaded functions.
*/
gas_vk_buffer_funcs gas_vk_discover_buffer_funcs(gas_vk_device* device);

/**
 * @struct gas_vk_buffer
 * @brief Represents any type of buffer (GPU memory).
*/
typedef struct gas_vk_buffer {
    /**< Device used to create/destroy the buffer. */
    gas_vk_device* device;
    /**< Functions used for the buffer. */
    gas_vk_buffer_funcs* funcs;

    /**< The size in bytes allocated. */
    size_t size;
    /**< The type of buffer created. */
    VkDescriptorType type;

    /**< Vulkan buffer ID. */
    VkBuffer buffer;
    /**< Vulkan GPU memory for buffer. */
    VkDeviceMemory memory;
} gas_vk_buffer;

/**
 * @brief Creates a buffer (GPU memory).
 *
 * @param[in] device The device used to create the buffer.
 * @param[in] size The size (in bytes) to allocate.
 * @param[in] flags The vulkan usage flags.
 * @param[in] type The type of buffer, only needed if the buffer will be binded in a shader (such as binding a UBO or SSBO).
 * @param[in] properties The vulkan memory properties.
 * @param[in] funcs The loaded buffer functions to use.
 *
 * @return The created buffer.
*/
gas_vk_buffer gas_vk_create_buffer(gas_vk_device* device, size_t size, VkBufferUsageFlags flags, VkMemoryPropertyFlags properties, VkDescriptorType type, gas_vk_buffer_funcs* funcs);

/**
 * @brief Deletes a buffer.
 *
 * @param[in] buffer The buffer to delete.
*/
void gas_vk_delete_buffer(gas_vk_buffer* buffer);

/**
 * @brief Binds a buffer so it can be used in shaders.
 *
 * @param[in] buffer The buffer to bind.
 * @param[in] binding The binding point to use for the buffer.
*/
void gas_vk_bind_buffer(gas_vk_buffer* buffer, gas_vk_binding* binding);

/**
 * @brief Maps a GPU buffer into usable memory.
 *
 * @param[in] buffer The buffer to map.
 * @param[in] off The offset in bytes to start mapping.
 * @param[in] size How many bytes to map.
 *
 * @return The mapped pointer that can be read or written to.
*/
void* gas_vk_map_buffer(gas_vk_buffer* buffer, size_t off, size_t size);

/**
 * @brief Unmaps a buffer when you are finished using it.
 *
 * @param[in] buffer The buffer to unmap.
*/
void gas_vk_unmap_buffer(gas_vk_buffer* buffer);

#endif
