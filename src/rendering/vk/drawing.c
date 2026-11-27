#include "../../../include/rendering/vk/drawing.h"

#define X(name) funcs.name = (PFN_##name)device->ctx->getDeviceProcAddr(device->logical, #name);

gas_vk_draw_funcs gas_vk_discover_draw_funcs(gas_vk_device* device) {
    gas_vk_draw_funcs funcs = {0};

    _GAS_VK_DRAWING_FUNC_LIST(X)

    return funcs;
}

#undef X

void gas_vk_draw(gas_vk_cmd_buffer* buffer, gas_vk_buffer* vertex, uint32_t start, uint32_t count, gas_vk_draw_funcs* funcs) {
    VkDeviceSize offsets[] = { 0 };
    funcs->vkCmdBindVertexBuffers(buffer->buffer, 0, 1, &vertex->buffer, offsets);

    funcs->vkCmdDraw(buffer->buffer, count, 1, start, 0);
}

void gas_vk_draw_indexed(gas_vk_cmd_buffer* buffer, gas_vk_buffer* vertex, gas_vk_buffer* index, uint32_t count, uint32_t offset, gas_vk_draw_funcs* funcs) {
    VkDeviceSize offsets[] = { 0 };
    funcs->vkCmdBindVertexBuffers(buffer->buffer, 0, 1, &vertex->buffer, offsets);
    funcs->vkCmdBindIndexBuffer(buffer->buffer, index->buffer, 0, VK_INDEX_TYPE_UINT32);

    funcs->vkCmdDrawIndexed(buffer->buffer, count, 1, offset, 0, 0);
}
