#define _POSIX_C_SOURCE 200809L
#include <unistd.h>
#include <stdio.h>
#include <string.h>
#include <signal.h>
#include <sys/eventfd.h>
#include <EGL/egl.h>
#include <wayland-server.h>
#include <wayland-client.h>
#include "../include/config/lua.h"
#include "../include/config/keys.h"
#include "../include/input/devices.h"
#include "../include/logger/logger.h"
#include "../include/data_structures/heap.h"
#include "../include/rendering/gl/loading.h"
#include "../include/rendering/gl/buffers.h"
#include "../include/rendering/gl/vertex_arrays.h"
#include "../include/rendering/gl/shaders.h"
#include "../include/rendering/gl/programs.h"
#include "../include/rendering/gl/drawing.h"
#include "../include/rendering/vk/loading.h"
#include "../include/rendering/vk/devices.h"
#include "../include/rendering/vk/buffers.h"
#include "../include/rendering/vk/shaders.h"
#include "../include/rendering/vk/pipelines.h"
#include "../include/rendering/vk/command_buffers.h"
#include "../include/rendering/vk/drawing.h"

gas_event_handler* events;

void sighandle(int sig) {
    (void)sig;
    atomic_store(&events->stop, true);
}

static void listener_read(gas_event_handler* handler, gas_event_client* client) {
    (void)handler;
    gas_device_listener* listener = client->data;

    size_t count;
    read(client->self, &count, sizeof(size_t));

    gas_device_event incoming = event_queue_peek(&listener->handler->outgoing);

    struct udev_device* dev = ref_vector_get(&listener->handler->references, incoming.idx).device;
    const char* name = udev_device_get_sysattr_value(dev, "name");

    if (name) printf("%s\n", name);    

    gas_device_event outgoing = { .type = GAS_DEVICE_EVENT_RECV, .idx = incoming.idx };
    event_queue_push(&listener->handler->incoming, &outgoing);

    outgoing.type = GAS_DEVICE_EVENT_DEL;
    event_queue_push(&listener->handler->incoming, &outgoing);

    size_t val = 3;
    write(listener->handler->event_client->self, &val, sizeof(size_t));
}

static void listener_destroy(void* data) {
    free(data);
}

static bool less(void* left, void* right) {
    return *(int*)left < *(int*)right;
}
static bool greater(void* left, void* right) {
    return *(int*)left > *(int*)right;
}

DECLARE_HEAP(int_heap, int)
IMPL_HEAP(int_heap, int, false, less, greater)

//#define _USE_OPENGL
#define _USE_VULKAN

#ifdef _USE_OPENGL
struct render_ctx {
    gas_gl_context* ctx;
    gas_gl_program* program;
    gas_gl_vertex_array* VAO;
    gas_gl_buffer* VBO;
    gas_gl_buffer* EBO;
    gas_gl_draw_funcs* draw_funcs;
};

void render(gas_drm_buffer* drm, void* data) {
    (void)drm;

    struct render_ctx* ctx = (struct render_ctx*)data;

    gas_gl_begin_rendering(ctx->ctx, ctx->draw_funcs);

    gas_gl_bind_vertex_array(ctx->VAO);
    gas_gl_use_program(ctx->program);

    gas_gl_set_clear(1.0f, 0.0f, 0.0f, 1.0f, ctx->draw_funcs);
    gas_gl_clear(ctx->draw_funcs);

    gas_gl_draw_indexed(6, 0, ctx->draw_funcs);

    gas_gl_swap_buffers(ctx->ctx);
}
#endif

#ifdef _USE_VULKAN
struct render_ctx {
    gas_vk_context* ctx;
    gas_vk_device* device;
    gas_vk_cmd_pool* pool;
    gas_vk_cmd_buffer* cmd_buf;
    gas_vk_buffer* VBO;
    gas_vk_buffer* EBO;
    gas_vk_pipeline* pipeline;
    gas_vk_draw_funcs* draw_funcs;
};

void render(gas_drm_buffer* drm, void* data) {
    (void)drm;

    struct render_ctx* ctx = (struct render_ctx*)data;

    gas_vk_reset_cmd_buffer(ctx->cmd_buf);
    gas_vk_begin_cmd_buffer(ctx->cmd_buf);
    
    gas_vk_begin_rendering(ctx->device, 1.0f, 0.0f, 0.0f, 1.0f, ctx->cmd_buf, ctx->draw_funcs);

    gas_vk_draw_indexed(ctx->cmd_buf, ctx->VBO, ctx->EBO, ctx->pipeline, 6, 0, ctx->draw_funcs);

    gas_vk_end_rendering(ctx->device, ctx->cmd_buf, ctx->draw_funcs);

    gas_vk_end_cmd_buffer(ctx->cmd_buf);

    gas_vk_submit_cmd_buffer(ctx->cmd_buf);

    gas_vk_swap_buffers(ctx->device);
}
#endif

int main(void) {
    int_heap heap = int_heap_create();

    int val = 1;
    int_heap_insert(&heap, &val);
    int_heap_insert(&heap, &val);
    val = 2;
    int_heap_insert(&heap, &val);
    
    printf("%d\n", int_heap_pop(&heap));
    printf("%d\n", int_heap_pop(&heap));
    printf("%d\n", int_heap_pop(&heap));
    
    int_heap_destroy(&heap);

    gas_logger_set_format("$DATETIME [$LEVEL] $MSG");
    GAS_LOGGER_LOG_NOARGS(GAS_LOG_LEVEL_INFO, "x");
    GAS_LOGGER_LOG(GAS_LOG_LEVEL_FATAL, "y %d", 1);

    lua_State* L = lua_init_state();

    lua_newtable(L);

    gas_keys_setup(L);

    lua_setglobal(L, "gas");

    lua_run_config(L);

    gas_keys_clean(L);

    lua_close_config(L);

    signal(SIGINT, sighandle);

    events = gas_events_create_handler();
    gas_device_handler* devices = gas_devices_create_handler(events);

    gas_device_listener* listener = (gas_device_listener*)malloc(sizeof(gas_device_listener));
    gas_event_client* listener_events = (gas_event_client*)malloc(sizeof(gas_event_client));

    listener->handler = devices;
    listener->client = listener_events;

    listener_events->self = eventfd(0, EFD_SEMAPHORE);
    listener_events->priority = 3;
    listener_events->data = listener;
    listener_events->read = listener_read;
    listener_events->destroy = listener_destroy;

    gas_devices_add_listener(devices, listener_events);
    gas_events_add_client(events, listener_events);

    gas_devices_enumerate(devices, "input");
    gas_devices_enumerate(devices, "drm");
    
    printf("\n");

    struct render_ctx r_ctx = {0};
    gas_drm_buffer* drm = gas_drm_create_buffer("/dev/dri/card1", render, &r_ctx, events);

    char buf[512] = {0};
    ssize_t len = readlink("/proc/self/exe", buf, sizeof(buf) - 1);

    buf[len] = '\0';
    char* slash = strrchr(buf, '/');
    *(slash) = '\0';

    char vert_path[1024];
    char frag_path[1024];

    #ifdef _USE_OPENGL
    snprintf(vert_path, sizeof(vert_path), "%s/shaders/gl/tri.vert", buf);
    snprintf(frag_path, sizeof(frag_path), "%s/shaders/gl/tri.frag", buf);
    #endif
    #ifdef _USE_VULKAN
    snprintf(vert_path, sizeof(vert_path), "%s/shaders/vk/tri.vert.spv", buf);
    snprintf(frag_path, sizeof(frag_path), "%s/shaders/vk/tri.frag.spv", buf);
    #endif

    #ifdef _USE_OPENGL
    gas_gl_context ctx = gas_gl_create_context(drm);

    gas_gl_buffer_funcs buffer_funcs = gas_gl_discover_buffer_funcs();
    gas_gl_vertex_array_funcs vertex_array_funcs = gas_gl_discover_vertex_array_funcs();
    gas_gl_shader_funcs shader_funcs = gas_gl_discover_shader_funcs();
    gas_gl_program_funcs program_funcs = gas_gl_discover_program_funcs();
    gas_gl_draw_funcs draw_funcs = gas_gl_discover_draw_funcs();

    gas_gl_shader vert = gas_gl_load_shader(vert_path, GL_VERTEX_SHADER, &shader_funcs);
    gas_gl_shader frag = gas_gl_load_shader(frag_path, GL_FRAGMENT_SHADER, &shader_funcs);
    gas_gl_shader shaders[2] = {vert, frag};

    gas_gl_program program = gas_gl_create_program(2, shaders, &program_funcs);

    float vertices[] = {
	-0.5f,  0.5f, 0.0f, // Top left
	 0.5f,  0.5f, 0.0f, // Top right
	 0.5f, -0.5f, 0.0f, // Bottom right
	-0.5f, -0.5f, 0.0f  // Bottom left
    };
    unsigned int indices[] = {
	0, 1, 2,
	2, 3, 0
    };

    gas_gl_vertex_array VAO = gas_gl_create_vertex_array(&vertex_array_funcs);
    gas_gl_bind_vertex_array(&VAO);

    gas_gl_buffer VBO = gas_gl_create_buffer(GL_ARRAY_BUFFER, sizeof(vertices), GL_STATIC_DRAW, &buffer_funcs);

    void* ptr = gas_gl_map_buffer(&VBO, 0, VBO.size, GL_MAP_WRITE_BIT);
    memcpy(ptr, vertices, VBO.size);
    gas_gl_unmap_buffer(&VBO);

    gas_gl_buffer EBO = gas_gl_create_buffer(GL_ELEMENT_ARRAY_BUFFER, sizeof(indices), GL_STATIC_DRAW, &buffer_funcs);

    ptr = gas_gl_map_buffer(&EBO, 0, EBO.size, GL_MAP_WRITE_BIT);
    memcpy(ptr, indices, EBO.size);
    gas_gl_unmap_buffer(&EBO);

    gas_gl_vertex_array_add_attrib(&VAO, GL_FLOAT, 3, 3 * sizeof(float));

    r_ctx.ctx = &ctx;
    r_ctx.program = &program;
    r_ctx.VAO = &VAO;
    r_ctx.VBO = &VBO;
    r_ctx.EBO = &EBO;
    r_ctx.draw_funcs = &draw_funcs;
    #endif

    #ifdef _USE_VULKAN
    gas_vk_context ctx = gas_vk_create_context(drm);

    gas_vk_device_funcs device_funcs = gas_vk_discover_device_funcs(&ctx);

    gas_vk_device device = gas_vk_create_device(&ctx, &device_funcs);

    gas_vk_buffer_funcs buffer_funcs = gas_vk_discover_buffer_funcs(&device);
    gas_vk_shader_funcs shader_funcs = gas_vk_discover_shader_funcs(&device);
    gas_vk_pipeline_funcs pipeline_funcs = gas_vk_discover_pipeline_funcs(&device);
    gas_vk_draw_funcs draw_funcs = gas_vk_discover_draw_funcs(&device);
    gas_vk_cmd_pool_funcs cmd_pool_funcs = gas_vk_discover_cmd_pool_funcs(&device);
    gas_vk_cmd_buffer_funcs cmd_buffer_funcs = gas_vk_discover_cmd_buffer_funcs(&device);

    gas_vk_shader vert = gas_vk_load_shader(&device, vert_path, GAS_VK_VERT_SHADER, &shader_funcs);
    gas_vk_shader frag = gas_vk_load_shader(&device, frag_path, GAS_VK_FRAG_SHADER, &shader_funcs);

    gas_vk_pipeline_layout layout = gas_vk_create_pipeline_layout(&device, 0, NULL, &pipeline_funcs);
    gas_vk_render_pass render_pass = gas_vk_create_render_pass(&device, &pipeline_funcs);

    gas_vk_vertex_attribute* attributes = (gas_vk_vertex_attribute*)malloc(sizeof(gas_vk_vertex_attribute) * 1);

    attributes[0].format = VK_FORMAT_R32G32B32_SFLOAT;
    attributes[0].offset = 0;
    attributes[0].location = 0;

    gas_vk_vertex_layout vertex_layout = { .stride = 3 * sizeof(float), .attribute_count = 1, .attributes = attributes };

    gas_vk_pipeline pipeline = gas_vk_create_graphics_pipeline(&device, &layout, &render_pass, &vertex_layout, &vert, &frag, &pipeline_funcs);

    free(attributes);

    float vertices[] = {
	-0.5f,  0.5f, 0.0f, // Top left
	 0.5f,  0.5f, 0.0f, // Top right
	 0.5f, -0.5f, 0.0f, // Bottom right
	-0.5f, -0.5f, 0.0f  // Bottom left
    };
    unsigned int indices[] = {
	0, 1, 2,
	2, 3, 0
    };

    gas_vk_buffer VBO = gas_vk_create_buffer(&device, sizeof(vertices), VK_BUFFER_USAGE_VERTEX_BUFFER_BIT, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, &buffer_funcs);

    void* ptr = gas_vk_map_buffer(&VBO, 0, VBO.size);
    memcpy(ptr, vertices, VBO.size);
    gas_vk_unmap_buffer(&VBO);

    gas_vk_buffer EBO = gas_vk_create_buffer(&device, sizeof(indices), VK_BUFFER_USAGE_INDEX_BUFFER_BIT, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, &buffer_funcs);

    ptr = gas_vk_map_buffer(&EBO, 0, EBO.size);
    memcpy(ptr, indices, EBO.size);
    gas_vk_unmap_buffer(&EBO);

    gas_vk_cmd_pool cmd_pool = gas_vk_create_cmd_pool(&device, &cmd_pool_funcs);

    gas_vk_cmd_buffer cmd_buffer = gas_vk_create_cmd_buffer(&device, &cmd_pool, &cmd_buffer_funcs);

    r_ctx.ctx = &ctx;
    r_ctx.device = &device;
    r_ctx.pool = &cmd_pool;
    r_ctx.cmd_buf = &cmd_buffer;
    r_ctx.VBO = &VBO;
    r_ctx.EBO = &EBO;
    r_ctx.pipeline = &pipeline;
    r_ctx.draw_funcs = &draw_funcs;
    #endif

    gas_drm_dirty_buffer(drm);

    gas_events_run_handler(events);

    #ifdef _USE_OPENGL
    gas_gl_delete_program(&program);
    gas_gl_delete_buffer(&VBO);
    gas_gl_delete_buffer(&EBO);
    gas_gl_delete_vertex_array(&VAO);

    gas_gl_delete_context(&ctx);
    #endif

    #ifdef _USE_VULKAN
    gas_vk_delete_cmd_buffer(&cmd_buffer);
    gas_vk_delete_cmd_pool(&cmd_pool);
    gas_vk_delete_pipeline(&pipeline);
    gas_vk_delete_buffer(&VBO);
    gas_vk_delete_buffer(&EBO);
    gas_vk_idle_device(&device);
    gas_vk_delete_device(&device);
    gas_vk_delete_context(&ctx);
    #endif

    gas_events_destroy_handler(events);

    return 0;
}
