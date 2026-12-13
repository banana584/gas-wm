#include "../../../include/rendering/gl/loading.h"

#define X(type, name) funcs.name = (type)eglGetProcAddress(#name);

gas_gl_context_funcs gas_gl_discover_context_funcs() {
    gas_gl_context_funcs funcs = {0};

    _GAS_GL_CONTEXT_FUNC_LIST(X)

    return funcs;
}

#undef X

gas_gl_context gas_gl_create_context(gas_drm_buffer* drm) {
    gas_gl_context ctx = { .drm = drm };

    PFNEGLGETPLATFORMDISPLAYEXTPROC get_platform_display = (PFNEGLGETPLATFORMDISPLAYEXTPROC)eglGetProcAddress("eglGetPlatformDisplayEXT");
    
    ctx.egl = get_platform_display(EGL_PLATFORM_GBM_KHR, drm->gbm, NULL);
    if (ctx.egl == EGL_NO_DISPLAY) {
        fprintf(stderr, "eglGetPlatformDisplay failed 0x%x\n", eglGetError());
	goto fail;
    }

    EGLint major, minor;
    if (!eglInitialize(ctx.egl, &major, &minor)) {
        fprintf(stderr, "eglInitialize failed 0x%x\n", eglGetError());
	goto fail;
    }

    const EGLint config_attribs[] = {
        EGL_RENDERABLE_TYPE, EGL_OPENGL_ES3_BIT_KHR,

        EGL_RED_SIZE, 8,
        EGL_GREEN_SIZE, 8,
        EGL_BLUE_SIZE, 8,
        EGL_ALPHA_SIZE, 8,

        EGL_NONE
    };

    EGLConfig config;
    EGLint num_configs;

    if (!eglChooseConfig(ctx.egl, config_attribs, &config, 1, &num_configs) || num_configs == 0) {
        fprintf(stderr, "eglChooseConfig failed 0x%x\n", eglGetError());
	goto fail;
    }
    ctx.config = config;

    if (!eglBindAPI(EGL_OPENGL_ES_API)) {
	fprintf(stderr, "eglBindAPI failed 0x%x\n", eglGetError());
	goto fail;
    }

    const EGLint context_attribs[] = {
        EGL_CONTEXT_MAJOR_VERSION_KHR, 3,
        EGL_CONTEXT_MINOR_VERSION_KHR, 2,
        
        EGL_NONE
    };

    ctx.ctx = eglCreateContext(ctx.egl, config, EGL_NO_CONTEXT, context_attribs);
    if (ctx.ctx == EGL_NO_CONTEXT) {
        fprintf(stderr, "eglCreateContext failed 0x%x\n", eglGetError());
	goto fail;
    }

    if (!eglMakeCurrent(ctx.egl, EGL_NO_SURFACE, EGL_NO_SURFACE, ctx.ctx)) {
	fprintf(stderr, "eglMakeCurrent failed 0x%x\n", eglGetError());
	goto fail;
    }

    ctx.funcs = gas_gl_discover_context_funcs();

    ctx.images = (EGLImageKHR*)malloc(sizeof(EGLImageKHR) * _GAS_DRM_BUFFERS);
    ctx.textures = (GLuint*)malloc(sizeof(GLuint) * _GAS_DRM_BUFFERS);
    ctx.fbos = (GLuint*)malloc(sizeof(GLuint) * _GAS_DRM_BUFFERS);

    for (size_t i = 0; i < _GAS_DRM_BUFFERS; i++) {
	int fd = gbm_bo_get_fd(drm->bos[i]);
	uint32_t stride = gbm_bo_get_stride(drm->bos[i]);
	uint32_t format = gbm_bo_get_format(drm->bos[i]);

	EGLint attrs[] = {
	    EGL_WIDTH, drm->mode.hdisplay,
	    EGL_HEIGHT, drm->mode.vdisplay,
	    EGL_LINUX_DRM_FOURCC_EXT, format,
	    EGL_DMA_BUF_PLANE0_FD_EXT, fd,
	    EGL_DMA_BUF_PLANE0_OFFSET_EXT, 0,
	    EGL_DMA_BUF_PLANE0_PITCH_EXT, stride,
	    EGL_NONE
	};

	ctx.funcs.glGenTextures(1, &ctx.textures[i]);

	ctx.funcs.glBindTexture(GL_TEXTURE_2D, ctx.textures[i]);

	ctx.funcs.glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
	ctx.funcs.glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
	ctx.funcs.glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
	ctx.funcs.glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

	ctx.images[i] = ctx.funcs.eglCreateImageKHR(ctx.egl, EGL_NO_CONTEXT, EGL_LINUX_DMA_BUF_EXT, NULL, attrs);

	ctx.funcs.glEGLImageTargetTexture2DOES(GL_TEXTURE_2D, (GLeglImageOES)ctx.images[i]);

	ctx.funcs.glGenFramebuffers(1, &ctx.fbos[i]);
	ctx.funcs.glBindFramebuffer(GL_FRAMEBUFFER, ctx.fbos[i]);

	ctx.funcs.glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, ctx.textures[i], 0);

	close(fd);
    }

    ctx.egl_initialized = true;

    return ctx;

fail:
    gas_gl_delete_context(&ctx);

    return ctx;
}

void gas_gl_swap_buffers(gas_gl_context* ctx) {
    GLsync fence = ctx->funcs.glFenceSync(GL_SYNC_GPU_COMMANDS_COMPLETE, 0);

    ctx->funcs.glFlush();

    ctx->funcs.glClientWaitSync(fence, GL_SYNC_FLUSH_COMMANDS_BIT, GL_TIMEOUT_IGNORED);

    ctx->funcs.glDeleteSync(fence);

    gas_drm_dirty_buffer(ctx->drm);
}

void gas_gl_delete_context(gas_gl_context* ctx) {
    if (!ctx) return;

    for (size_t i = 0; i < _GAS_DRM_BUFFERS; i++) {
	if (ctx->fbos[i]) ctx->funcs.glDeleteFramebuffers(1, &ctx->fbos[i]);
	if (ctx->textures[i]) ctx->funcs.glDeleteTextures(1, &ctx->textures[i]);
	if (ctx->images[i] != EGL_NO_IMAGE_KHR) ctx->funcs.eglDestroyImageKHR(ctx->egl, ctx->images[i]);
    }
    free(ctx->fbos);
    free(ctx->textures);
    free(ctx->images);

    if (ctx->egl != EGL_NO_DISPLAY) {
	eglMakeCurrent(ctx->egl, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT);

	if (ctx->ctx != EGL_NO_CONTEXT) eglDestroyContext(ctx->egl, ctx->ctx);

	if (ctx->egl_initialized) eglTerminate(ctx->egl);
    }

    memset(ctx, 0, sizeof(*ctx));

    ctx->egl = EGL_NO_DISPLAY;
    ctx->ctx = EGL_NO_CONTEXT;
}
