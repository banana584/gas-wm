#include "../../../include/rendering/vk/textures.h"

#define X(name) funcs.name = (PFN_##name)device->ctx->getDeviceProcAddr(device->logical, #name);

gas_vk_sampler_funcs gas_vk_discover_sampler_funcs(gas_vk_device* device) {
    gas_vk_sampler_funcs funcs = {0};

    _GAS_VK_SAMPLER_FUNC_LIST(X)

    return funcs;
}

gas_vk_texture_funcs gas_vk_discover_texture_funcs(gas_vk_device* device) {
    gas_vk_texture_funcs funcs = {0};

    _GAS_VK_TEXTURE_FUNC_LIST(X)

    return funcs;
}

#undef X

gas_vk_sampler gas_vk_create_sampler(gas_vk_device* device, gas_vk_sampler_funcs* funcs) {
    gas_vk_sampler sampler = { .device = device, .funcs = funcs };

    VkSamplerCreateInfo info = {
	.sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO,

	// May change to be function param
	.magFilter = VK_FILTER_LINEAR,
	.minFilter = VK_FILTER_LINEAR,

	// May change to be function param
	.addressModeU = VK_SAMPLER_ADDRESS_MODE_REPEAT,
	.addressModeV = VK_SAMPLER_ADDRESS_MODE_REPEAT,
	.addressModeW = VK_SAMPLER_ADDRESS_MODE_REPEAT,

	.anisotropyEnable = VK_FALSE,
	.compareEnable = VK_FALSE,

	// May change to be function param
	.mipmapMode = VK_SAMPLER_MIPMAP_MODE_LINEAR,
	.minLod = 0.0f,
	.maxLod = 0.0f,

	.unnormalizedCoordinates = VK_FALSE,
	.borderColor = VK_BORDER_COLOR_INT_OPAQUE_BLACK,
    };

    funcs->vkCreateSampler(device->logical, &info, NULL, &sampler.sampler);

    return sampler;
}

void gas_vk_delete_sampler(gas_vk_sampler* sampler) {
    sampler->funcs->vkDestroySampler(sampler->device->logical, sampler->sampler, NULL);
}

gas_vk_texture gas_vk_create_texture(gas_vk_device* device, gas_vk_sampler* sampler, uint32_t width, uint32_t height, gas_vk_texture_funcs* funcs) {
    gas_vk_texture texture = { .device = device, .sampler = sampler, .funcs = funcs };

    VkImageCreateInfo image_info = {
	.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO,
	.imageType = VK_IMAGE_TYPE_2D,
	.extent = {
	    .width = width,
	    .height = height,
	    .depth = 1
	},
	.mipLevels = 1,
	.arrayLayers = 1,
	.format = VK_FORMAT_R8G8B8A8_SRGB,
	.tiling = VK_IMAGE_TILING_OPTIMAL,
	.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED,
	.usage = VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_SAMPLED_BIT,
	.samples = VK_SAMPLE_COUNT_1_BIT,
	.sharingMode = VK_SHARING_MODE_EXCLUSIVE
    };
    funcs->vkCreateImage(device->logical, &image_info, NULL, &texture.image);

    VkMemoryRequirements requirements;
    funcs->vkGetImageMemoryRequirements(device->logical, texture.image, &requirements);

    VkPhysicalDeviceMemoryProperties memory_properties;
    funcs->vkGetPhysicalDeviceMemoryProperties(device->physical, &memory_properties);

    uint32_t memory_type = UINT32_MAX;
    for (uint32_t i = 0; i < memory_properties.memoryTypeCount; i++) {
	if ((requirements.memoryTypeBits & (1U << i)) != 0) {
	    memory_type = i;
	    break;
	}
    }

    VkMemoryAllocateInfo alloc_info = {
	.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO,
	.allocationSize = requirements.size,
	.memoryTypeIndex = memory_type
    };
    funcs->vkAllocateMemory(device->logical, &alloc_info, NULL, &texture.memory);
    funcs->vkBindImageMemory(device->logical, texture.image, texture.memory, 0);

    VkImageViewCreateInfo view_info = {
	.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO,
	.image = texture.image,
	.viewType = VK_IMAGE_VIEW_TYPE_2D,
	.format = VK_FORMAT_R8G8B8A8_SRGB,
	.subresourceRange = {
	    .aspectMask = VK_IMAGE_ASPECT_COLOR_BIT,
	    .baseMipLevel = 0,
	    .levelCount = 1,
	    .baseArrayLayer = 0,
	    .layerCount = 1
	}
    };
    funcs->vkCreateImageView(device->logical, &view_info, NULL, &texture.view);

    return texture;
}

void gas_vk_delete_texture(gas_vk_texture* texture) {
    texture->funcs->vkDestroyImageView(texture->device->logical, texture->view, NULL);
    texture->funcs->vkDestroyImage(texture->device->logical, texture->image, NULL);
    texture->funcs->vkFreeMemory(texture->device->logical, texture->memory, NULL);
}

void gas_vk_bind_texture_read(gas_vk_texture* texture, gas_vk_binding* binding) {
    VkDescriptorImageInfo info = {
	.sampler = texture->sampler->sampler,
	.imageView = texture->view,
	.imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL
    };

    VkWriteDescriptorSet write = {
	.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
	.dstSet = binding->descriptor,
	.dstBinding = binding->binding,
	.dstArrayElement = 0,
	.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,
	.descriptorCount = 1,
	.pImageInfo = &info
    };

    texture->funcs->vkUpdateDescriptorSets(texture->device->logical, 1, &write, 0, NULL);
}

void gas_vk_bind_texture_write(gas_vk_texture* texture, gas_vk_binding* binding) {
    VkDescriptorImageInfo info = {
	.sampler = VK_NULL_HANDLE,
	.imageView = texture->view,
	.imageLayout = VK_IMAGE_LAYOUT_GENERAL
    };

    VkWriteDescriptorSet write = {
	.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
	.dstSet = binding->descriptor,
	.dstBinding = binding->binding,
	.dstArrayElement = 0,
	.descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_IMAGE,
	.descriptorCount = 1,
	.pImageInfo = &info
    };

    texture->funcs->vkUpdateDescriptorSets(texture->device->logical, 1, &write, 0, NULL);
}

void gas_vk_update_subtexture(gas_vk_texture* texture, gas_vk_cmd_buffer* buffer, uint32_t width, uint32_t height, uint32_t xoff, uint32_t yoff, void* data, gas_vk_buffer_funcs* funcs) {
    gas_vk_buffer staging = gas_vk_create_buffer(texture->device, (width - xoff) * (height - yoff) * 4, VK_BUFFER_USAGE_TRANSFER_SRC_BIT, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, funcs);

    void* ptr = gas_vk_map_buffer(&staging, 0, (width - xoff) * (height - yoff) * 4);

    memcpy(ptr, data, (width - xoff) * (height - yoff) * 4);

    gas_vk_unmap_buffer(&staging);

    VkBufferImageCopy region = {
	.bufferOffset = 0,
	.bufferRowLength = 0,
	.bufferImageHeight = 0,

	.imageSubresource = {
	    .aspectMask = VK_IMAGE_ASPECT_COLOR_BIT,
	    .mipLevel = 0,
	    .baseArrayLayer = 0,
	    .layerCount = 1
	},

	.imageOffset = {xoff, yoff, 0},
	.imageExtent = {width, height, 1}
    };

    texture->funcs->vkCmdCopyBufferToImage(buffer->buffer, staging.buffer, texture->image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &region);

    gas_vk_delete_buffer(&staging);
}
