#ifndef _GAS_INCLUDE_RENDERING_GL_DRAWING_H
#define _GAS_INCLUDE_RENDERING_GL_DRAWING_H

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <stdbool.h>
#include <unistd.h>
#include <GLES3/gl32.h>
#include <GLES2/gl2ext.h>

/**
 * @brief Renders what is in the current VBO.
 *
 * @param[in] start The vertex to start rendering from.
 * @param[in] count The amount of verticies to render.
*/
void gas_gl_draw(size_t start, size_t count);

/**
 * @brief Renders what is in the current VBO according to the EBO.
 *
 * @param[in] count The amount of vertices to render.
 * @param[in] offset The offset to start in the EBO from in bytes.
*/
void gas_gl_draw_indexed(size_t count, size_t offset);

#endif
