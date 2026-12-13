#ifndef _GAS_INCLUDE_RENDERING_GL_DRAWING_H
#define _GAS_INCLUDE_RENDERING_GL_DRAWING_H

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <stdbool.h>
#include <unistd.h>
#include <EGL/egl.h>
#include <EGL/eglext.h>
#include <GLES3/gl32.h>
#include <GLES2/gl2ext.h>
#include "loading.h"

#define _GAS_GL_DRAW_FUNC_LIST(X) \
    X(PFNGLCLEARCOLORPROC, glClearColor) \
    X(PFNGLCLEARPROC, glClear) \
    X(PFNGLDRAWARRAYSPROC, glDrawArrays) \
    X(PFNGLDRAWELEMENTSPROC, glDrawElements) \
    X(PFNGLVIEWPORTPROC, glViewport)

#define X(type, name) type name;

/**
 * @struct gas_gl_draw_funcs
 * @brief Represents every OpenGL function for rendering.
*/
typedef struct gas_gl_draw_funcs {
    _GAS_GL_DRAW_FUNC_LIST(X)
} gas_gl_draw_funcs;

#undef X

/**
 * @brief Loads every function for rendering.
 *
 * @return The loaded rendering functions.
*/
gas_gl_draw_funcs gas_gl_discover_draw_funcs();

/**
 * @brief Sets the colour to clear the screen as.
 *
 * @param[in] r Red value between 0 and 1.
 * @param[in] g Green value between 0 and 1.
 * @param[in] b Blue value between 0 and 1.
 * @param[in] a Alpha value between 0 and 1.
 * @param[in] funcs The functions required for rendering.
*/
void gas_gl_set_clear(float r, float g, float b, float a, gas_gl_draw_funcs* funcs);

/**
 * @brief Clears the current buffer according to the clear colour.
 *
 * @param[in] funcs The functions required for rendering.
*/
void gas_gl_clear(gas_gl_draw_funcs* funcs);

/**
 * @brief Begins a rendering pass for the current framebuffer.
 *
 * @param[in] ctx The OpenGL context being used to render.
 * @param[in] funcs The functions required for rendering.
*/
void gas_gl_begin_rendering(gas_gl_context* ctx, gas_gl_draw_funcs* funcs);

/**
 * @brief Renders what is in the current VBO.
 *
 * @param[in] start The vertex to start rendering from.
 * @param[in] count The amount of verticies to render.
 * @param[in] funcs The functions required for rendering.
*/
void gas_gl_draw(size_t start, size_t count, gas_gl_draw_funcs* funcs);

/**
 * @brief Renders what is in the current VBO according to the EBO.
 *
 * @param[in] count The amount of vertices to render.
 * @param[in] offset The offset to start in the EBO from in bytes.
 * @param[in] funcs The functions required for rendering.
*/
void gas_gl_draw_indexed(size_t count, size_t offset, gas_gl_draw_funcs* funcs);

#endif
