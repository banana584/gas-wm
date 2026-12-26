#ifndef _GAS_INCLUDE_RENDERING_GL_BUFFERS_H
#define _GAS_INCLUDE_RENDERING_GL_BUFFERS_H

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <stdbool.h>
#include <unistd.h>
#include <EGL/egl.h>
#include <EGL/eglext.h>
#include <GLES3/gl32.h>
#include <GLES2/gl2ext.h>

#define _GAS_GL_BUFFER_FUNC_LIST(X) \
    X(PFNGLGENBUFFERSPROC, glGenBuffers) \
    X(PFNGLBUFFERDATAPROC, glBufferData) \
    X(PFNGLDELETEBUFFERSPROC, glDeleteBuffers) \
    X(PFNGLBINDBUFFERPROC, glBindBuffer) \
    X(PFNGLBINDBUFFERBASEPROC, glBindBufferBase) \
    X(PFNGLMAPBUFFERRANGEPROC, glMapBufferRange) \
    X(PFNGLUNMAPBUFFERPROC, glUnmapBuffer)

#define X(type, name) type name;

/**
 * @struct gas_gl_buffer_funcs
 * @brief Represents every OpenGL function needed for buffers.
*/
typedef struct gas_gl_buffer_funcs {
    _GAS_GL_BUFFER_FUNC_LIST(X)
} gas_gl_buffer_funcs;

#undef X

/**
 * @brief Loads every function needed for buffers.
 *
 * @return The loaded buffer functions.
*/
gas_gl_buffer_funcs gas_gl_discover_buffer_funcs();

/**
 * @struct gas_gl_buffer
 * @brief Represents a GPU buffer from OpenGL.
 */
typedef struct gas_gl_buffer {
    /**< Functions needed for buffers. */
    gas_gl_buffer_funcs* funcs;

    /**< OpenGL id of buffer. */
    GLuint id;
    /**< Type of buffer. For example, SSBO, UBO, VBO, etc. */
    GLenum type;
    /**< Usage of buffer. Passed to OpenGL to determine parameters such as memory placement. */
    GLenum usage;
    /**< Size of buffer to allocate on GPU. */
    size_t size;
} gas_gl_buffer;

/**
 * @brief Creates and allocates a buffer on the GPU of a certain type and size.
 *
 * @param[in] type The type of buffer to create. For example, VBO, SSBO, etc.
 * @param[in] size The size to allocate for the buffer in bytes.
 * @param[in] usage The usage flag passed to OpenGL.
 * @param[in] funcs The functions to use for buffers.
 * @return The created buffer.
 *
 * @warning Must be deleted after use by gas_gl_delete_buffer.
 * @see gas_gl_delete_buffer
 */
gas_gl_buffer gas_gl_create_buffer(GLenum type, size_t size, GLenum usage, gas_gl_buffer_funcs* funcs);

/**
 * @brief Deletes a buffer from OpenGL and GPU memory.
 *
 * @param[in] buffer The buffer to delete.
 */
void gas_gl_delete_buffer(gas_gl_buffer* buffer);

/**
 * @brief Binds a buffer to its type.
 *
 * @param[in] buffer The buffer to bind.
 */
void gas_gl_bind_buffer(gas_gl_buffer* buffer);

void gas_gl_bind_buffer_base(gas_gl_buffer* buffer, size_t point);

/**
 * @brief Maps a buffer into a pointer that can be read like any other.
 *
 * @param[in] buffer The buffer whose contents will be mapped.
 * @param[in] off The offset to start reading from in bytes.
 * @param[in] size The amount of data to read in bytes.
 * @param[in] access OpenGL bitfield of what permissions are required.
 * @return A pointer to the memory that was mapped.
 *
 * @warning Memory must be unmapped with gas_gl_unmap_buffer.
 * @see gas_gl_unmap_buffer
 */
void* gas_gl_map_buffer(gas_gl_buffer* buffer, size_t off, size_t size, GLbitfield access);

/**
 * @brief Unmaps the memory from a mapped buffer.
 *
 * @param[in] buffer The buffer whose memory should be unmapped.
 */
void gas_gl_unmap_buffer(gas_gl_buffer* buffer);

#endif
