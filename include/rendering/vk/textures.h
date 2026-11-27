#ifndef _GAS_INCLUDE_RENDERING_VK_TEXTURES_H
#define _GAS_INCLUDE_RENDERING_VK_TEXTURES_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "loading.h"
#include "devices.h"
#include "buffers.h"
#include "command_buffers.h"
#include "bindings.h"

#define _GAS_VK_SAMPLER_FUNC_LIST(X) \
    X(vkCreateSampler) \
    X(vkDestroySampler)

#define _GAS_VK_TEXTURE_FUNC_LIST(X) \
    X(vkCreateImage) \
    X(vkGetImageMemoryRequirements) \
    X(vkGetPhysicalDeviceMemoryProperties) \
    X(vkAllocateMemory) \
    X(vkBindImageMemory) \
    X(vkCreateImageView) \
    X(vkDestroyImageView) \
    X(vkDestroyImage) \
    X(vkFreeMemory) \
    X(vkUpdateDescriptorSets) \
    X(vkCmdCopyBufferToImage)

#define X(name) PFN_##name name;

/**
 * @struct gas_vk_sampler_funcs
 * @brief Every function required for Vulkan samplers.
*/
typedef struct gas_vk_sampler_funcs {
    _GAS_VK_SAMPLER_FUNC_LIST(X)
} gas_vk_sampler_funcs;

/**
 * @struct gas_vk_texture_funcs
 * @brief Every function required for Vulkan textures.
*/
typedef struct gas_vk_texture_funcs {
    _GAS_VK_TEXTURE_FUNC_LIST(X)
} gas_vk_texture_funcs;

#undef X

/**
 * @brief Discoveres every function for samplers.
 *
 * @param[in] device The device to load functions with.
 * @return The loaded sampler functions.
*/
gas_vk_sampler_funcs gas_vk_discover_sampler_funcs(gas_vk_device* device);

/**
 * @brief Discoveres every function for textures.
 *
 * @param[in] device The device to load functions with.
 * @return The loaded texture functions.
*/
gas_vk_texture_funcs gas_vk_discover_texture_funcs(gas_vk_device* device);

/**
 * @struct gas_vk_sampler
 * @brief Represents a Vulkan sampler, can be shared across shaders.
*/
typedef struct gas_vk_sampler {
    /**< The device to create/destroy the sampler. */
    gas_vk_device* device;
    /**< The loaded sampler functions. */
    gas_vk_sampler_funcs* funcs;

    /**< Vulkan sampler. */
    VkSampler sampler;
} gas_vk_sampler;

/**
 * @brief Creates a sampler.
 *
 * @param[in] device The device to create the sampler with.
 * @param[in] funcs The loaded sampler functions to use.
 * @return The created sampler.
*/
gas_vk_sampler gas_vk_create_sampler(gas_vk_device* device, gas_vk_sampler_funcs* funcs);

/**
 * @brief Deletes a sampler.
 *
 * @param[in] sampler The sampler to delete.
*/
void gas_vk_delete_sampler(gas_vk_sampler* sampler);

/**
 * @struct gas_vk_texture
 * @brief Represents a Vulkan texture.
*/
typedef struct gas_vk_texture {
    /**< The device to create/destroy the texture. */
    gas_vk_device* device;
    /**< The loaded texture functions. */
    gas_vk_texture_funcs* funcs;

    /**< Vulkan image for texture. */
    VkImage image;
    /**< Vulkan memory for texture. */
    VkDeviceMemory memory;
    /**< Vulkan view for texture. */
    VkImageView view;
    /**< Sampler for texture. */
    gas_vk_sampler* sampler;

    /**< Width of texture in pixels. */
    uint32_t width;
    /**< Height of texture in pixels. */
    uint32_t height;
} gas_vk_texture;

/**
 * @brief Creates a texture.
 *
 * @param[in] device The device to create the texture with.
 * @param[in] sampler The sampler to use for the texture.
 * @param[in] width The width for the texture in pixels.
 * @param[in] height The height for the texture in pixels.
 * @param[in] funcs The loaded texture functions to use.
 * @return The created texture.
*/
gas_vk_texture gas_vk_create_texture(gas_vk_device* device, gas_vk_sampler* sampler, uint32_t width, uint32_t height, gas_vk_texture_funcs* funcs);

/**
 * @brief Deletes a texture.
 *
 * @param[in] texture The texture to delete.
*/
void gas_vk_delete_texture(gas_vk_texture* texture);

/**
 * @brief Binds a texture to be read from in a shader.
 *
 * @param[in] texture The texture to bind.
 * @param[in] binding The point to bind the texture at.
*/
void gas_vk_bind_texture_read(gas_vk_texture* texture, gas_vk_binding* binding);

/**
 * @brief Binds a texture to be written to in a shader.
 *
 * @param[in] texture The texture to bind.
 * @param[in] binding The point to bind the texture at.
*/
void gas_vk_bind_texture_write(gas_vk_texture* texture, gas_vk_binding* binding);

/**
 * @brief Updates some of the pixel data in a texture.
 *
 * @param[in] texture The texture to update.
 * @param[in] buffer The command buffer to record into.
 * @param[in] width The width to update.
 * @param[in] height The height to update.
 * @param[in] xoff The x offset to start at.
 * @param[in] yoff The y offset to start at.
 * @param[in] data The data to write into the texture.
 * @param[in] funcs The loaded buffer functions.
*/
void gas_vk_update_subtexture(gas_vk_texture* texture, gas_vk_cmd_buffer* buffer, uint32_t width, uint32_t height, uint32_t xoff, uint32_t yoff, void* data, gas_vk_buffer_funcs* funcs);

#endif
