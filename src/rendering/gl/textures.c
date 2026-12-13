#include "../../../include/rendering/gl/textures.h"

#define X(type, name) funcs.name = (type)eglGetProcAddress(#name);

gas_gl_texture_funcs gas_gl_discover_texture_funcs() {
    gas_gl_texture_funcs funcs = {0};

    _GAS_GL_TEXTURE_FUNC_LIST(X)

    return funcs;
}

#undef X

gas_gl_texture gas_gl_create_texture(GLint wrap, GLint filter, size_t width, size_t height, gas_gl_texture_funcs* funcs) {
    gas_gl_texture tex = { .width = width, .height = height, .funcs = funcs };

    funcs->glGenTextures(1, &tex.id);
    funcs->glBindTexture(GL_TEXTURE_2D, tex.id);

    funcs->glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, wrap);
    funcs->glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, wrap);
    funcs->glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, filter);
    funcs->glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, filter);

    funcs->glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, width, height, 0, GL_RGBA8, GL_UNSIGNED_BYTE, NULL);
    funcs->glGenerateMipmap(GL_TEXTURE_2D);

    return tex;
}

void gas_gl_delete_texture(gas_gl_texture* texture) {
    texture->funcs->glDeleteTextures(1, &texture->id);
}

void gas_gl_bind_texture_read(gas_gl_texture* texture, GLenum unit) {
    texture->funcs->glActiveTexture(unit);
    texture->funcs->glBindTexture(GL_TEXTURE_2D, texture->id);
}

void gas_gl_bind_texture_write(gas_gl_texture* texture, size_t unit) {
    texture->funcs->glBindTexture(GL_TEXTURE_2D, texture->id);
    texture->funcs->glBindImageTexture(unit, texture->id, 0, GL_FALSE, 0, GL_WRITE_ONLY, GL_RGBA8);
}

void gas_gl_update_subtexture(gas_gl_texture* texture, size_t width, size_t height, size_t xoff, size_t yoff, uint8_t* data) {
    texture->funcs->glBindTexture(GL_TEXTURE_2D, texture->id);
    texture->funcs->glTexSubImage2D(GL_TEXTURE_2D, 0, xoff, yoff, width, height, GL_RGBA8, GL_UNSIGNED_BYTE, data);
}
