#ifndef _GAS_INCLUDE_RENDERING_VK_DRAWING_H
#define _GAS_INCLUDE_RENDERING_VK_DRAWING_H

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include "devices.h"
#include "buffers.h"
#include "command_buffers.h"

#define _GAS_VK_DRAWING_FUNC_LIST(X) \
    X(vkCmdDraw) \
    X(vkCmdBindIndexBuffer) \
    X(vkCmdBindVertexBuffers) \
    X(vkCmdDrawIndexed)

#define X(name) PFN_##name name;

/**
 * @struct gas_vk_draw_funcs
 * @brief Every fucntion required for rendering.
*/
typedef struct gas_vk_draw_funcs {
    _GAS_VK_DRAWING_FUNC_LIST(X)
} gas_vk_draw_funcs;

#undef X

/**
 * @brief Discoveres every function for rendering.
 *
 * @param[in] device The device used to load functions.
 * @return The loaded drawing functions.
*/
gas_vk_draw_funcs gas_vk_discover_draw_funcs(gas_vk_device* device);

/**
 * @brief Renderes verticies from a vertex buffer.
 *
 * @param[in] buffer The command buffer to record into, must be recording commands.
 * @param[in] vertex The vertex buffer to bind and render from.
 * @param[in] start The vertex to start at.
 * @param[in] count The amount of vertices to render.
 * @param[in] funcs The rendering functions to use.
*/
void gas_vk_draw(gas_vk_cmd_buffer* buffer, gas_vk_buffer* vertex, uint32_t start, uint32_t count, gas_vk_draw_funcs* funcs);

/**
 * @brief Rendered verticies in an order specified by an index buffer.
 * 
 * @param[in] buffer The command buffer to record into, must be recording commands.
 * @param[in] vertex The vertex buffer to bind and render from.
 * @param[in] index The index buffer to bind and render according to.
 * @param[in] count The amount of vertices to render.
 * @param[in] offset The vertex to start at.
 * @param[in] funcs The rendering functions to use.
*/
void gas_vk_draw_indexed(gas_vk_cmd_buffer* buffer, gas_vk_buffer* vertex, gas_vk_buffer* index, uint32_t count, uint32_t offset, gas_vk_draw_funcs* funcs);

#endif
