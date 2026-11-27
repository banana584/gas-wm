#include "../../../include/rendering/vk/loading.h"

gas_vk_context gas_vk_create_context(const char* path) {
    gas_vk_context ctx = {0};

    ctx.fd = open(path, O_RDWR | O_CLOEXEC);
    if (ctx.fd < 0) {
        perror("open");
        return ctx;
    }

    ctx.gbm = gbm_create_device(ctx.fd);
    if (!ctx.gbm) {
        fprintf(stderr, "gbm_create_device failed\n");
        close(ctx.fd);
        return ctx;
    }

    ctx.lib = dlopen(path, RTLD_NOW | RTLD_LOCAL);
    if (!ctx.lib) {
        fprintf(stderr, "Failed to load vulkan: %s\n", dlerror());
        return ctx;
    }

    ctx.getInstanceProcAddr = (PFN_vkGetInstanceProcAddr)dlsym(ctx.lib, "vkGetInstanceProcAddr");
    ctx.getDeviceProcAddr = (PFN_vkGetDeviceProcAddr)ctx.getInstanceProcAddr(VK_NULL_HANDLE, "vkGetDeviceProcAddr");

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
    VkResult result = ctx.createInstance(&create_info, NULL, &ctx.instance);

    ctx.destroyInstance = (PFN_vkDestroyInstance)ctx.getInstanceProcAddr(VK_NULL_HANDLE, "vkDestroyInstance");

    return ctx;
}

void gas_vk_delete_context(gas_vk_context* ctx) {
    ctx->destroyInstance(ctx->instance, NULL);
    dlclose(ctx->lib);
}
