#include "../../../include/rendering/vk/bindings.h"

#define X(name) funcs.name = (PFN_##name)device->ctx->getDeviceProcAddr(device->logical, #name);

gas_vk_binding_funcs gas_vk_discover_binding_funcs(gas_vk_device* device) {
    gas_vk_binding_funcs funcs = {0};

    _GAS_VK_BINDING_FUNC_LIST(X)

    return funcs;
}

gas_vk_binding_pool_funcs gas_vk_discover_binding_pool_funcs(gas_vk_device* device) {
    gas_vk_binding_pool_funcs funcs = {0};

    _GAS_VK_BINDING_POOL_FUNC_LIST(X)

    return funcs;
}

#undef X

VkDescriptorSetLayout gas_vk_create_binding_layout(gas_vk_device* device, size_t binding_count, uint32_t* bindings, VkDescriptorType* types, uint32_t* descriptor_counts, VkShaderStageFlags stage, gas_vk_binding_funcs* funcs) {
    VkDescriptorSetLayoutBinding* layout_bindings = (VkDescriptorSetLayoutBinding*)malloc(sizeof(VkDescriptorSetLayoutBinding) * binding_count);

    for (size_t i = 0; i < binding_count; i++) {
	layout_bindings[i].binding = bindings[i];
	layout_bindings[i].descriptorType = types[i];
	layout_bindings[i].descriptorCount = descriptor_counts[i];
	layout_bindings[i].stageFlags = stage;
	layout_bindings[i].pImmutableSamplers = NULL;
    }

    VkDescriptorSetLayoutCreateInfo info = {
	.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO,
	.bindingCount = binding_count,
	.pBindings = layout_bindings,
    };

    VkDescriptorSetLayout layout;

    funcs->vkCreateDescriptorSetLayout(device->logical, &info, NULL, &layout);

    free(layout_bindings);

    return layout;
}

void gas_vk_delete_binding_layout(gas_vk_device* device, VkDescriptorSetLayout layout, gas_vk_binding_funcs* funcs) {
    funcs->vkDestroyDescriptorSetLayout(device->logical, layout, NULL);
}

gas_vk_binding_pool gas_vk_create_binding_pool(gas_vk_device* device, size_t count, VkDescriptorPoolSize* sizes, size_t max_bindings, gas_vk_binding_pool_funcs* funcs) {
    gas_vk_binding_pool pool = { .device = device, .funcs = funcs };

    VkDescriptorPoolCreateInfo info = {
	.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO,
	.maxSets = max_bindings,
	.poolSizeCount = count,
	.pPoolSizes = sizes
    };
    funcs->vkCreateDescriptorPool(device->logical, &info, NULL, &pool.pool);

    return pool;
}

void gas_vk_delete_binding_pool(gas_vk_binding_pool* pool) {
    pool->funcs->vkDestroyDescriptorPool(pool->device->logical, pool->pool, NULL);
}

gas_vk_binding gas_vk_create_binding(gas_vk_device* device, uint32_t point, VkDescriptorSetLayout layout, gas_vk_binding_pool* pool, gas_vk_binding_funcs* funcs) {
    gas_vk_binding binding = { .device = device, .pool = pool, .binding = point, .funcs = funcs };

    VkDescriptorSetAllocateInfo info = {
	.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO,
	.descriptorPool = pool->pool,
	.descriptorSetCount = 1,
	.pSetLayouts = &layout
    };

    funcs->vkAllocateDescriptorSets(device->logical, &info, &binding.descriptor);

    return binding;
}

void gas_vk_bind_binding(gas_vk_binding* binding, gas_vk_pipeline* pipeline, gas_vk_cmd_buffer* buffer) {
    VkPipelineBindPoint point;
    gas_vk_pipeline_layout* layout;

    if (pipeline->type == GAS_VK_GRAPHICS_PIPELINE) {
	point = VK_PIPELINE_BIND_POINT_GRAPHICS;
	layout = pipeline->graphics.layout;
    } else {
	point = VK_PIPELINE_BIND_POINT_COMPUTE;
	layout = pipeline->compute.layout;
    }

    binding->funcs->vkCmdBindDescriptorSets(buffer->buffer, point, layout->layout, 0, 1, &binding->descriptor, 0, NULL);
}

void gas_vk_delete_binding(gas_vk_binding* binding) {
    binding->funcs->vkFreeDescriptorSets(binding->device->logical, binding->pool->pool, 1, &binding->descriptor);
}
