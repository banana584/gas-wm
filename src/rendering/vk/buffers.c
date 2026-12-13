#include "../../../include/rendering/vk/buffers.h"

#define X(name) do { \
    if (strcmp(#name, "vkGetPhysicalDeviceMemoryProperties") == 0) { \
	funcs.name = (PFN_##name)device->ctx->getInstanceProcAddr(device->ctx->instance, #name); \
    } else { \
	funcs.name = (PFN_##name)device->ctx->getDeviceProcAddr(device->logical, #name); \
    } \
} while (0);

gas_vk_buffer_funcs gas_vk_discover_buffer_funcs(gas_vk_device* device) {
    gas_vk_buffer_funcs funcs = {0};

    _GAS_VK_BUFFER_FUNC_LIST(X)

    return funcs;
}

#undef X

static uint32_t find_memory_type(gas_vk_device* device, uint32_t type_filter, VkMemoryPropertyFlags properties, gas_vk_buffer_funcs* funcs) {
    VkPhysicalDeviceMemoryProperties mem_props;
    funcs->vkGetPhysicalDeviceMemoryProperties(device->physical, &mem_props);

    for (uint32_t i = 0; i < mem_props.memoryTypeCount; i++) {
	if ((type_filter & (1U << i)) && (mem_props.memoryTypes[i].propertyFlags & properties) == properties) {
	    return i;
	}
    }

    return UINT32_MAX;
}

gas_vk_buffer gas_vk_create_buffer(gas_vk_device* device, size_t size, VkBufferUsageFlags flags, VkMemoryPropertyFlags properties, VkDescriptorType type, gas_vk_buffer_funcs* funcs) {
    gas_vk_buffer buffer = { .device = device, .size = size, .type = type, .funcs = funcs };

    VkBufferCreateInfo buffer_info = {
	.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO,
	.size = size,
	.usage = flags,
	.sharingMode = VK_SHARING_MODE_EXCLUSIVE
    };

    funcs->vkCreateBuffer(device->logical, &buffer_info, NULL, &buffer.buffer);

    VkMemoryRequirements requirements;
    funcs->vkGetBufferMemoryRequirements(device->logical, buffer.buffer, &requirements);

    uint32_t mem_type = find_memory_type(device, requirements.memoryTypeBits, properties, funcs);

    VkMemoryAllocateInfo alloc_info = {
	.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO,
	.allocationSize = requirements.size,
	.memoryTypeIndex = mem_type
    };

    funcs->vkAllocateMemory(device->logical, &alloc_info, NULL, &buffer.memory);

    funcs->vkBindBufferMemory(device->logical, buffer.buffer, buffer.memory, 0);

    return buffer;
}

void gas_vk_delete_buffer(gas_vk_buffer* buffer) {
    buffer->funcs->vkDestroyBuffer(buffer->device->logical, buffer->buffer, NULL);
    buffer->funcs->vkFreeMemory(buffer->device->logical, buffer->memory, NULL);
}

void gas_vk_bind_buffer(gas_vk_buffer* buffer, gas_vk_binding* binding) {
    VkDescriptorBufferInfo info = {
	.buffer = buffer->buffer,
	.offset = 0,
	.range = VK_WHOLE_SIZE
    };

    VkWriteDescriptorSet write = {
	.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
	.dstSet = binding->descriptor,
	.dstBinding = binding->binding,
	.descriptorType = buffer->type,
	.descriptorCount = 1,
	.pBufferInfo = &info
    };

    buffer->funcs->vkUpdateDescriptorSets(buffer->device->logical, 1, &write, 0, NULL);
}

void* gas_vk_map_buffer(gas_vk_buffer* buffer, size_t off, size_t size) {
    void* ptr;

    buffer->funcs->vkMapMemory(buffer->device->logical, buffer->memory, off, size, 0, &ptr);

    return ptr;
}

void gas_vk_unmap_buffer(gas_vk_buffer* buffer) {
    buffer->funcs->vkUnmapMemory(buffer->device->logical, buffer->memory);
}
