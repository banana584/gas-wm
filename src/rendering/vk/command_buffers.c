#include "../../../include/rendering/vk/command_buffers.h"

#define X(name) funcs.name = (PFN_##name)device->ctx->getDeviceProcAddr(device->logical, #name);

gas_vk_cmd_pool_funcs gas_vk_discover_cmd_pool_funcs(gas_vk_device* device) {
    gas_vk_cmd_pool_funcs funcs = {0};

    _GAS_VK_CMD_POOL_FUNC_LIST(X)

    return funcs;
}

gas_vk_cmd_buffer_funcs gas_vk_discover_cmd_buffer_funcs(gas_vk_device* device) {
    gas_vk_cmd_buffer_funcs funcs = {0};

    _GAS_VK_CMD_BUFFER_FUNC_LIST(X)

    return funcs;
}

#undef X

gas_vk_cmd_pool gas_vk_create_cmd_pool(gas_vk_device* device, gas_vk_cmd_pool_funcs* funcs) {
    gas_vk_cmd_pool pool = { .device = device, .funcs = funcs };

    VkCommandPoolCreateInfo info = {
	.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO,
	.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT,
	.queueFamilyIndex = device->graphics_queue_family_idx
    };
    funcs->vkCreateCommandPool(device->logical, &info, NULL, &pool.pool);

    return pool;
}

void gas_vk_delete_cmd_pool(gas_vk_cmd_pool* pool) {
    pool->funcs->vkDestroyCommandPool(pool->device->logical, pool->pool, NULL);
}

void gas_vk_reset_cmd_pool(gas_vk_cmd_pool* pool) {
    pool->funcs->vkResetCommandPool(pool->device->logical, pool->pool, 0);
}

gas_vk_cmd_buffer gas_vk_create_cmd_buffer(gas_vk_device* device, gas_vk_cmd_pool* pool, gas_vk_cmd_buffer_funcs* funcs) {
    gas_vk_cmd_buffer buffer = { .device = device, .pool = pool, .funcs = funcs };

    VkCommandBufferAllocateInfo info = {
	.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO,
	.commandPool = pool->pool,
	.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY,
	.commandBufferCount = 1
    };
    funcs->vkAllocateCommandBuffers(device->logical, &info, &buffer.buffer);

    return buffer;
}

void gas_vk_delete_cmd_buffer(gas_vk_cmd_buffer* buffer) {
    buffer->funcs->vkFreeCommandBuffers(buffer->device->logical, buffer->pool->pool, 1, &buffer->buffer);
}

void gas_vk_begin_cmd_buffer(gas_vk_cmd_buffer* buffer) {
    VkCommandBufferBeginInfo info = {
	.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO,
	.flags = 0,
	.pInheritanceInfo = NULL
    };
    buffer->funcs->vkBeginCommandBuffer(buffer->buffer, &info);
}

void gas_vk_end_cmd_buffer(gas_vk_cmd_buffer* buffer) {
    buffer->funcs->vkEndCommandBuffer(buffer->buffer);
};

void gas_vk_submit_cmd_buffer(gas_vk_cmd_buffer* buffer) {
    VkSubmitInfo info = {
	.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO,
	.commandBufferCount = 1,
	.pCommandBuffers = &buffer->buffer
    };

    buffer->funcs->vkQueueSubmit(buffer->device->graphics_queue, 1, &info, buffer->device->fence);
}

void gas_vk_reset_cmd_buffer(gas_vk_cmd_buffer* buffer) {
    buffer->funcs->vkResetCommandBuffer(buffer->buffer, 0);
}
