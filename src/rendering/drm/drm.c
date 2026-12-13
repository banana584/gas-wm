#include "../../../include/rendering/drm/drm.h"

static bool init_kms(gas_drm_buffer* buffer) {
    drmModeRes* resources = drmModeGetResources(buffer->fd);

    if (!resources) return false;

    bool found = false;

    for (int i = 0; i < resources->count_connectors; i++) {
	drmModeConnector* connector = drmModeGetConnector(buffer->fd, resources->connectors[i]);

	if (!connector) continue;

	if (connector->connection != DRM_MODE_CONNECTED || connector->count_modes == 0) {
	    drmModeFreeConnector(connector);
	    continue;
	}

	drmModeEncoder* encoder = NULL;

	for (int j = 0; j < connector->count_encoders; j++) {
	    encoder = drmModeGetEncoder(buffer->fd, connector->encoders[j]);

	    if (encoder) break;
	}

	if (!encoder) {
	    drmModeFreeConnector(connector);
	    continue;
	}

	uint32_t crtc_id = 0;

	if (encoder->crtc_id) {
	    crtc_id = encoder->crtc_id;
	} else {
	    for (int j = 0; j < resources->count_crtcs && j < 32; j++) {
		if (encoder->possible_crtcs & (1u << j)) {
		    crtc_id = resources->crtcs[j];
		    break;
		}
	    }
	}

	if (!crtc_id) {
	    drmModeFreeEncoder(encoder);
	    drmModeFreeConnector(connector);
	    continue;
	}

	int mode_index = 0;

	for (int j = 0; j < connector->count_modes; j++) {
	    if (connector->modes[j].type & DRM_MODE_TYPE_PREFERRED) {
		mode_index = j;
		break;
	    }
	}

	buffer->connector_id = connector->connector_id;
	buffer->crtc_id = crtc_id;
	buffer->mode = connector->modes[mode_index];

	buffer->old_crtc = drmModeGetCrtc(buffer->fd, crtc_id);

	found = buffer->old_crtc != NULL;

	drmModeFreeEncoder(encoder);
	drmModeFreeConnector(connector);

	if (found) break;
    }

    drmModeFreeResources(resources);

    return found;
}

static void restore_crtc(gas_drm_buffer* buffer) {
    drmModeCrtc* old = buffer->old_crtc;
    
    if (old->mode_valid) {
	drmModeSetCrtc(buffer->fd, old->crtc_id, old->buffer_id, old->x, old->y, &buffer->connector_id, 1, &old->mode);
    } else {
	drmModeSetCrtc(buffer->fd, old->crtc_id, 0, 0, 0, NULL, 0, NULL);
    }
}

static uint32_t get_fb(gas_drm_buffer* buffer, struct gbm_bo* bo) {
    uint32_t fb_id = 0;

    uint32_t handles[4] = {0};
    uint32_t strides[4] = {0};
    uint32_t offsets[4] = {0};

    uint32_t format = gbm_bo_get_format(bo);

    handles[0] = gbm_bo_get_handle(bo).u32;
    strides[0] = gbm_bo_get_stride(bo);

    drmModeAddFB2(buffer->fd, gbm_bo_get_width(bo), gbm_bo_get_height(bo), format, handles, strides, offsets, &fb_id, 0);

    return fb_id;
}

static void page_flip_handler(int fd, unsigned int sequence, unsigned int tv_sec, unsigned int tv_nsec, void* user_data) {
    (void)fd;
    (void)sequence;
    (void)tv_sec;
    (void)tv_nsec;

    bool* rendering = (bool*)user_data;
    *rendering = false;
}

static void read_callback(gas_event_handler* handler, gas_event_client* client) {
    (void)handler;

    uint64_t data = 0;
    read(client->self, &data, sizeof(data));

    gas_drm_buffer* buffer = client->data;

    buffer->render(buffer, buffer->user);

    gas_drm_show_buffer(buffer);
}

gas_drm_buffer* gas_drm_create_buffer(char* path, gas_drm_render render, void* user, gas_event_handler* handler) {
    gas_drm_buffer* buffer = (gas_drm_buffer*)malloc(sizeof(gas_drm_buffer));
    memset(buffer, 0, sizeof(gas_drm_buffer));

    buffer->fd = open(path, O_RDWR);
    if (buffer->fd < 0) {
	perror("open");
	goto fail;
    }

    if (drmSetClientCap(buffer->fd, DRM_CLIENT_CAP_UNIVERSAL_PLANES, 1) != 0) {
	perror("drmSetClientCap");
	goto fail;
    }

    if (drmSetClientCap(buffer->fd, DRM_CLIENT_CAP_ATOMIC, 1) != 0) {
	perror("drmSetClientCap");
	goto fail;
    }

    init_kms(buffer);

    buffer->gbm = gbm_create_device(buffer->fd);
    if (!buffer->gbm) {
	fprintf(stderr, "gbm_create_device failed");
	goto fail;
    }
   
    buffer->bos = (struct gbm_bo**)malloc(sizeof(struct gbm_bo*) * _GAS_DRM_BUFFERS);
    buffer->fbs = (int*)malloc(sizeof(int) * _GAS_DRM_BUFFERS);
    buffer->renderings = (bool*)malloc(sizeof(bool) * _GAS_DRM_BUFFERS);
    for (size_t i = 0; i < _GAS_DRM_BUFFERS; i++) {
	buffer->bos[i] = gbm_bo_create(buffer->gbm, buffer->mode.hdisplay, buffer->mode.vdisplay, GBM_FORMAT_XRGB8888, GBM_BO_USE_SCANOUT | GBM_BO_USE_RENDERING);
	buffer->fbs[i] = get_fb(buffer, buffer->bos[i]);
	buffer->renderings[i] = false;
    }

    buffer->events = (gas_event_client*)malloc(sizeof(gas_event_client));
    buffer->events->self = eventfd(0, EFD_NONBLOCK | EFD_CLOEXEC);
    buffer->events->read = read_callback;
    buffer->events->destroy = (gas_event_destroy)gas_drm_delete_buffer;
    buffer->events->priority = _GAS_DRM_PRIORITY;
    buffer->events->data = buffer;
    gas_events_add_client(handler, buffer->events);

    buffer->render = render;
    buffer->user = user;

    buffer->initialized = true;

    return buffer;

fail:
    gas_drm_delete_buffer(buffer);

    return NULL;
}

void gas_drm_dirty_buffer(gas_drm_buffer* buffer) {
    uint64_t data = 1;
    write(buffer->events->self, &data, sizeof(data));
}

void gas_drm_show_buffer(gas_drm_buffer* buffer) {
    drmEventContext event = {
	.version = DRM_EVENT_CONTEXT_VERSION,
	.page_flip_handler = page_flip_handler
    };
    size_t idx = buffer->next_bo - 1;
    if (idx == (size_t)-1) idx = _GAS_DRM_BUFFERS - 1;
    while (buffer->renderings[idx]) {
	struct pollfd pfd = {
	    .fd = buffer->fd,
	    .events = POLLIN
	};

	poll(&pfd, 1, -1);

	if (pfd.revents & POLLIN) {
	    drmHandleEvent(buffer->fd, &event);
	}
    }

    uint32_t fb_id = buffer->fbs[buffer->next_bo];

    if (!buffer->modeset) {
	drmModeSetCrtc(buffer->fd, buffer->crtc_id, fb_id, 0, 0, &buffer->connector_id, 1, &buffer->mode);

	buffer->modeset = true;
    } else {
	buffer->renderings[buffer->next_bo] = true;
	drmModePageFlip(buffer->fd, buffer->crtc_id, fb_id, DRM_MODE_PAGE_FLIP_EVENT, &buffer->renderings[buffer->next_bo]);
    }

    buffer->next_bo = (buffer->next_bo + 1) % _GAS_DRM_BUFFERS;
}

void gas_drm_delete_buffer(gas_drm_buffer* buffer) {
    if (buffer->modeset && buffer->old_crtc) restore_crtc(buffer);

    for (size_t i = 0; i < _GAS_DRM_BUFFERS; i++) {
	drmModeRmFB(buffer->fd, buffer->fbs[i]);
	gbm_bo_destroy(buffer->bos[i]);
    }
    free(buffer->fbs);
    free(buffer->bos);
    free(buffer->renderings);

    if (buffer->gbm) gbm_device_destroy(buffer->gbm);

    if (buffer->old_crtc) drmModeFreeCrtc(buffer->old_crtc);

    if (buffer->fd >= 0) close(buffer->fd);

    buffer->fd = -1;

    free(buffer);
}
