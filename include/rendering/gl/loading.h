#ifndef _GAS_INCLUDE_RENDERING_GL_LOADING_H
#define _GAS_INCLUDE_RENDERING_GL_LOADING_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <EGL/egl.h>
#include <EGL/eglext.h>
#include <GLES3/gl32.h>
#include <GLES2/gl2ext.h>
#include "../drm/drm.h"

#define _GAS_GL_CONTEXT_FUNC_LIST(X) \
    X(PFNGLGENTEXTURESPROC, glGenTextures) \
    X(PFNGLBINDTEXTUREPROC, glBindTexture) \
    X(PFNGLEGLIMAGETARGETTEXTURE2DOESPROC, glEGLImageTargetTexture2DOES) \
    X(PFNGLGENFRAMEBUFFERSPROC, glGenFramebuffers) \
    X(PFNGLBINDFRAMEBUFFERPROC, glBindFramebuffer) \
    X(PFNGLFRAMEBUFFERTEXTURE2DPROC, glFramebufferTexture2D) \
    X(PFNGLTEXPARAMETERIPROC, glTexParameteri) \
    X(PFNEGLCREATEIMAGEKHRPROC, eglCreateImageKHR) \
    X(PFNGLFENCESYNCPROC, glFenceSync) \
    X(PFNGLFLUSHPROC, glFlush) \
    X(PFNGLCLIENTWAITSYNCPROC, glClientWaitSync) \
    X(PFNGLDELETESYNCPROC, glDeleteSync) \
    X(PFNGLDELETEFRAMEBUFFERSPROC, glDeleteFramebuffers) \
    X(PFNGLDELETETEXTURESPROC, glDeleteTextures) \
    X(PFNEGLDESTROYIMAGEKHRPROC, eglDestroyImageKHR)

#define X(type, name) type name;

/**
 * @struct gas_gl_context_funcs
 * @brief Every function required for creating an OpenGL context.
*/
typedef struct gas_gl_context_funcs {
    _GAS_GL_CONTEXT_FUNC_LIST(X)
} gas_gl_context_funcs;

#undef X

/**
 * @brief Loads every function required for context creation.
 *
 * @return The loaded context functions.
*/
gas_gl_context_funcs gas_gl_discover_context_funcs();

/**
 * @struct gas_gl_context
 * @brief The context where OpenGL ES is loaded.
*/
typedef struct gas_gl_context {
    /**< Function used for the context. */
    gas_gl_context_funcs funcs;

    /**< EGL display manager. */
    EGLDisplay egl;
    /**< Chosen EGL config. */
    EGLConfig config;
    /**< EGL context used to load OpenGL ES. */
    EGLContext ctx;

    /**< EGL images created for GBM buffer objects. */
    EGLImageKHR* images;
    /**< OpenGL textures from EGL images. */
    GLuint* textures;
    /**< OpenGL framebuffers from textures, used to be rendered into. */
    GLuint* fbos;

    /**< DRM context used in the OpenGL context. */
    gas_drm_buffer* drm;

    /**< True if EGL was fully initialized. */
    bool egl_initialized;
} gas_gl_context;

/**
 * @brief Creates an OpenGL ES context.
 *
 * @warning Context must be deleted with gas_gl_delete_context.
 * @see gas_gl_delete_context
 *
 * @param[in] drm The DRM context to use in the OpenGL context.
 * @return The created OpenGL ES context loaded with EGL.
*/
gas_gl_context gas_gl_create_context(gas_drm_buffer* drm);

/**
 * @brief Displays what OpenGL rendered to the screen.
 *
 * @param[in] ctx The context used to load OpenGL.
*/
void gas_gl_swap_buffers(gas_gl_context* ctx);

/**
 * @brief Deletes an OpenGL ES context.
 *
 * @warning Context and any objects associated with it must never be used again.
 *
 * @param[in] ctx The OpenGL ES context to delete.
*/
void gas_gl_delete_context(gas_gl_context* ctx);

#endif
