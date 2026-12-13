#include "../../../include/rendering/gl/drawing.h"

#define X(type, name) funcs.name = (type)eglGetProcAddress(#name);

gas_gl_draw_funcs gas_gl_discover_draw_funcs() {
    gas_gl_draw_funcs funcs = {0};

    _GAS_GL_DRAW_FUNC_LIST(X)

    return funcs;
}

#undef X

void gas_gl_set_clear(float r, float g, float b, float a, gas_gl_draw_funcs* funcs) {
    funcs->glClearColor(r, g, b, a);
}

void gas_gl_clear(gas_gl_draw_funcs* funcs) {
    funcs->glClear(GL_COLOR_BUFFER_BIT);
}

void gas_gl_begin_rendering(gas_gl_context* ctx, gas_gl_draw_funcs* funcs) {
    ctx->funcs.glBindFramebuffer(GL_FRAMEBUFFER, ctx->fbos[ctx->drm->next_bo]);
    funcs->glViewport(0, 0, ctx->drm->mode.hdisplay, ctx->drm->mode.vdisplay);
}

void gas_gl_draw(size_t start, size_t count, gas_gl_draw_funcs* funcs) {
    funcs->glDrawArrays(GL_TRIANGLES, start, count);
}

void gas_gl_draw_indexed(size_t count, size_t offset, gas_gl_draw_funcs* funcs) {
    funcs->glDrawElements(GL_TRIANGLES, count, GL_UNSIGNED_INT, (void*)offset);
}
