#include "../../../include/rendering/gl/buffers.h"

#define X(type, name) funcs.name = (type)eglGetProcAddress(#name);

gas_gl_buffer_funcs gas_gl_discover_buffer_funcs() {
    gas_gl_buffer_funcs funcs = {0};

    _GAS_GL_BUFFER_FUNC_LIST(X)

    return funcs;
}

#undef X

gas_gl_buffer gas_gl_create_buffer(GLenum type, size_t size, GLenum usage, gas_gl_buffer_funcs* funcs) {
    gas_gl_buffer buffer = { .type = type, .usage = usage, .size = size, .funcs = funcs };

    funcs->glGenBuffers(1, &buffer.id);
    gas_gl_bind_buffer(&buffer);

    funcs->glBufferData(buffer.type, size, NULL, usage);

    return buffer;
}

void gas_gl_delete_buffer(gas_gl_buffer* buffer) {
    buffer->funcs->glDeleteBuffers(1, &buffer->id);
}

void gas_gl_bind_buffer(gas_gl_buffer* buffer) {
    buffer->funcs->glBindBuffer(buffer->type, buffer->id);
}

void gas_gl_bind_buffer_base(gas_gl_buffer* buffer, size_t point) {
    buffer->funcs->glBindBufferBase(buffer->type, point, buffer->id);
}

void* gas_gl_map_buffer(gas_gl_buffer* buffer, size_t off, size_t size, GLbitfield access) {
    gas_gl_bind_buffer(buffer);

    return buffer->funcs->glMapBufferRange(buffer->type, off, size, access);
}

void gas_gl_unmap_buffer(gas_gl_buffer* buffer) {
    buffer->funcs->glUnmapBuffer(buffer->type);
}
