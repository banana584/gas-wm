#include "../../../include/rendering/gl/vertex_arrays.h"

#define X(type, name) funcs.name = (type)eglGetProcAddress(#name);

gas_gl_vertex_array_funcs gas_gl_discover_vertex_array_funcs() {
    gas_gl_vertex_array_funcs funcs = {0};

    _GAS_GL_VERTEX_ARRAY_FUNC_LIST(X)

    return funcs;
}

#undef X

gas_gl_vertex_array gas_gl_create_vertex_array(gas_gl_vertex_array_funcs* funcs, gas_gl_vertex_layout* layout) {
    gas_gl_vertex_array array = { .funcs = funcs };

    funcs->glGenVertexArrays(1, &array.id);

    gas_gl_bind_vertex_array(&array);

    for (size_t i = 0; i < layout->attribute_count; i++) {
	gas_gl_vertex_attribute attrib = layout->attributes[i];

	funcs->glVertexAttribPointer(attrib.location, attrib.amount, attrib.type, GL_FALSE, layout->stride, (void*)attrib.off);
	funcs->glEnableVertexAttribArray(attrib.location);
    }

    return array;
}

void gas_gl_delete_vertex_array(gas_gl_vertex_array* array) {
    array->funcs->glDeleteVertexArrays(1, &array->id);
}

void gas_gl_bind_vertex_array(gas_gl_vertex_array* array) {
    array->funcs->glBindVertexArray(array->id);
}

/*
void gas_gl_vertex_array_add_attrib(gas_gl_vertex_array* array, gas_gl_vertex_attribute* attrib) {
    gas_gl_bind_vertex_array(array);

    array->funcs->glVertexAttribPointer(attrib->location, attrib->amount, attrib->type, GL_FALSE, attrib->stride, (void*)attrib->off);
    array->funcs->glEnableVertexAttribArray(attrib->location);
}
*/
