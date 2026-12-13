#include "../../../include/rendering/vk/drawing.h"

#define X(name) funcs.name = (PFN_##name)device->ctx->getDeviceProcAddr(device->logical, #name);

gas_vk_draw_funcs gas_vk_discover_draw_funcs(gas_vk_device* device) {
    gas_vk_draw_funcs funcs = {0};

    _GAS_VK_DRAWING_FUNC_LIST(X)

    return funcs;
}

#undef X

static void layout_transition(gas_vk_device* device, int idx, VkImageLayout layout, gas_vk_cmd_buffer* buffer, gas_vk_draw_funcs* funcs) {
    VkImageMemoryBarrier barrier = {
	.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER,
	.srcAccessMask = 0,
	.dstAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT,
	.oldLayout = device->images[idx].layout,
	.newLayout = layout,
	.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
	.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
	.image = device->images[idx].image,
	.subresourceRange = {
	    .aspectMask = VK_IMAGE_ASPECT_COLOR_BIT,
	    .baseMipLevel = 0,
	    .levelCount = 1,
	    .baseArrayLayer = 0,
	    .layerCount = 1
	}
    };

    VkPipelineStageFlags src_stage = device->images[idx].layout == VK_IMAGE_LAYOUT_UNDEFINED ? VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT : VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;

    funcs->vkCmdPipelineBarrier(buffer->buffer, src_stage, VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT, 0, 0, NULL, 0, NULL, 1, &barrier);
}

static void dynamic_render(gas_vk_device* device, int idx, float r, float g, float b, float a, gas_vk_cmd_buffer* buffer, gas_vk_draw_funcs* funcs) {
    VkRenderingAttachmentInfo color_attachment = {
	.sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO,
	.imageView = device->images[idx].view,
	.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
	.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR,
	.storeOp = VK_ATTACHMENT_STORE_OP_STORE,
	.clearValue.color = {
	    .float32 = {r, g, b, a}
	}
    };

    VkRenderingInfo rendering_info = {
	.sType = VK_STRUCTURE_TYPE_RENDERING_INFO,
	.renderArea = {
	    .offset = {0, 0},
	    .extent = {
		device->ctx->drm->mode.hdisplay,
		device->ctx->drm->mode.vdisplay
	    }
	},
	.layerCount = 1,
	.colorAttachmentCount = 1,
	.pColorAttachments = &color_attachment
    };

    funcs->vkCmdBeginRendering(buffer->buffer, &rendering_info);
}

static void viewport_scissor(gas_vk_device* device, gas_vk_cmd_buffer* buffer, gas_vk_draw_funcs* funcs) {
    VkViewport viewport = {
	.x = 0.0f,
	.y = 0.0f,
	.width = (float)device->ctx->drm->mode.hdisplay,
	.height = (float)device->ctx->drm->mode.vdisplay,
	.minDepth = 0.0f,
	.maxDepth = 1.0f
    };

    VkRect2D scissor = {
	.offset = {0.0f, 0.0f},
	.extent = {
	    device->ctx->drm->mode.hdisplay,
	    device->ctx->drm->mode.vdisplay
	}
    };

    funcs->vkCmdSetViewport(buffer->buffer, 0, 1, &viewport);

    funcs->vkCmdSetScissor(buffer->buffer, 0, 1, &scissor);
}

void gas_vk_begin_rendering(gas_vk_device* device, float r, float g, float b, float a, gas_vk_cmd_buffer* buffer, gas_vk_draw_funcs* funcs) {
    layout_transition(device, device->ctx->drm->next_bo, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, buffer, funcs);
    dynamic_render(device, device->ctx->drm->next_bo, r, g, b, a, buffer, funcs);
    viewport_scissor(device, buffer, funcs);
}

void gas_vk_end_rendering(gas_vk_device* device, gas_vk_cmd_buffer* buffer, gas_vk_draw_funcs* funcs) {
    funcs->vkCmdEndRendering(buffer->buffer);
    device->images[device->ctx->drm->next_bo].layout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
}

void gas_vk_draw(gas_vk_cmd_buffer* buffer, gas_vk_buffer* vertex, gas_vk_pipeline* pipeline, uint32_t start, uint32_t count, gas_vk_draw_funcs* funcs) {
    VkDeviceSize offsets[] = { 0 };
    funcs->vkCmdBindVertexBuffers(buffer->buffer, 0, 1, &vertex->buffer, offsets);
    funcs->vkCmdBindPipeline(buffer->buffer, VK_PIPELINE_BIND_POINT_GRAPHICS, pipeline->graphics.pipeline);

    funcs->vkCmdDraw(buffer->buffer, count, 1, start, 0);
}

void gas_vk_draw_indexed(gas_vk_cmd_buffer* buffer, gas_vk_buffer* vertex, gas_vk_buffer* index, gas_vk_pipeline* pipeline, uint32_t count, uint32_t offset, gas_vk_draw_funcs* funcs) {
    VkDeviceSize offsets[] = { 0 };
    funcs->vkCmdBindVertexBuffers(buffer->buffer, 0, 1, &vertex->buffer, offsets);
    funcs->vkCmdBindIndexBuffer(buffer->buffer, index->buffer, 0, VK_INDEX_TYPE_UINT32);
    funcs->vkCmdBindPipeline(buffer->buffer, VK_PIPELINE_BIND_POINT_GRAPHICS, pipeline->graphics.pipeline);

    funcs->vkCmdDrawIndexed(buffer->buffer, count, 1, offset, 0, 0);
}
