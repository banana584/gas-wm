#ifndef _GAS_INCLUDE_RENDERING_VK_DEVICES_H
#define _GAS_INCLUDE_RENDERING_VK_DEVICES_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "loading.h"

#define _GAS_VK_BUFFER_COUNT 2

#define _GAS_VK_DEVICE_FUNC_LIST(X) \
    X(vkEnumeratePhysicalDevices) \
    X(vkGetPhysicalDeviceProperties) \
    X(vkGetPhysicalDeviceQueueFamilyProperties) \
    X(vkCreateDevice) \
    X(vkGetDeviceQueue) \
    X(vkDeviceWaitIdle) \
    X(vkQueueWaitIdle) \
    X(vkDestroyDevice) \
    X(vkGetMemoryFdPropertiesKHR)

#define _GAS_VK_IMAGE_IMPORT_FUNC_LIST(X) \
    X(vkCreateImage) \
    X(vkGetPhysicalDeviceMemoryProperties) \
    X(vkAllocateMemory) \
    X(vkBindImageMemory) \
    X(vkCreateImageView) \
    X(vkDestroyImageView) \
    X(vkDestroyImage) \
    X(vkFreeMemory)

#define X(name) PFN_##name name;

/**
 * @struct gas_vk_device_funcs
 * @brief Every function used to create a device.
*/
typedef struct gas_vk_device_funcs {
    _GAS_VK_DEVICE_FUNC_LIST(X)
} gas_vk_device_funcs;

/**
 * @struct gas_vk_image_import_funcs
 * @brief Evert function used to import an image into a device.
*/
typedef struct gas_vk_image_import_funcs {
    _GAS_VK_IMAGE_IMPORT_FUNC_LIST(X)
} gas_vk_image_import_funcs;

#undef X

/**
 * @brief Loads every function required for creating/destroying a device.
 *
 * @param[in] ctx The vulkan context to load functions with.
 *
 * @return The loaded functions.
*/
gas_vk_device_funcs gas_vk_discover_device_funcs(gas_vk_context* ctx);

/**
 * @struct gas_vk_render_buffer
 * @brief Represents a GBM buffer that is rendered into.
*/
typedef struct gas_vk_render_buffer {
    /**< The GBM buffer that is rendered into. */
    struct gbm_bo* bo;
    /**< The fd of the drm. */
    int dma_fd;

    /**< Width of the buffer in pixels. */
    uint32_t width;
    /**< Height of the buffer in pixels. */
    uint32_t height;
    /**< Vulkan pixel format. */
    uint32_t format;
    /**< The stride of the buffer in bytes.. */
    uint32_t stride;
    /**< The amount of planes in the buffer. */
    uint32_t plane_count;
    /**< GBM modifiers for buffer. */
    uint64_t modifier;

    /**< An array of offsets for the planes. */
    uint32_t offsets[GBM_MAX_PLANES];
    /**< An array of strides for the planes. */
    uint32_t strides[GBM_MAX_PLANES];
    /**< An array of fds of the planes. */
    int plane_fds[GBM_MAX_PLANES];
} gas_vk_render_buffer;

/**
 * @struct gas_vk_kms_buffer
 * @brief Represents a KMS buffer that can be modeset.
*/
typedef struct gas_vk_kms_buffer {
    /**< GBM render buffer. */
    gas_vk_render_buffer render;
    /**< Framebuffer ID. */
    uint32_t fb_id;
    /**< DRM handle fd. */
    int drm_fd;
} gas_vk_kms_buffer;

/**
 * @struct gas_vk_imported_image
 * @brief Represents an image that is imported into vulkan and rendered into.
*/
typedef struct gas_vk_imported_image {
    /**< Image that is rendered into. */
    VkImage image;
    /**< Memory allocate for the image. */
    VkDeviceMemory memory;
    /**< View of the image. */
    VkImageView view;
} gas_vk_imported_image;

/**
 * @struct gas_vk_kms_display
 * @brief Represents a display set with KMS.
*/
typedef struct gas_vk_kms_display {
    /**< ID of the connector. */
    uint32_t connector_id;
    /**< ID of the CRTC. */
    uint32_t crtc_id;
    /**< DRM mode info. */
    drmModeModeInfo mode;
} gas_vk_kms_display;

/**
 * @struct gas_vk_device
 * @brief Represents a physical and logical device used for all operations.
*/
typedef struct gas_vk_device {
    /**< Functions for creating the device. */
    gas_vk_device_funcs* funcs;
    /**< Functions for importing DRM image. */
    gas_vk_image_import_funcs image_funcs;
    /**< Vulkan instance context. */
    gas_vk_context* ctx;

    /**< Physical vulkan device. */
    VkPhysicalDevice physical;
    /**< Logical vulkan device. */
    VkDevice logical;
    /**< Vulkan graphics queue. */
    VkQueue graphics_queue;
    /**< Vulkan graphics queue family index. */
    size_t graphics_queue_family_idx;

    /**< Array of render buffers. */
    gas_vk_render_buffer buffers[_GAS_VK_BUFFER_COUNT];
    /**< Array of rendering images. */
    gas_vk_imported_image images[_GAS_VK_BUFFER_COUNT];
    /**< Array of framebuffer IDs. */
    uint32_t fb_ids[_GAS_VK_BUFFER_COUNT];
} gas_vk_device;

/**
 * @brief Creates a device.
 *
 * @param[in] ctx The current Vulkan context.
 * @param[in] funcs The device functions.
 *
 * @return The created device.
*/
gas_vk_device gas_vk_create_device(gas_vk_context* ctx, gas_vk_device_funcs* funcs);

/**
 * @brief Waits until a device is idle.
 *
 * @param[in] The device to wait for.
*/
void gas_vk_idle_device(gas_vk_device* device);

/**
 * @brief Waits until a device queue is idle.
 *
 * @param[in] device The device whose queue to wait for.
*/
void gas_vk_idle_queue(gas_vk_device* device);

/**
 * @brief Deletes a device.
 *
 * @param[in] device The device to delete.
*/
void gas_vk_delete_device(gas_vk_device* device);

#endif
