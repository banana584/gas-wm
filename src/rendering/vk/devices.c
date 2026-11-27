#include "../../../include/rendering/vk/devices.h"

static void destroy_buffer(gas_vk_render_buffer* buffer) {
    for (uint32_t i = 0; i < GBM_MAX_PLANES; i++) {
        if (buffer->plane_fds[i] >= 0) {
            close(buffer->plane_fds[i]);
        }
    }

    if (buffer->dma_fd >= 0) {
        close(buffer->dma_fd);
    }

    if (buffer->bo) {
        gbm_bo_destroy(buffer->bo);
    }
}

static int init_buffer_fds(gas_vk_render_buffer* buffer) {
    buffer->dma_fd = -1;

    for (uint32_t i = 0; i < GBM_MAX_PLANES; i++) {
        buffer->plane_fds[i] = -1;
    }

    return 0;
}

static int create_buffer(struct gbm_device* gbm, uint32_t width, uint32_t height, gas_vk_render_buffer* out) {
    memset(out, 0, sizeof(gas_vk_render_buffer));
    init_buffer_fds(out);

    out->width = width;
    out->height = height;
    out->format = DRM_FORMAT_XRGB8888;

    if (!gbm_device_is_format_supported(gbm, out->format, GBM_BO_USE_SCANOUT | GBM_BO_USE_RENDERING)) {
        fprintf(stderr, "GBM does not support XRGB8888 with scanout and rendering\n");
        return -1;
    }

    out->bo = gbm_bo_create(gbm, width, height, out->format, GBM_BO_USE_SCANOUT | GBM_BO_USE_RENDERING);
    if (!out->bo) {
        perror("gbm_bo_create");
        return -1;
    }

    out->stride = gbm_bo_get_stride(out->bo);
    out->modifier = gbm_bo_get_modifier(out->bo);
    out->plane_count = (uint32_t)gbm_bo_get_plane_count(out->bo);

    if (out->plane_count == 0 || out->plane_count > GBM_MAX_PLANES) {
        fprintf(stderr, "Unsupported GBM plane count\n");
        destroy_buffer(out);
        return -1;
    }

    out->dma_fd = gbm_bo_get_fd(out->bo);

    if (out->dma_fd < 0) {
        perror("gbm_bo_get_fd");
        destroy_buffer(out);
        return -1;
    }

    for (uint32_t i = 0; i < out->plane_count; i++) {
        out->offsets[i] = gbm_bo_get_offset(out->bo, i);
        out->strides[i] = gbm_bo_get_stride_for_plane(out->bo, i);

        out->plane_fds[i] = gbm_bo_get_fd_for_plane(out->bo, i);

        if (out->plane_fds[i] < 0) {
            perror("gbm_bo_get_fd_for_plane");
            destroy_buffer(out);
            return -1;
        }
    }

    return 0;
}

static int register_kms(int drm_fd, gas_vk_render_buffer* buf, uint32_t* out_fb_id) {
    uint32_t handles[4] = {0};
    uint32_t pitches[4] = {0};
    uint32_t offsets[4] = {0};
    uint64_t modifiers[4] = {0};

    for (uint32_t i = 0; i < buf->plane_count; i++) {
        drmPrimeFDToHandle(drm_fd, buf->plane_fds[i], &handles[i]);

        pitches[i] = buf->strides[i];
        offsets[i] = buf->offsets[i];
        modifiers[i] = buf->modifier;
    }

    uint32_t fb_id = 0;

    if (buf->modifier != DRM_FORMAT_MOD_INVALID) {
        drmModeAddFB2WithModifiers(drm_fd, buf->width, buf->height, buf->format, handles, pitches, offsets, modifiers, &fb_id, DRM_MODE_FB_MODIFIERS);
    } else {
        drmModeAddFB2(drm_fd, buf->width, buf->height, buf->format, handles, pitches, offsets, &fb_id, 0);
    }

    *out_fb_id = fb_id;

    for (uint32_t i = 0; i < buf->plane_count; i++) {
        bool duplicate = false;

        for (uint32_t j = 0; j < buf->plane_count; j++) {
            if (handles[i] == handles[j]) {
                duplicate = true;
                break;
            }

            if (!duplicate) {
                drmCloseBufferHandle(drm_fd, handles[i]);
            }
        }
    }

    return 0;
}

static int unregister_kms(int drm_fd, uint32_t fb_id) {
    drmModeRmFB(drm_fd, fb_id);

    return 0;
}

static int import_gbm_image(VkPhysicalDevice physical, VkDevice device, PFN_vkGetMemoryFdPropertiesKHR get_fd_properties, gas_vk_render_buffer* buf, gas_vk_imported_image* out, gas_vk_image_import_funcs* funcs) {
    memset(out, 0, sizeof(gas_vk_imported_image));

    VkSubresourceLayout layout = {
	.offset = buf->offsets[0],
	.size = 0,
	.rowPitch = buf->strides[0],
	.arrayPitch = 0,
	.depthPitch = 0
    };

    VkExternalMemoryImageCreateInfo external_info = {
	.sType = VK_STRUCTURE_TYPE_EXTERNAL_MEMORY_IMAGE_CREATE_INFO,
	.handleTypes = VK_EXTERNAL_MEMORY_HANDLE_TYPE_DMA_BUF_BIT_EXT
    };

    VkImageDrmFormatModifierExplicitCreateInfoEXT modifier_info = {
	.sType = VK_STRUCTURE_TYPE_IMAGE_DRM_FORMAT_MODIFIER_EXPLICIT_CREATE_INFO_EXT,
	.pNext = &external_info,
	.drmFormatModifier = buf->modifier,
	.drmFormatModifierPlaneCount = 1,
	.pPlaneLayouts = &layout
    };

    VkImageCreateInfo image_info = {
	.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO,
	.pNext = &modifier_info,
	.imageType = VK_IMAGE_TYPE_2D,
	.format = VK_FORMAT_B8G8R8A8_UNORM,
	.extent = { buf->width, buf->height },
	.mipLevels = 1,
	.arrayLayers = 1,
	.samples = VK_SAMPLE_COUNT_1_BIT,
	.tiling = VK_IMAGE_TILING_DRM_FORMAT_MODIFIER_EXT,
	.usage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT,
	.sharingMode = VK_SHARING_MODE_EXCLUSIVE,
	.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED
    };

    funcs->vkCreateImage(device, &image_info, NULL, &out->image);

    VkMemoryRequirements req;
    vkGetImageMemoryRequirements(device, out->image, &req);

    VkMemoryFdPropertiesKHR fd_props = {
	.sType = VK_STRUCTURE_TYPE_MEMORY_FD_PROPERTIES_KHR
    };

    get_fd_properties(device, VK_EXTERNAL_MEMORY_HANDLE_TYPE_DMA_BUF_BIT_EXT, buf->plane_fds[0], &fd_props);

    uint32_t type_bits = req.memoryTypeBits & fd_props.memoryTypeBits;

    VkPhysicalDeviceMemoryProperties mem_props;
    funcs->vkGetPhysicalDeviceMemoryProperties(physical, &mem_props);

    uint32_t memory_type = UINT32_MAX;

    for (uint32_t i = 0; i < mem_props.memoryTypeCount; i++) {
	if ((type_bits & (1U << i)) != 0) {
	    memory_type = i;
	    break;
	}
    }

    VkMemoryDedicatedAllocateInfo dedicated = {
	.sType = VK_STRUCTURE_TYPE_MEMORY_DEDICATED_ALLOCATE_INFO,
	.image = out->image
    };

    VkImportMemoryFdInfoKHR import_info = {
	.sType = VK_STRUCTURE_TYPE_IMPORT_MEMORY_FD_INFO_KHR,
	.pNext = &dedicated,
	.handleType = VK_EXTERNAL_MEMORY_HANDLE_TYPE_DMA_BUF_BIT_EXT,
	.fd = buf->plane_fds[0]
    };

    VkMemoryAllocateInfo alloc_info = {
	.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO,
	.pNext = &import_info,
	.allocationSize = req.size,
	.memoryTypeIndex = memory_type
    };

    funcs->vkAllocateMemory(device, &alloc_info, NULL, &out->memory);

    buf->plane_fds[0] = -1;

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

static int find_display(int fd, gas_vk_kms_display* out) {
    drmModeRes* res = drmModeGetResources(fd);

    bool found = false;

    for (int i = 0; i < res->count_connectors && !found; i++) {
	drmModeConnector* conn = drmModeGetConnector(fd, res->connectors[i]);

	if (!conn) continue;

	if (conn->connection != DRM_MODE_CONNECTED || conn->count_modes == 0) {
	    drmModeFreeConnector(conn);
	    continue;
	}

	int mode_index = 0;

	for (int m = 0; m < conn->count_modes; m++) {
	    if (conn->modes[m].type & DRM_MODE_TYPE_PREFERRED) {
		mode_index = m;
		break;
	    }
	}

	for (int e = 0; e < conn->count_encoders; e++) {
	    drmModeEncoder* enc = drmModeGetEncoder(fd, conn->encoders[e]);

	    if (!enc) continue;

	    for (int c = 0; c < res->count_crtcs; c++) {
		if (!(enc->possible_crtcs & (1U << c))) continue;

		out->connector_id = conn->connector_id;
		out->crtc_id = res->crtcs[c];
		out->mode = conn->modes[mode_index];
		found = true;
		break;
	    }

	    drmModeFreeEncoder(enc);
	}

	drmModeFreeConnector(conn);
    }

    drmModeFreeResources(res);

    return true - found;
}

#define X(name) funcs.name = (PFN_##name)ctx->getInstanceProcAddr(ctx->instance, #name);

gas_vk_device_funcs gas_vk_discover_device_funcs(gas_vk_context* ctx) {
    gas_vk_device_funcs funcs = {0};

    _GAS_VK_DEVICE_FUNC_LIST(X)

    return funcs;
}

#undef X
#define X(name) funcs.name = (PFN_##name)device->ctx->getDeviceProcAddr(device->logical, #name);

gas_vk_image_import_funcs gas_vk_discover_image_import_funcs(gas_vk_device* device) {
    gas_vk_image_import_funcs funcs = {0};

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

    VkResult result = funcs->vkCreateDevice(selected, &device_info, NULL, &logical);

    VkQueue queue = VK_NULL_HANDLE;

    funcs->vkGetDeviceQueue(logical, queue_family, 0, &queue);

    device.physical = selected;
    device.logical = logical;
    device.graphics_queue = queue;

    device.image_funcs = gas_vk_discover_image_import_funcs(&device);

    gas_vk_kms_display display = {0};
    find_display(ctx->fd, &display);

    for (int i = 0; i < _GAS_VK_BUFFER_COUNT; i++) {
	create_buffer(ctx->gbm, display.mode.hdisplay, display.mode.vdisplay, &device.buffers[i]);

	register_kms(ctx->fd, &device.buffers[i], &device.fb_ids[i]);

	import_gbm_image(selected, logical, funcs->vkGetMemoryFdPropertiesKHR, &device.buffers[i], &device.images[i], &device.image_funcs);
    }

    return device;
}

void gas_vk_idle_device(gas_vk_device* device) {
    device->funcs->vkDeviceWaitIdle(device->logical);
}

void gas_vk_idle_queue(gas_vk_device* device) {
    device->funcs->vkQueueWaitIdle(device->graphics_queue);
}

void gas_vk_delete_device(gas_vk_device* device) {
    for (int i = 0; i < _GAS_VK_BUFFER_COUNT; i++) {
	if (device->images[i].view) device->image_funcs.vkDestroyImageView(device->logical, device->images[i].view, NULL);
	if (device->images[i].image) device->image_funcs.vkDestroyImage(device->logical, device->images[i].image, NULL);
	if (device->images[i].memory) device->image_funcs.vkFreeMemory(device->logical, device->images[i].memory, NULL);
	if (device->fb_ids[i]) unregister_kms(device->ctx->fd, device->fb_ids[i]);
	
	destroy_buffer(&device->buffers[i]);
    }

    device->funcs->vkDestroyDevice(device->logical, NULL);
}
