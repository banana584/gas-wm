#include "../../../include/rendering/vk/loading.h"

gas_vk_context gas_vk_create_context(gas_drm_buffer* drm) {
    gas_vk_context ctx = { .drm = drm };

    ctx.lib = dlopen("libvulkan.so", RTLD_NOW | RTLD_LOCAL);
    if (!ctx.lib) {
        fprintf(stderr, "Failed to load vulkan: %s\n", dlerror());
        return ctx;
    }

    ctx.getInstanceProcAddr = (PFN_vkGetInstanceProcAddr)dlsym(ctx.lib, "vkGetInstanceProcAddr");
    ctx.createInstance = (PFN_vkCreateInstance)ctx.getInstanceProcAddr(VK_NULL_HANDLE, "vkCreateInstance");

    VkApplicationInfo app_info = {
        .sType = VK_STRUCTURE_TYPE_APPLICATION_INFO,
        .pApplicationName = "Gas WM",
        .apiVersion = VK_API_VERSION_1_3
    };

    VkInstanceCreateInfo create_info  = {
        .sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO,
        .pApplicationInfo = &app_info
    };

    ctx.instance = VK_NULL_HANDLE;
    VkResult res = ctx.createInstance(&create_info, NULL, &ctx.instance);
    if (res != VK_SUCCESS) {
	fprintf(stderr, "Failed to create Vulkan instance");
	goto fail;
    }

    ctx.getDeviceProcAddr = (PFN_vkGetDeviceProcAddr)ctx.getInstanceProcAddr(ctx.instance, "vkGetDeviceProcAddr");
    ctx.destroyInstance = (PFN_vkDestroyInstance)ctx.getInstanceProcAddr(ctx.instance, "vkDestroyInstance");

    ctx.initialized = true;

    return ctx;

fail:
    gas_vk_delete_context(&ctx);
    return ctx;
}

void gas_vk_delete_context(gas_vk_context* ctx) {
    if (ctx->initialized) ctx->destroyInstance(ctx->instance, NULL);
    dlclose(ctx->lib);

    memset(ctx, 0, sizeof(*ctx));
}
