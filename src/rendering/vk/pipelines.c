#include "../../../include/rendering/vk/pipelines.h"

#define X(name) funcs.name = (PFN_##name)device->ctx->getDeviceProcAddr(device->logical, #name);

gas_vk_pipeline_funcs gas_vk_discover_pipeline_funcs(gas_vk_device* device) {
    gas_vk_pipeline_funcs funcs = {0};

    _GAS_VK_PIPELINE_FUNCS(X)

    return funcs;
}

#undef X

gas_vk_pipeline_layout gas_vk_create_pipeline_layout(gas_vk_device* device, size_t num_set_layouts, VkDescriptorSetLayout* set_layouts, gas_vk_pipeline_funcs* funcs) {
    gas_vk_pipeline_layout layout = { .device = device, .funcs = funcs };

    VkPipelineLayoutCreateInfo info = {
	.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO,
	.setLayoutCount = num_set_layouts,
	.pSetLayouts = set_layouts,
	.pushConstantRangeCount = 0,
	.pPushConstantRanges = NULL
    };

    funcs->vkCreatePipelineLayout(device->logical, &info, NULL, &layout.layout);

    return layout;
}

void gas_vk_delete_pipeline_layout(gas_vk_pipeline_layout* layout) {
    layout->funcs->vkDestroyPipelineLayout(layout->device->logical, layout->layout, NULL);
}

gas_vk_render_pass gas_vk_create_render_pass(gas_vk_device* device, gas_vk_pipeline_funcs* funcs) {
    gas_vk_render_pass render_pass = { .device = device, .funcs = funcs };

    VkAttachmentDescription color_attachment = {
	.format = VK_FORMAT_B8G8R8A8_UNORM,
	.samples = VK_SAMPLE_COUNT_1_BIT,
	.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR,
	.storeOp = VK_ATTACHMENT_STORE_OP_STORE,
	.stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE,
	.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE,
	.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED,
	.finalLayout = VK_IMAGE_LAYOUT_GENERAL // may change later
    };

    VkAttachmentReference color_ref = {
	.attachment = 0,
	.layout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL
    };

    VkSubpassDescription subpass = {
	.pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS,
	.colorAttachmentCount = 1,
	.pColorAttachments = &color_ref
    };

    VkSubpassDependency dependency = {
	.srcSubpass = VK_SUBPASS_EXTERNAL,
	.dstSubpass = 0,
	.srcStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT,
	.dstAccessMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT
    };

    VkRenderPassCreateInfo info = {
	.sType = VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO,
	.attachmentCount = 1,
	.pAttachments = &color_attachment,
	.subpassCount = 1,
	.pSubpasses = &subpass,
	.dependencyCount = 1,
	.pDependencies = &dependency
    };

    funcs->vkCreateRenderPass(device->logical, &info, NULL, &render_pass.pass);

    return render_pass;
}

void gas_vk_delete_render_pass(gas_vk_render_pass* render_pass) {
    render_pass->funcs->vkDestroyRenderPass(render_pass->device->logical, render_pass->pass, NULL);
}

gas_vk_pipeline gas_vk_create_graphics_pipeline(gas_vk_device* device, gas_vk_pipeline_layout* layout, gas_vk_render_pass* render_pass, gas_vk_vertex_layout* vertex_layout, gas_vk_shader* vert, gas_vk_shader* frag, gas_vk_pipeline_funcs* funcs) {
    gas_vk_graphics_pipeline pipeline = { .funcs = funcs, .device = device, .layout = layout, .render_pass = render_pass };

    VkPipelineShaderStageCreateInfo stages[2] = {0};

    stages[0] = (VkPipelineShaderStageCreateInfo){
	.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,
	.stage = VK_SHADER_STAGE_VERTEX_BIT,
	.module = vert->shader,
	.pName = "main"
    };
    stages[1] = (VkPipelineShaderStageCreateInfo){
	.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,
	.stage = VK_SHADER_STAGE_FRAGMENT_BIT,
	.module = frag->shader,
	.pName = "main"
    };

    VkVertexInputBindingDescription binding = {
	.binding = 0,
	.stride = vertex_layout->stride,
	.inputRate = VK_VERTEX_INPUT_RATE_VERTEX
    };

    VkVertexInputAttributeDescription* attributes = (VkVertexInputAttributeDescription*)malloc(sizeof(VkVertexInputAttributeDescription) * vertex_layout->attribute_count);
    for (uint32_t i = 0; i < vertex_layout->attribute_count; i++) {
	attributes[i] = (VkVertexInputAttributeDescription){
	    .location = vertex_layout->attributes[i].location,
	    .binding = 0,
	    .format = vertex_layout->attributes[i].format,
	    .offset = vertex_layout->attributes[i].offset
	};
    }

    VkPipelineVertexInputStateCreateInfo vertex_input = {
	.sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO,
	.vertexBindingDescriptionCount = 1,
	.pVertexBindingDescriptions = &binding,
	.vertexAttributeDescriptionCount = vertex_layout->attribute_count,
	.pVertexAttributeDescriptions = attributes
    };

    VkPipelineInputAssemblyStateCreateInfo input_assembly = {
	.sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO,
	.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST
    };

    VkViewport viewport = {
	.x = 0.0f,
	.y = 0.0f,
	.width = device->ctx->drm->mode.hdisplay,
	.height = device->ctx->drm->mode.vdisplay,
	.minDepth = 0.0f,
	.maxDepth = 1.0f
    };

    VkRect2D scissor = {
	.offset = {0, 0},
	.extent = {device->ctx->drm->mode.hdisplay, device->ctx->drm->mode.vdisplay}
    };

    VkPipelineViewportStateCreateInfo viewport_state = {
	.sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO,
	.viewportCount = 1,
	.pViewports = &viewport,
	.scissorCount = 1,
	.pScissors = &scissor
    };

    VkPipelineRasterizationStateCreateInfo rasterization = {
	.sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO,
	.polygonMode = VK_POLYGON_MODE_FILL,
	.cullMode = VK_CULL_MODE_BACK_BIT,
	.frontFace = VK_FRONT_FACE_CLOCKWISE,
	.lineWidth = 1.0f,
    };

    VkPipelineMultisampleStateCreateInfo multisampling = {
	.sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO,
	.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT
    };

    VkPipelineColorBlendAttachmentState blend_attachment = {
	.colorWriteMask = VK_COLOR_COMPONENT_R_BIT |
			  VK_COLOR_COMPONENT_G_BIT |
			  VK_COLOR_COMPONENT_B_BIT |
			  VK_COLOR_COMPONENT_A_BIT,
	.blendEnable = VK_FALSE
    };

    VkPipelineColorBlendStateCreateInfo color_blend = {
	.sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO,
	.attachmentCount = 1,
	.pAttachments = &blend_attachment
    };

    VkGraphicsPipelineCreateInfo info = {
	.sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO,
	.stageCount = 2,
	.pStages = stages,
	.pVertexInputState = &vertex_input,
	.pInputAssemblyState = &input_assembly,
	.pViewportState = &viewport_state,
	.pRasterizationState = &rasterization,
	.pMultisampleState = &multisampling,
	.pColorBlendState = &color_blend,
	.layout = layout->layout,
	.renderPass = render_pass->pass,
	.subpass = 0,
	.basePipelineIndex = -1
    };

    funcs->vkCreateGraphicsPipelines(device->logical, VK_NULL_HANDLE, 1, &info, NULL, &pipeline.pipeline);

    free(attributes);

    gas_vk_delete_shader(vert);
    gas_vk_delete_shader(frag);

    gas_vk_pipeline ret = { .type = GAS_VK_GRAPHICS_PIPELINE, .graphics = pipeline };

    return ret;
}

gas_vk_pipeline gas_vk_create_compute_pipeline(gas_vk_device* device, gas_vk_pipeline_layout* layout, gas_vk_shader* comp, gas_vk_pipeline_funcs* funcs) {
    gas_vk_compute_pipeline pipeline = { .device = device, .funcs = funcs, .layout = layout };

    VkPipelineShaderStageCreateInfo stage = {
	.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,
	.stage = VK_SHADER_STAGE_COMPUTE_BIT,
	.module = comp->shader,
	.pName = "main"
    };

    VkComputePipelineCreateInfo info = {
	.sType = VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO,
	.stage = stage,
	.layout = layout->layout,
	.basePipelineIndex = -1,
    };

    funcs->vkCreateComputePipelines(device->logical, VK_NULL_HANDLE, 1, &info, NULL, &pipeline.pipeline);

    gas_vk_pipeline ret = { .type = GAS_VK_COMPUTE_PIPELINE, .compute = pipeline };

    return ret;
}

void gas_vk_delete_pipeline(gas_vk_pipeline* pipeline) {
    if (pipeline->type == GAS_VK_GRAPHICS_PIPELINE) {
	pipeline->graphics.funcs->vkDestroyPipeline(pipeline->graphics.device->logical, pipeline->graphics.pipeline, NULL);
	gas_vk_delete_pipeline_layout(pipeline->graphics.layout);
	gas_vk_delete_render_pass(pipeline->graphics.render_pass);
    } else {
	pipeline->compute.funcs->vkDestroyPipeline(pipeline->compute.device->logical, pipeline->compute.pipeline, NULL);
	gas_vk_delete_pipeline_layout(pipeline->compute.layout);
    }
}
