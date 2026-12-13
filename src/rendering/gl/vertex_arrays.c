#include "../../../include/rendering/gl/vertex_arrays.h"

#define X(type, name) funcs.name = (type)eglGetProcAddress(#name);

gas_gl_vertex_array_funcs gas_gl_discover_vertex_array_funcs() {
    gas_gl_vertex_array_funcs funcs = {0};

    _GAS_GL_VERTEX_ARRAY_FUNC_LIST(X)

    return funcs;
}

#undef X

gas_gl_vertex_array gas_gl_create_vertex_array(gas_gl_vertex_array_funcs* funcs) {
    gas_gl_vertex_array array = { .funcs = funcs };

    funcs->glGenVertexArrays(1, &array.id);

    return array;
}

void gas_gl_delete_vertex_array(gas_gl_vertex_array* array) {
    array->funcs->glDeleteVertexArrays(1, &array->id);
}

void gas_gl_bind_vertex_array(gas_gl_vertex_array* array) {
    array->funcs->glBindVertexArray(array->id);
}

void gas_gl_vertex_array_add_attrib(gas_gl_vertex_array* array, GLenum type, size_t amount, size_t stride) {
    gas_gl_bind_vertex_array(array);

    array->funcs->glVertexAttribPointer(array->current_attrib, amount, type, GL_FALSE, stride, (void*)array->current_off);
    array->funcs->glEnableVertexAttribArray(array->current_attrib++);

    array->current_off += stride;
}
