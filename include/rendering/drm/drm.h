#ifndef _GAS_INCLUDE_RENDERING_DRM_DRM_H
#define _GAS_INCLUDE_RENDERING_DRM_DRM_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <stdint.h>
#include <fcntl.h>
#include <unistd.h>
#include <poll.h>
#include <sys/eventfd.h>
#include <gbm.h>
#include <xf86drm.h>
#include <xf86drmMode.h>
#include "../../events/handler.h"

#ifndef _GAS_DRM_PRIORITY
#define _GAS_DRM_PRIORITY 5
#endif

#ifndef _GAS_DRM_BUFFERS
#define _GAS_DRM_BUFFERS 3
#endif

typedef struct gas_drm_buffer gas_drm_buffer;

/**
 * @typedef gas_drm_render
 * @brief Callback that renders with user-given data.
 *
 * @param[in] drm The drm buffer that is being used to display what will be rendered.
 * @param[in] data User data pointer.
*/
typedef void (*gas_drm_render)(gas_drm_buffer* drm, void* data);

/**
 * @struct gas_drm_buffer
 * @brief DRM context used to render graphics to the monitor.
*/
typedef struct gas_drm_buffer {
    /**< Fd of DRM file used, for example, /dev/dri/card0. */
    int fd;

    /**< GBM device used to allocate buffers. */
    struct gbm_device* gbm;
    /**< Array of allocated buffer objects, of size _GAS_DRM_BUFFERS. */
    struct gbm_bo** bos;
    /**< Array of framebuffer IDs of buffer objects, of size _GAS_DRM_BUFFERS. */
    int* fbs;
    /**< Array of if each buffer object is being displayed, of size _GAS_DRM_BUFFERS. */
    bool* renderings;
    /**< Index of the next buffer object to use. */
    size_t next_bo;

    /**< DRM ID of the selected CRTC. */
    uint32_t crtc_id;
    /**< DRM ID of the selected connector. */
    uint32_t connector_id;
    /**< DRM mode info. */
    drmModeModeInfo mode;

    /**< DRM old CRTC used to restore previous state. */
    drmModeCrtc* old_crtc;

    /**< Rendering callback for when the buffer is dirty. */
    gas_drm_render render;
    /**< User data passed to render callback. */
    void* user;

    /**< Event client for getting notified when the buffer is dirty. */
    gas_event_client* events;

    /**< If the monitor has been modeset with KMS. */
    bool modeset;
    /**< If the DRM buffer is fully initialized not counting modesetting. */
    bool initialized;
} gas_drm_buffer;

/**
 * @brief Creates a DRM buffer to render to the monitor with.
 *
 * @param[in] path The path of the render node to use, such as /dev/dri/card0.
 * @param[in] render The rendering callback to use when the buffer is dirty.
 * @param[in] user A pointer to a piece of data given to the render callback.
 * @param[in] handler The event handler to attach the buffer to.
 * @return The allocated DRM buffer.
*/
gas_drm_buffer* gas_drm_create_buffer(char* path, gas_drm_render render, void* user, gas_event_handler* handler);

/**
 * @brief Marks a DRM buffer as dirty (dirty means needs to be displayed again).
 *
 * @param[in] buffer The buffer to mark as dirty.
*/
void gas_drm_dirty_buffer(gas_drm_buffer* buffer);

/**
 * @brief Displays a buffer immediately, is typically not used directly but by the event loop.
 *
 * @param[in] buffer The buffer to display to the montior.
*/
void gas_drm_show_buffer(gas_drm_buffer* buffer);

/**
 * @brief Deletes a DRM buffer and restores original mode.
 *
 * @param[in] buffer The buffer to delete.
*/
void gas_drm_delete_buffer(gas_drm_buffer* buffer);

#endif
