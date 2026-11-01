//
// Created by jkoch on 7/31/26.
// Based off of Benjamin Franzke's simple-shm.c
//
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wayland-client.h>
#include <sys/mman.h>
#include "os-compatibility.h"

#include <unistd.h>
#include <errno.h>

#include "xdg-shell-client-protocol.h"
#include "xdg-decoration-unstable-v1-client-protocol.h"
#include "wlr-layer-shell-unstable-v1-client-protocol.h"
#include "wlr-foreign-toplevel-management-unstable-v1-client-protocol.h"

#define ARRAY_SIZE(array) (sizeof(array) / sizeof(array[0]))
#define FMT(fmt, bpp, r, g, b, a) { WL_SHM_FORMAT_ ## fmt, #fmt, bpp, { r, g, b, a } }

int max_buffers = 2;

typedef enum {
    WINDOW_MODE_XDG,
    WINDOW_MODE_LAYER
} window_mode_t;


struct strandwl_window;

struct format {
    uint32_t code;
    const char *string;
    int bpp;
    uint64_t color[4];
};

struct strandwl_display {
    struct wl_display *display;
    struct wl_registry *registry;
    struct wl_compositor *compositor;
    struct zwlr_layer_shell_v1 *layer_shell;
    struct xdg_wm_base *wm_base;
    struct wl_seat *seat;
    struct wl_keyboard *keyboard;
    struct wl_shm *shm;
    struct zxdg_decoration_manager_v1 *decoration_manager;
    const struct format *format;
    bool has_format;
    struct strandwl_window *window;

    void *user_data;

    bool ftm_available;
    uint32_t ftm_id;

    struct zwlr_foreign_toplevel_manager_v1 *foreign_toplevel_manager;


    const struct wl_pointer_listener *pointer_listener;
    const struct wl_keyboard_listener *keyboard_listener;
};
struct strandwl_buffer {
    struct strandwl_window *window;
    struct wl_buffer *buffer;
    void *shm_data;
    int busy;
    int width, height;
    size_t size;	/* width * 4 * height */
    struct wl_list buffer_link; /** window::buffer_list */
};


struct strandwl_foreign_toplevel {
    struct strandwl_window *window; // Link back to window to access user callbacks!
    char *title;
    char *app_id;
    struct zwlr_foreign_toplevel_handle_v1 *handle;
    struct zwlr_foreign_toplevel_handle_v1_listener *handle_listener;
    bool closed;
    void *data;
};

struct strandwl_listener {
    void (*draw)(void *data, struct strandwl_buffer *buffer, int width, int height);

    // FTM callbacks
    void (*on_new_toplevel)(void *data, struct strandwl_foreign_toplevel *toplevel);
    void (*on_title_change)(void *data, struct strandwl_foreign_toplevel *toplevel, const char *new_title);
    void (*on_app_id_change)(void *data, struct strandwl_foreign_toplevel *toplevel, const char *new_app_id);
    void (*on_toplevel_closed)(void *data, struct strandwl_foreign_toplevel *toplevel);
    void (*on_toplevel_done)(void *data, struct strandwl_foreign_toplevel *toplevel); // Initial state done
};



struct strandwl_window {
    struct strandwl_display *display;
    int width, height;
    int init_width, init_height;
    struct wl_surface *surface;

    window_mode_t mode;
    uint32_t anchor;

    struct xdg_surface *xdg_surface;
    struct xdg_toplevel *xdg_toplevel;
    struct zxdg_toplevel_decoration_v1 *decoration;
    struct zwlr_layer_surface_v1 *layer_surface;
    struct wl_list buffer_list;
    struct strandwl_buffer *prev_buffer;
    struct wl_callback *callback;
    bool wait_for_configure;
    bool maximized;
    bool fullscreen;
    bool needs_update_buffer;
    enum zwlr_layer_shell_v1_layer layer;
    int running;
    char *app_id;
    char *title;
    struct zwlr_foreign_toplevel_handle_v1_listener *foreign_toplevel_handle_listener;
    const struct strandwl_listener *listener;

};


static void redraw(void *data, struct wl_callback *callback, uint32_t time);

const struct format shm_formats[] = {
    FMT(ARGB8888,      32, 0xffff0000, 0xff00ff00, 0xff0000ff, 0x7f7f7f7f )
};

static struct strandwl_buffer * alloc_buffer(struct strandwl_window *window, int width, int height) {
    struct strandwl_buffer *buffer = calloc(1, sizeof(*buffer));
    buffer->width = width;
    buffer->height = height;

    wl_list_insert(&window->buffer_list, &buffer->buffer_link);

    return buffer;
}

static void destroy_buffer(struct strandwl_buffer *buffer) {
    if (buffer->buffer) {
        wl_buffer_destroy(buffer->buffer);
    }

    munmap(buffer->shm_data, buffer->size);
    wl_list_remove(&buffer->buffer_link);
    free(buffer);

}

static struct strandwl_buffer * pick_free_buffer(struct strandwl_window *window)
{
    struct strandwl_buffer *b;
    struct strandwl_buffer *buffer = NULL;

    wl_list_for_each(b, &window->buffer_list, buffer_link) {
        if (!b->busy) {
            buffer = b;
            break;
        }
    }

    return buffer;
}

static void prune_old_released_buffers(struct strandwl_window *window) {
    struct strandwl_buffer *b, *b_next;

    wl_list_for_each_safe(b, b_next, &window->buffer_list, buffer_link) {
        if (!b->busy && (b->width != window->width || b->height != window->height)) {
            destroy_buffer(b);
        }
    }
}

static void buffer_release(void *data, struct wl_buffer *buffer) {
    struct strandwl_buffer *b = data;

    b->busy = 0;
}

static const struct wl_buffer_listener buffer_listener = {
    buffer_release
};

static int create_shm_buffer(struct strandwl_window *window, struct strandwl_buffer *buffer, const struct format *format) {
    struct wl_shm_pool *pool;
    void *data;
    int width = window->width;
    int height = window->height;
    int stride = width * (format->bpp / 8);
    int size = stride * height;
    struct strandwl_display *display = window->display;

    int fd = os_create_anonymous_file(size);

    if (fd < 0) {
        fprintf(stderr, "failed to create anonymous file: %s\n", strerror(errno));
        return -1;
    }

    data = mmap(NULL, size, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
    if (data == MAP_FAILED) {
        fprintf(stderr, "failed to mmap anonymous file: %s\n", strerror(errno));
        close(fd);
        return -1;
    }

    pool = wl_shm_create_pool(display->shm, fd, size);
    buffer->buffer = wl_shm_pool_create_buffer(pool, 0, width, height, stride, format->code);
    wl_buffer_add_listener(buffer->buffer, &buffer_listener, buffer);
    wl_shm_pool_destroy(pool);
    close(fd);
    buffer->size = size;
    buffer->shm_data = data;

    return 0;
}

static struct strandwl_buffer * window_next_buffer(struct strandwl_window *window) {
    struct strandwl_buffer *buffer = NULL;
    int ret = 0;

    if (window->needs_update_buffer) {
        int i;

        for (i=0; i < max_buffers; i++) {
            alloc_buffer(window, window->width, window->height);
        }

        window->needs_update_buffer = false;

    }

    buffer = pick_free_buffer(window);

    if (!buffer) {
        return NULL;
    }

    if (!buffer->buffer) {
        ret = create_shm_buffer(window, buffer, window->display->format);

        if (ret < 0) {
            return NULL;
        }

        /* paint the padding */
        memset(buffer->shm_data, 0xff,
               window->width * window->height *
               (window->display->format->bpp / 8));
    }

    return buffer;
}

void strandwl_register_listener(struct strandwl_window *window, const struct strandwl_listener *listener, void *user_data) {
    window->listener = listener;
    window->display->user_data = user_data;
}



static void shm_format(void *data, struct wl_shm *wl_shm, uint32_t format) {
    struct strandwl_display *d = data;

    if (format == d->format->code) {
        d->has_format = true;
    }
}

struct wl_shm_listener shm_listener = {
    shm_format
};

static const struct wl_callback_listener frame_listener = {
    redraw,

};


static void seat_capabilities(void *data, struct wl_seat *seat, uint32_t caps) {
    struct strandwl_display *d = data;

    if ((caps & WL_SEAT_CAPABILITY_POINTER) && (d->pointer_listener != NULL)) {
        struct wl_pointer *pointer = wl_seat_get_pointer(seat);
        wl_pointer_add_listener(pointer, d->pointer_listener, d->user_data);
    }
    if ((caps & WL_SEAT_CAPABILITY_KEYBOARD) && (d->keyboard_listener != NULL)) {
        struct wl_keyboard *wl_keyboard = wl_seat_get_keyboard(seat);
        wl_keyboard_add_listener(wl_keyboard, d->keyboard_listener, d->user_data);
    }
}


static const struct wl_seat_listener seat_listener = {
    .capabilities = seat_capabilities
};

static void redraw(void *data, struct wl_callback *callback, uint32_t time) {
    struct strandwl_window *window = data;
    struct strandwl_buffer *buffer;

    prune_old_released_buffers(window);

    buffer = window_next_buffer(window);
    if (!buffer) {
        fprintf(stderr,
            !callback ? "Failed to create the first buffer.\n" :
            "Both buffers busy at redraw(). Server bug?\n");
        abort();
    }

    if (window && window->listener && window->listener->draw) {
        window->listener->draw(window->display->user_data, buffer, window->width, window->height);
    }

    wl_surface_attach(window->surface, buffer->buffer, 0, 0);
    wl_surface_damage(window->surface, 0, 0, window->width, window->height);


    if (callback) {
        wl_callback_destroy(callback);
    }

    window->callback = wl_surface_frame(window->surface);
    wl_callback_add_listener(window->callback, &frame_listener, window);
    wl_surface_commit(window->surface);
    buffer->busy = 1;

}



static void handle_xdg_toplevel_configure(void *data, struct xdg_toplevel *xdg_toplevel, int32_t width, int32_t height, struct wl_array *states) {
    struct strandwl_window *window = data; //xdg will pass our window becuase we registered the pointer before!
    uint32_t *p;

    window->fullscreen = false;
    window->maximized = false;

    wl_array_for_each(p, states) {
        uint32_t state = *p;
        if (state == XDG_TOPLEVEL_STATE_FULLSCREEN) {
            window->fullscreen = true;

        } else if (state == XDG_TOPLEVEL_STATE_MAXIMIZED) {
            window->maximized = true;

        }
    }

    if (width > 0 && height > 0) {
        if (!window->fullscreen && !window->maximized) {
            window->init_width = width;
            window->init_height = height;
        }
        window->width = width;
        window->height = height;
    } else if (!window->fullscreen && !window->maximized) {
        window->width = window->init_width;
        window->height = window->init_height;
    }

    window->needs_update_buffer = true;
}

static void handle_xdg_toplevel_close(void *data, struct xdg_toplevel *xdg_toplevel) {
    struct strandwl_window *window = data;

    window->running = 0;
}

static const struct xdg_toplevel_listener xdg_toplevel_listener = {
    handle_xdg_toplevel_configure,
    handle_xdg_toplevel_close,


};

static void handle_xdg_surface_configure(void *data, struct xdg_surface *surface, uint32_t serial) {
    struct strandwl_window *window = data;
    xdg_surface_ack_configure(surface, serial);
    if (window->wait_for_configure) {
        redraw(window, NULL, 0);
        window->wait_for_configure = false;
    }
}

static const struct xdg_surface_listener xdg_surface_listener = {
    handle_xdg_surface_configure
};

static void xdg_wm_base_ping(void *data, struct xdg_wm_base *shell, uint32_t serial) {
    xdg_wm_base_pong(shell, serial);
}

static const struct xdg_wm_base_listener xdg_wm_base_listener = {
    xdg_wm_base_ping,
};


static void handle_wlr_layer_shell_configure(void *data,  struct zwlr_layer_surface_v1 *layer_surface, uint32_t serial, uint32_t width, uint32_t height) {
    struct strandwl_window *window = data;
    if (width > 0) {
        window->width = width;
        window->needs_update_buffer = true;
    }
    if (height > 0) {
        window->height = height;
        window->needs_update_buffer = true;
    }

    zwlr_layer_surface_v1_ack_configure(layer_surface, serial);
    if (window->wait_for_configure) {
        redraw(window, NULL, 0);
        window->wait_for_configure = false;
    }
}

static const struct zwlr_layer_surface_v1_listener zwlr_layer_surface_v1_listener = {
    .configure = handle_wlr_layer_shell_configure
};

static void foreign_handle_title(void *data, struct zwlr_foreign_toplevel_handle_v1 *handle, const char *title) {
    struct strandwl_foreign_toplevel *sft = data;
    free(sft->title);
    sft->title = strdup(title);

    if (sft->window->listener->on_title_change) {
        sft->window->listener->on_title_change(sft->data, sft, title);
    }

}

static void foreign_handle_appid(void *data, struct zwlr_foreign_toplevel_handle_v1 *handle, const char *app_id) {
    struct strandwl_foreign_toplevel *sft = data;
    free(sft->app_id);
    sft->app_id = strdup(app_id);
    if (sft->window->listener->on_app_id_change) {
        sft->window->listener->on_app_id_change(sft->data, sft, app_id);
    }
}

static void foreign_handle_done(void *data, struct zwlr_foreign_toplevel_handle_v1 *handle) {
    struct strandwl_foreign_toplevel *sft = data;
    if (sft->window->listener->on_toplevel_done) {
        sft->window->listener->on_toplevel_done(sft->data, sft);
    }
}

static void foreign_handle_closed(void *data, struct zwlr_foreign_toplevel_handle_v1 *handle) {
    struct strandwl_foreign_toplevel *sft = data;
    if (sft->window->listener->on_toplevel_closed) {
        sft->window->listener->on_toplevel_closed(sft->data, sft);
    }
}

//stub :(
static void foreign_handle_output_enter(void *data, struct zwlr_foreign_toplevel_handle_v1 *handle, struct wl_output *output) {}
static void foreign_handle_output_leave(void *data, struct zwlr_foreign_toplevel_handle_v1 *handle, struct wl_output *output) {}
static void foreign_handle_state(void *data, struct zwlr_foreign_toplevel_handle_v1 *handle, struct wl_array *value) {}


static const struct zwlr_foreign_toplevel_handle_v1_listener zwlr_foreign_toplevel_handle_v1_listener = {
    .title = foreign_handle_title,
    .app_id = foreign_handle_appid,
    .done = foreign_handle_done,
    .closed = foreign_handle_closed,
    .output_enter = foreign_handle_output_enter,
    .output_leave = foreign_handle_output_leave,
    .state = foreign_handle_state
};

static void foreign_toplevel_handle_toplevel(void *data,
        struct zwlr_foreign_toplevel_manager_v1 *manager,
        struct zwlr_foreign_toplevel_handle_v1 *toplevel) {
    struct strandwl_display *d = data;

    if (d->window->listener->on_new_toplevel) {
        struct strandwl_foreign_toplevel *sft = calloc(1, sizeof(struct strandwl_foreign_toplevel));
        sft->handle = toplevel;
        sft->handle_listener = &zwlr_foreign_toplevel_handle_v1_listener;
        sft->window = d->window;
        sft->data = d->user_data;
        zwlr_foreign_toplevel_handle_v1_add_listener(toplevel, sft->handle_listener, sft);
        printf("strandwl: new foreign toplevel handle\n");

        d->window->listener->on_new_toplevel(d->user_data, sft);
    }


}

static const struct zwlr_foreign_toplevel_manager_v1_listener zwlr_foreign_toplevel_manager_v1_listener = {
    .toplevel = foreign_toplevel_handle_toplevel
};

static void registry_handle_global(void *data, struct wl_registry *registry, uint32_t id, const char *interface, uint32_t version) {
    struct strandwl_display *d = data;

    if (strcmp(interface, wl_compositor_interface.name) == 0) {
        d->compositor = wl_registry_bind(registry, id, &wl_compositor_interface, 1);
    } else if (strcmp(interface, xdg_wm_base_interface.name) == 0) {
        d->wm_base = wl_registry_bind(registry, id, &xdg_wm_base_interface, 1);
        xdg_wm_base_add_listener(d->wm_base, &xdg_wm_base_listener, d);
    } else if (strcmp(interface, wl_seat_interface.name) == 0) {
        d->seat = wl_registry_bind(registry, id, &wl_seat_interface, 1);
        wl_seat_add_listener(d->seat, &seat_listener, d);
    } else if (strcmp(interface, wl_shm_interface.name) == 0) {
        d->shm = wl_registry_bind(registry, id, &wl_shm_interface, 1);
        wl_shm_add_listener(d->shm, &shm_listener, d);
    } else if (strcmp(interface, zxdg_decoration_manager_v1_interface.name) == 0) {
        d->decoration_manager = wl_registry_bind(registry, id, &zxdg_decoration_manager_v1_interface, 1);
    } else if (strcmp(interface, zwlr_layer_shell_v1_interface.name) == 0) {
        d->layer_shell = wl_registry_bind(registry, id, &zwlr_layer_shell_v1_interface, 1);
    } else if (strcmp(interface, zwlr_foreign_toplevel_manager_v1_interface.name) == 0) {
        d->ftm_available = true;
        d->ftm_id = id;

    }
}

static void registry_handle_global_remove(void *data, struct wl_registry *registry, uint32_t name) {}

static const struct wl_registry_listener registry_listener = {
    registry_handle_global,
    registry_handle_global_remove
};

struct strandwl_window * strandwl_create_window(struct strandwl_display *display, int width, int height, char *title, char *app_id ) {
    struct strandwl_window *window;
    int i;

    window = calloc(1, sizeof(*window));
    if (!window) {
        fprintf(stderr, "failed to allocate window\n");
        exit(1);
    }

    window->callback = NULL;
    window->display = display;
    window->width = width;
    window->height = height;
    window->init_width = width;
    window->init_height = height;
    window->title = title;
    window->app_id = app_id;
    window->surface = wl_compositor_create_surface(display->compositor);
    window->needs_update_buffer = false;
    window->running = 1;
    // create empty list for buffers
    wl_list_init(&window->buffer_list);

    if (display->wm_base && window->mode == WINDOW_MODE_XDG) {
        window->xdg_surface = xdg_wm_base_get_xdg_surface(display->wm_base, window->surface);
        if (!window->xdg_surface) {
            fprintf(stderr, "failed to get xdg_surface\n");
            return NULL;
        }
        xdg_surface_add_listener(window->xdg_surface, &xdg_surface_listener, window);

        window->xdg_toplevel = xdg_surface_get_toplevel(window->xdg_surface);
        if (!window->xdg_toplevel) {
            fprintf(stderr, "failed to get xdg_toplevel\n");
            return NULL;
        }
        xdg_toplevel_add_listener(window->xdg_toplevel, &xdg_toplevel_listener, window);

        xdg_toplevel_set_app_id(window->xdg_toplevel, window->app_id);
        xdg_toplevel_set_title(window->xdg_toplevel, window->title);

        if (display->decoration_manager) {
            window->decoration = zxdg_decoration_manager_v1_get_toplevel_decoration(
                display->decoration_manager, window->xdg_toplevel);
            zxdg_toplevel_decoration_v1_set_mode(window->decoration,
                ZXDG_TOPLEVEL_DECORATION_V1_MODE_SERVER_SIDE);
        }

        wl_surface_commit(window->surface);
        window->wait_for_configure = true;
    }else if (window->mode == WINDOW_MODE_LAYER) {

    } else {
        return NULL;
    }

    for (i = 0; i < max_buffers; i++) {
        alloc_buffer(window, window->width, window->height);
    }

    return window;

}


struct strandwl_window * strandwl_create_layer_shell(struct strandwl_display *display, int width, int height, char *identifier, enum zwlr_layer_shell_v1_layer layer, uint32_t anchor ) {
    struct strandwl_window *window;
    int i;

    window = calloc(1, sizeof(*window));
    if (!window) {
        fprintf(stderr, "failed to allocate window\n");
        exit(1);
    }

    window->callback = NULL;
    window->display = display;
    window->width = width;
    window->height = height;
    window->init_width = width;
    window->init_height = height;
    window->app_id = identifier;
    window->surface = wl_compositor_create_surface(display->compositor);
    window->needs_update_buffer = false;
    window->running = 1;
    window->layer = layer;
    window->mode = WINDOW_MODE_LAYER;
    // create empty list for buffers
    wl_list_init(&window->buffer_list);

    window->layer_surface = zwlr_layer_shell_v1_get_layer_surface(display->layer_shell, window->surface, NULL, layer, identifier);
    zwlr_layer_surface_v1_add_listener(window->layer_surface, &zwlr_layer_surface_v1_listener, window);

    zwlr_layer_surface_v1_set_anchor(window->layer_surface, anchor);
    zwlr_layer_surface_v1_set_size(window->layer_surface, width, height);


    wl_surface_commit(window->surface);
    window->wait_for_configure = true;

    for (i = 0; i < max_buffers; i++) {
        alloc_buffer(window, window->width, window->height);
    }

    return window;

}


struct strandwl_display * strandwl_create_display(const struct format *format, bool paint_format, struct wl_pointer_listener *pointer_listener, void *user_data) {
    struct strandwl_display *display;
    display = calloc(1, sizeof *display);
    if (display == NULL) {
        fprintf(stderr, "failed to allocate memory for display\n");
        exit(1);
    }

    if (pointer_listener != NULL) {
        display->pointer_listener = pointer_listener;
    }



    display->display = wl_display_connect(NULL);
    if (display->display == NULL) {
        fprintf(stderr, "failed to connect to display\n");
    }

    display->format = format;
    display->has_format = false;
    display->user_data = user_data;
    display->registry = wl_display_get_registry(display->display);
    wl_registry_add_listener(display->registry, &registry_listener, display);
    wl_display_roundtrip(display->display);
    if (display->shm == NULL) {
        fprintf(stderr, "no shm global :(\n");
        exit(1);
    }

    wl_display_roundtrip(display->display);
    if (!display->has_format) {
        fprintf(stderr, "format %s not supported by compositor >:( \n", format->string);
        exit(1);
    }


    return display;
}


void strandwl_run_window(struct strandwl_window *window, struct strandwl_display *display) {
    int ret = 0;

    if (!window) {
        fprintf(stderr, "no window provided!\n");
        exit(1);
    }



    display->window = window;


    if (display->ftm_available && window->listener && window->listener->on_new_toplevel) {
        printf("strandwl: binding FTM manager\n");
        display->foreign_toplevel_manager = wl_registry_bind(display->registry, display->ftm_id, &zwlr_foreign_toplevel_manager_v1_interface, 1);
        zwlr_foreign_toplevel_manager_v1_add_listener(display->foreign_toplevel_manager, &zwlr_foreign_toplevel_manager_v1_listener, display);
    } else {
        printf("strandwl: FTM bind skipped (ftm_available=%d, on_new_toplevel=%p)\n",
               display->ftm_available, (void*)window->listener->on_new_toplevel);
    }

    //wl_surface_damage(window->)

    while (window->running && ret != -1) {
        ret = wl_display_dispatch(display->display);
    }

}