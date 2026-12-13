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
    X(vkGetImageMemoryRequirements) \
    X(vkAllocateMemory) \
    X(vkBindImageMemory) \
    X(vkCreateImageView) \
    X(vkDestroyImageView) \
    X(vkDestroyImage) \
    X(vkFreeMemory) \
    X(vkCreateFence) \
    X(vkWaitForFences) \
    X(vkResetFences) \
    X(vkDestroyFence)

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
    /**< Layout of image, set when rendering. */
    VkImageLayout layout;
} gas_vk_imported_image;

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

    /**< Fence used to syncronise rendering finishing and displaying to monitor. */
    VkFence fence;

    /**< Amount of images imported. */
    size_t num_images;
    /**< Array of imported images to render into of size num_images. */
    gas_vk_imported_image* images;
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
 * @brief Displays what is rendered onto the monitor.
 *
 * @param[in] device The device to display with.
*/
void gas_vk_swap_buffers(gas_vk_device* device);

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
