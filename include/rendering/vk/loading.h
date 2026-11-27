#ifndef _GAS_INCLUDE_RENDERING_VK_LOADING_H
#define _GAS_INCLUDE_RENDERING_VK_LOADING_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <dlfcn.h>
#include <fcntl.h>
#include <errno.h>
#include <xf86drm.h>
#include <xf86drmMode.h>
#include <drm/drm_fourcc.h>
#include <gbm.h>
#include <vulkan/vulkan.h>

/**
 * @struct gas_vk_context
 * @brief Represents a Vulkan context.
*/
typedef struct gas_vk_context {
    /**< File descriptor of DRM device. */
    int fd;
    /**< GBM device. */
    struct gbm_device* gbm;
    /**< Vulkan .so library. */
    void* lib;

    /**< Vulkan vkGetInstanceProcAddr function. */
    PFN_vkGetInstanceProcAddr getInstanceProcAddr;
    /**< Vulkan vkGetDeviceProcAddr function. */
    PFN_vkGetDeviceProcAddr getDeviceProcAddr;
    /**< Vulkan vkCreateInstance function. */
    PFN_vkCreateInstance createInstance;
    /**< Vulkan vkDestroyInstance function. */
    PFN_vkDestroyInstance destroyInstance;
    /**< Vulkan instance. */
    VkInstance instance;
} gas_vk_context;

/**
 * @brief Creates a Vulkan context.
 *
 * @param[in] path The path to the DRM device.
 *
 * @return The created Vulkan context.
*/
gas_vk_context gas_vk_create_context(const char* path);

/**
 * @brief Deletes a Vulkan context.
 *
 * @param[in] ctx The context to delete.
*/
void gas_vk_delete_context(gas_vk_context* ctx);

#endif
