#include "../../../include/rendering/vk/shaders.h"

#define X(name) funcs.name = (PFN_##name)device->ctx->getDeviceProcAddr(device->logical, #name);

gas_vk_shader_funcs gas_vk_discover_shader_funcs(gas_vk_device* device) {
    gas_vk_shader_funcs funcs = {0};

    _GAS_VK_SHADER_FUNC_LIST(X)

    return funcs;
}

#undef X

gas_vk_shader gas_vk_load_shader(gas_vk_device* device, const char* filename, gas_vk_shader_type type, gas_vk_shader_funcs* funcs) {
    gas_vk_shader shader = { .filename = filename, .type = type, .device = device, .funcs = funcs };

    FILE* file = fopen(filename, "rb");
    if (!file) {
	perror("fopen");
	return shader;
    }

    fseek(file, 0, SEEK_END);
    long long size = ftell(file);
    fseek(file, 0, SEEK_SET);

    uint32_t* code = (uint32_t*)malloc(size);

    fread(code, 1, size, file);
    fclose(file);

    VkShaderModuleCreateInfo shader_info = {
	.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO,
	.codeSize = (size_t)size,
	.pCode = code
    };

    funcs->vkCreateShaderModule(device->logical, &shader_info, NULL, &shader.shader);

    free(code);

    return shader;
}

void gas_vk_delete_shader(gas_vk_shader* shader) {
    shader->funcs->vkDestroyShaderModule(shader->device->logical, shader->shader, NULL);
}

