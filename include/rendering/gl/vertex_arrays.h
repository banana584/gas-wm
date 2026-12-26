#ifndef _GAS_INCLUDE_RENDERING_GL_VERTEX_ARRAYS_H
#define _GAS_INCLUDE_RENDERING_GL_VERTEX_ARRAYS_H

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <stdbool.h>
#include <unistd.h>
#include <EGL/egl.h>
#include <GLES3/gl32.h>
#include <GLES2/gl2ext.h>

#define _GAS_GL_VERTEX_ARRAY_FUNC_LIST(X) \
    X(PFNGLGENVERTEXARRAYSPROC, glGenVertexArrays) \
    X(PFNGLDELETEVERTEXARRAYSPROC, glDeleteVertexArrays) \
    X(PFNGLBINDVERTEXARRAYPROC, glBindVertexArray) \
    X(PFNGLVERTEXATTRIBPOINTERPROC, glVertexAttribPointer) \
    X(PFNGLENABLEVERTEXATTRIBARRAYPROC, glEnableVertexAttribArray)

#define X(type, name) type name;

/**
 * @struct gas_gl_vertex_array_funcs
 * @brief Represents every function required for vertex arrays.
*/
typedef struct gas_gl_vertex_array_funcs {
    _GAS_GL_VERTEX_ARRAY_FUNC_LIST(X)
} gas_gl_vertex_array_funcs;

#undef X

/**
 * @brief Loads every vertex array function.
 *
 * @return The loaded vertex array functions.
*/
gas_gl_vertex_array_funcs gas_gl_discover_vertex_array_funcs();

/**
 * @struct gas_gl_vertex_array
 * @brief Describes a vertex array used to descrive layout of the vertex buffer.
 */
typedef struct gas_gl_vertex_array {
    /**< The vertex array functions required. */
    gas_gl_vertex_array_funcs* funcs;

    /**< OpenGL id of vertex array. */
    GLuint id;
} gas_gl_vertex_array;

typedef struct gas_gl_vertex_attribute {
    GLenum type;
    size_t amount;
    size_t location;
    size_t off;
} gas_gl_vertex_attribute;

typedef struct gas_gl_vertex_layout {
    size_t stride;
    size_t attribute_count;

    gas_gl_vertex_attribute* attributes;
} gas_gl_vertex_layout;

/**
 * @brief Creates a new vertex array with no attributes.
 *
 * @param[in] funcs The vertex array functions to use.
 * @return The created vertex array.
 *
 * @warning Vertex array must be deleted with gas_gl_delete_vertex_array.
 * @see gas_gl_delete_vertex_array.
 */
gas_gl_vertex_array gas_gl_create_vertex_array(gas_gl_vertex_array_funcs* funcs, gas_gl_vertex_layout* layout);

/**
 * @brief Deletes a vertex array from OpenGL.
 *
 * @param[in] array The vertex array to delete.
 */
void gas_gl_delete_vertex_array(gas_gl_vertex_array* array);

/**
 * @brief Binds a vertex array as the current in OpenGL.
 *
 * @param[in] array The vertex array to bind.
 */
void gas_gl_bind_vertex_array(gas_gl_vertex_array* array);

/**
 * @brief Adds an attribute to the vertex array.
 *
 * @param[in] array The vertex array to have an attribute added to.
 * @param[in] type The OpenGL type of data. For example, GL_FLOAT.
 * @param[in] amount How many items in the vertex buffer makes 1 element.
 * @param[in] stride How far to step forward to get to the next element.
 */
void gas_gl_vertex_array_add_attrib(gas_gl_vertex_array* array, gas_gl_vertex_attribute* attrib);

#endif
