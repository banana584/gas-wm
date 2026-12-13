#include "../../../include/rendering/vk/devices.h"

static int import_gbm_image(VkPhysicalDevice physical, VkDevice device, PFN_vkGetMemoryFdPropertiesKHR get_fd_properties, gas_drm_buffer* drm, size_t idx, gas_vk_imported_image* out, gas_vk_image_import_funcs* funcs) {
    memset(out, 0, sizeof(gas_vk_imported_image));
    out->layout = VK_IMAGE_LAYOUT_UNDEFINED;
    
    uint32_t stride = gbm_bo_get_stride(drm->bos[idx]);
    uint32_t offset = gbm_bo_get_offset(drm->bos[idx], 0);
    uint64_t modifier = gbm_bo_get_modifier(drm->bos[idx]);

    int fd = gbm_bo_get_fd(drm->bos[idx]);

    VkSubresourceLayout plane_layout = {
	.offset = offset,
	.size = 0,
	.rowPitch = stride,
	.arrayPitch = 0,
	.depthPitch = 0
    };

    VkImageDrmFormatModifierExplicitCreateInfoEXT modifier_info = {
	.sType = VK_STRUCTURE_TYPE_IMAGE_DRM_FORMAT_MODIFIER_EXPLICIT_CREATE_INFO_EXT,
	.drmFormatModifier = modifier,
	.drmFormatModifierPlaneCount = 1,
	.pPlaneLayouts = &plane_layout
    };

    VkExternalMemoryImageCreateInfo external_info = {
	.sType = VK_STRUCTURE_TYPE_EXTERNAL_MEMORY_IMAGE_CREATE_INFO,
	.pNext = &modifier_info,
	.handleTypes = VK_EXTERNAL_MEMORY_HANDLE_TYPE_DMA_BUF_BIT_EXT
    };

    VkImageCreateInfo image_info = {
	.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO,
	.pNext = &external_info,
	.imageType = VK_IMAGE_TYPE_2D,
	.format = VK_FORMAT_B8G8R8A8_UNORM,
	.extent = {
	    .width = drm->mode.hdisplay,
	    .height = drm->mode.vdisplay,
	    .depth = 1
	},
	.mipLevels = 1,
	.arrayLayers = 1,
	.samples = VK_SAMPLE_COUNT_1_BIT,
	.tiling = VK_IMAGE_TILING_DRM_FORMAT_MODIFIER_EXT,
	.usage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT,
	.sharingMode = VK_SHARING_MODE_EXCLUSIVE,
	.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED
    };

    funcs->vkCreateImage(device, &image_info, NULL, &out->image);

    VkMemoryRequirements mem_req;
    funcs->vkGetImageMemoryRequirements(device, out->image, &mem_req);

    VkMemoryFdPropertiesKHR fd_props = {
	.sType = VK_STRUCTURE_TYPE_MEMORY_FD_PROPERTIES_KHR
    };

    get_fd_properties(device, VK_EXTERNAL_MEMORY_HANDLE_TYPE_DMA_BUF_BIT_EXT, fd, &fd_props);

    uint32_t type_bits = mem_req.memoryTypeBits & fd_props.memoryTypeBits;
    uint32_t memory_type_idx = 0;

    VkPhysicalDeviceMemoryProperties physical_mem_props;
    funcs->vkGetPhysicalDeviceMemoryProperties(physical, &physical_mem_props);

    for (uint32_t i = 0; i < physical_mem_props.memoryTypeCount; i++) {
	if (type_bits & (1u << i)) {
	    memory_type_idx = i;
	    break;
	}
    }

    VkImportMemoryFdInfoKHR import_info = {
	.sType = VK_STRUCTURE_TYPE_IMPORT_MEMORY_FD_INFO_KHR,
	.handleType = VK_EXTERNAL_MEMORY_HANDLE_TYPE_DMA_BUF_BIT_EXT,
	.fd = fd
    };

    VkMemoryDedicatedAllocateInfo dedicated_info = {
	.sType = VK_STRUCTURE_TYPE_MEMORY_DEDICATED_ALLOCATE_INFO,
	.pNext = &import_info,
	.image = out->image
    };

    VkMemoryAllocateInfo alloc_info = {
	.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO,
	.pNext = &dedicated_info,
	.allocationSize = mem_req.size,
	.memoryTypeIndex = memory_type_idx
    };

    funcs->vkAllocateMemory(device, &alloc_info, NULL, &out->memory);

    funcs->vkBindImageMemory(device, out->image, out->memory, 0);

    VkImageViewCreateInfo view_info = {
	.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO,
	.image = out->image,
	.viewType = VK_IMAGE_VIEW_TYPE_2D,
	.format = VK_FORMAT_B8G8R8A8_UNORM,
	.subresourceRange = {
	    .aspectMask = VK_IMAGE_ASPECT_COLOR_BIT,
	    .baseMipLevel = 0,
	    .levelCount = 1,
	    .baseArrayLayer = 0,
	    .layerCount = 1
	}
    };

    funcs->vkCreateImageView(device, &view_info, NULL, &out->view);

    return 0;
}

#define X(name) funcs.name = (PFN_##name)ctx->getInstanceProcAddr(ctx->instance, #name);

gas_vk_device_funcs gas_vk_discover_device_funcs(gas_vk_context* ctx) {
    gas_vk_device_funcs funcs = {0};

    _GAS_VK_DEVICE_FUNC_LIST(X)

    return funcs;
}

#undef X
#define X(name) do { \
    if (strcmp(#name, "vkGetPhysicalDeviceMemoryProperties") == 0) { \
	funcs.name = (PFN_##name)device->ctx->getInstanceProcAddr(device->ctx->instance, #name); \
    } else { \
	funcs.name = (PFN_##name)device->ctx->getDeviceProcAddr(device->logical, #name); \
    } \
} while (0);

gas_vk_image_import_funcs gas_vk_discover_image_import_funcs(gas_vk_device* device) {
    gas_vk_image_import_funcs funcs = {0};
    (void)device;

    _GAS_VK_IMAGE_IMPORT_FUNC_LIST(X)

    return funcs;
}

#undef X

gas_vk_device gas_vk_create_device(gas_vk_context* ctx, gas_vk_device_funcs* funcs) {
    gas_vk_device device = { .funcs = funcs, .ctx = ctx };

    uint32_t device_count = 0;
    funcs->vkEnumeratePhysicalDevices(ctx->instance, &device_count, NULL);

    VkPhysicalDevice* physical = (VkPhysicalDevice*)malloc(sizeof(VkPhysicalDevice) * device_count);
    funcs->vkEnumeratePhysicalDevices(ctx->instance, &device_count, physical);

    VkPhysicalDevice selected = VK_NULL_HANDLE;

    for (uint32_t i = 0; i < device_count; i++) {
        VkPhysicalDeviceProperties properties;
        funcs->vkGetPhysicalDeviceProperties(physical[i], &properties);

        if (selected == VK_NULL_HANDLE && properties.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU) {
            selected = physical[i];
        }
    }
    if (selected == VK_NULL_HANDLE) {
        selected = physical[0];
    }

    free(physical);

    uint32_t queue_family_count = 0;
    funcs->vkGetPhysicalDeviceQueueFamilyProperties(selected, &queue_family_count, NULL);

    VkQueueFamilyProperties* families = (VkQueueFamilyProperties*)malloc(sizeof(VkQueueFamilyProperties) * queue_family_count);
    funcs->vkGetPhysicalDeviceQueueFamilyProperties(selected, &queue_family_count, families);

    uint32_t queue_family = 0;
    for (uint32_t i = 0; i < queue_family_count; i++) {
        if (families[i].queueCount > 0 && families[i].queueFlags & VK_QUEUE_GRAPHICS_BIT) {
            queue_family = i;
            break;
        }
    }

    device.graphics_queue_family_idx = queue_family;

    free(families);

    float priority = 1.0f;

    VkDeviceQueueCreateInfo queue_info = {
        .sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO,
        .queueFamilyIndex = queue_family,
        .queueCount = 1,
        .pQueuePriorities = &priority
    };

    VkPhysicalDeviceFeatures features = {0};

    const char* extensions[] = {
        VK_KHR_EXTERNAL_MEMORY_FD_EXTENSION_NAME,
        VK_EXT_EXTERNAL_MEMORY_DMA_BUF_EXTENSION_NAME,
        VK_EXT_IMAGE_DRM_FORMAT_MODIFIER_EXTENSION_NAME,
    };

    const uint32_t extension_count = sizeof(extensions) / sizeof(extensions[0]);

    VkDeviceCreateInfo device_info = {
        .sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO,
        .queueCreateInfoCount = 1,
        .pQueueCreateInfos = &queue_info,
        .pEnabledFeatures = &features,
        .enabledExtensionCount = extension_count,
        .ppEnabledExtensionNames = extensions,
    };

    VkDevice logical = VK_NULL_HANDLE;

    funcs->vkCreateDevice(selected, &device_info, NULL, &logical);

    VkQueue queue = VK_NULL_HANDLE;

    funcs->vkGetDeviceQueue(logical, queue_family, 0, &queue);

    device.physical = selected;
    device.logical = logical;
    device.graphics_queue = queue;

    device.image_funcs = gas_vk_discover_image_import_funcs(&device);

    device.num_images = _GAS_DRM_BUFFERS;
    device.images = (gas_vk_imported_image*)malloc(sizeof(gas_vk_imported_image) * device.num_images);
    for (size_t i = 0; i < device.num_images; i++) {
	import_gbm_image(selected, logical, funcs->vkGetMemoryFdPropertiesKHR, device.ctx->drm, i, &device.images[i], &device.image_funcs);
    }

    VkFenceCreateInfo fence_info = {
	.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO,
	.flags = 0
    };

    device.image_funcs.vkCreateFence(device.logical, &fence_info, NULL, &device.fence);

    return device;
}

void gas_vk_swap_buffers(gas_vk_device* device) {
    device->image_funcs.vkWaitForFences(device->logical, 1, &device->fence, VK_TRUE, UINT64_MAX);
    
    gas_drm_dirty_buffer(device->ctx->drm);

    device->image_funcs.vkResetFences(device->logical, 1, &device->fence);
}

void gas_vk_idle_device(gas_vk_device* device) {
    device->funcs->vkDeviceWaitIdle(device->logical);
}

void gas_vk_idle_queue(gas_vk_device* device) {
    device->funcs->vkQueueWaitIdle(device->graphics_queue);
}

void gas_vk_delete_device(gas_vk_device* device) {
    for (size_t i = 0; i < device->num_images; i++) {
	if (device->images[i].view) device->image_funcs.vkDestroyImageView(device->logical, device->images[i].view, NULL);
	if (device->images[i].image) device->image_funcs.vkDestroyImage(device->logical, device->images[i].image, NULL);
	if (device->images[i].memory) device->image_funcs.vkFreeMemory(device->logical, device->images[i].memory, NULL);
    }
    free(device->images);

    device->image_funcs.vkDestroyFence(device->logical, device->fence, NULL);

    device->funcs->vkDestroyDevice(device->logical, NULL);
}
