#ifndef STRANDWL_H
#define STRANDWL_H

#include <stdbool.h>
#include <stdint.h>
#include <sys/types.h>
#include <wayland-client.h>

#define FMT(fmt, bpp, r, g, b, a) { WL_SHM_FORMAT_ ## fmt, #fmt, bpp, { r, g, b, a } }
struct strandwl_window;
struct strandwl_display;
struct strandwl_buffer {
    struct strandwl_window *window;
    struct wl_buffer *buffer;
    void *shm_data;
    int busy;
    int width, height;
    size_t size;	/* width * 4 * height */
    struct wl_list buffer_link; /** window::buffer_list */
};
struct wl_shm_listener;

struct format {
    uint32_t code;
    const char *string;
    int bpp;
    uint64_t color[4];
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
extern const struct format shm_formats[];

extern int max_buffers;
extern struct wl_shm_listener shm_listener;

void strandwl_register_listener(struct strandwl_window *window, const struct strandwl_listener *listener, void *user_data);
struct strandwl_window *strandwl_create_window(struct strandwl_display *display, int width, int height, const char *title, const char *app_id);
int os_create_anonymous_file(off_t size);
struct strandwl_display * strandwl_create_display(const struct format *format, bool paint_format, struct wl_pointer_listener *pointer_listener, void *user_data);
void strandwl_run_window(struct strandwl_window *window, struct strandwl_display *display);
struct strandwl_window * strandwl_create_layer_shell(struct strandwl_display *display, int width, int height, char *identifier, enum zwlr_layer_shell_v1_layer layer, uint32_t anchor );



#define INTERFACE 0
#define EXPORT_INTERFACE 0
#define LOCAL_INTERFACE 0
#define EXPORT
#define LOCAL static
#define PUBLIC
#define PRIVATE
#define PROTECTED

#endif