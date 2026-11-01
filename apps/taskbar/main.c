#include "wlr-layer-shell-unstable-v1-protocol.h"

#include <strandwl/client.h>
#include <cairo.h>
#include <stdio.h>
#include <stdlib.h>
#include <dirent.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#include <glib.h>
#include <limits.h>
#include <pango/pango.h>
#include <pango/pangoft2.h>
#include <pango/pangocairo.h>
#include <time.h>


struct hex_color {
    uint32_t hex;
    double r;
    double g;
    double b;
};



struct strand_taskbar {
    GArray *foreign_toplevels;
    PangoContext *pango_context;
    PangoLayout *timedate_layout;
};

struct additional_ftm_data {
    struct strand_taskbar *stb;
    char icon_path[PATH_MAX];
};


static void to_hex(uint32_t hex, struct hex_color *out_color) {
    if (!out_color) return;

    out_color->hex = hex;
    out_color->r = (double)((hex >> 16) & 0xFF);
    out_color->g = (double)((hex >> 8)  & 0xFF);
    out_color->b = (double)(hex & 0xFF);
}

static int find_desktop_file(const char *app_id, const char *path, char *out_path, size_t out_size) {
    // find the .desktop file of a app!

    DIR *dir = opendir(path);
    if (!dir) {
        fprintf(stderr, "failed to open %s\n", path);
        return -1;
    }

    char target[256];
    snprintf(target, sizeof(target), "%s.desktop", app_id);

    struct dirent *entry;
    while ((entry = readdir(dir)) != NULL) {
        printf("finding desktop file... (path: %s, name: %s, target: %s)\n", path, entry->d_name, target);
        if (strcmp(entry->d_name, target) == 0) {
            snprintf(out_path, out_size, "%s/%s", path, entry->d_name);
            closedir(dir);

            return 1;
        }


    }

    closedir(dir);
    return 0;

}

static int get_image_path_from_desktop_file(const char *desktop_file_path, char *out_path, size_t out_size) {
    GKeyFile *kf = g_key_file_new();
    GError *error = NULL;

    if (!g_key_file_load_from_file(kf, desktop_file_path, G_KEY_FILE_NONE, &error)) {
        fprintf(stderr, "Error loading .desktop file: %s\n", error->message);
        g_error_free(error);
        g_key_file_free(kf);
        return -1;
    }

    char *icon = g_key_file_get_string(kf, "Desktop Entry", "Icon", NULL);
    if (!icon) {
        snprintf(out_path, out_size, "%s", "/home/jkoch/Downloads/application_icon.png");
    } else {
        snprintf(out_path, out_size, "%s", icon);
        g_free(icon);
    }
    g_key_file_free(kf);
    return 0;
}


char *resolve_hicolor_icon(const char *icon_name) {
    // Standard sizes and categories to check in hicolor
    const char *sizes[] = { "48x48", "64x48", "32x32", "24x24", "scalable" };
    const char *categories[] = { "apps", "actions", "status", "devices" };
    const char *extensions[] = { ".png", ".svg" };

    const char *base_dirs[] = {
        "/usr/share/icons/hicolor",
        "~/.local/share/icons/hicolor"
    };

    for (int d = 0; d < 2; d++) {
        // Expand home directory if needed
        char *resolved_base = (d == 1) ? g_build_filename(g_get_home_dir(), ".local/share/icons/hicolor", NULL)
                                       : g_strdup(base_dirs[0]);

        for (int s = 0; s < 5; s++) {
            for (int c = 0; c < 4; c++) {
                for (int e = 0; e < 2; e++) {
                    char *path = g_strdup_printf("%s/%s/%s/%s%s",
                                                 resolved_base, sizes[s], categories[c], icon_name, extensions[e]);
                    if (g_file_test(path, G_FILE_TEST_EXISTS)) {
                        g_free(resolved_base);
                        return path; // Found it! Caller must g_free()
                    }
                    g_free(path);
                }
            }
        }
        g_free(resolved_base);
    }
    return NULL;
}

static void wl_pointer_listener_motion(void *data, struct wl_pointer *pointer, uint32_t time, wl_fixed_t surface_x, wl_fixed_t surface_y) {
    // Convert wl_fixed_t to double (or int)
    double x = wl_fixed_to_double(surface_x);
    double y = wl_fixed_to_double(surface_y);
}

static void noop(void *data) { (void)data; }

const struct wl_pointer_listener wl_pointer_listener = {
    .enter  = (void *)noop,
    .leave  = (void *)noop,
    .motion = wl_pointer_listener_motion,
    .axis   = (void *)noop,
    .axis_discrete             = (void *)noop,
    .axis_relative_direction  = (void *)noop,
    .axis_source              = (void *)noop,
    .axis_stop                = (void *)noop,
    .axis_value120            = (void *)noop,
    .button                   = (void *)noop,
    .frame                    = (void *)noop,
    .warp                     = (void *)noop,
};

void draw_centered_rectangle(cairo_t *cr, double x, double y, double w, double h, struct hex_color *c) {
    cairo_rectangle(cr, x - (w / 2.0), y - (h / 2.0), w, h);
    cairo_set_source_rgb(cr, c->r / 255.0, c->g / 255.0, c->b / 255.0);
    cairo_fill(cr);
}

void draw_centered_image(cairo_t *cr, double x, double y, double w, double h, const char *image_path) {
    cairo_surface_t *image = cairo_image_surface_create_from_png(image_path);
    if (cairo_surface_status(image) == CAIRO_STATUS_SUCCESS) {
        double img_w = cairo_image_surface_get_width(image);
        double img_h = cairo_image_surface_get_height(image);

        if (img_w > 0 && img_h > 0) {
            double scale_x = w / img_w;
            double scale_y = h / img_h;
            double scale = (scale_x < scale_y) ? scale_x : scale_y;

            cairo_save(cr);
            cairo_translate(cr, x, y);
            cairo_scale(cr, scale, scale);
            cairo_set_source_surface(cr, image, -img_w / 2.0, -img_h / 2.0);
            cairo_paint(cr);
            cairo_restore(cr);
        }

        cairo_surface_destroy(image);
    } else {
        fprintf(stderr, "failed to create surface for image\n");
    }
}


void draw(void *data, struct strandwl_buffer *buffer, int width, int height) {
    struct strand_taskbar *taskbar = data;
    int stride = cairo_format_stride_for_width(CAIRO_FORMAT_ARGB32, width);
    struct hex_color color;

    cairo_surface_t *surface = cairo_image_surface_create_for_data((unsigned char*)buffer->shm_data, CAIRO_FORMAT_ARGB32, width, height, stride);

    double center_y = height / 2;
    double center_x = width / 2;

    cairo_t *cr = cairo_create(surface);
    cairo_set_source_rgb(cr, 1.0, 1.0, 1.0);
    cairo_paint(cr);

    if (!taskbar->pango_context) {
        taskbar->pango_context = pango_font_map_create_context(pango_cairo_font_map_get_default());
    }

    if (!taskbar->timedate_layout) {
        taskbar->timedate_layout = pango_layout_new(taskbar->pango_context);
        PangoFontDescription *fd = pango_font_description_from_string("Lato");
        pango_font_description_set_absolute_size(fd, 10*PANGO_SCALE);
        pango_layout_set_font_description(taskbar->timedate_layout, fd);
        pango_layout_set_alignment(taskbar->timedate_layout, PANGO_ALIGN_RIGHT);
        pango_font_description_free(fd);
    }

    cairo_rectangle(cr, 0, 0, width, 1.5);
    cairo_set_source_rgb(cr, 0.88, 0.88, 0.88);
    cairo_fill(cr);

    // draw start icon box
    draw_centered_image(cr, 16, center_y, 16, 16, "spark.png");


    cairo_set_source_rgb(cr, 0, 0, 0);
    cairo_move_to(cr, width - 70, 8);

    time_t now = time(NULL);
    struct tm *t = localtime(&now);
    char textBuffer[500];

    strftime(textBuffer, sizeof(textBuffer), "%H:%M\n%d %b %Y", t);



    pango_layout_set_text(taskbar->timedate_layout, textBuffer, -1);

    pango_cairo_show_layout(cr, taskbar->timedate_layout);

    double cursor_x = (16+(18/2)+28);
    to_hex(0x000000, &color);
    for (int i = 0; i < taskbar->foreign_toplevels->len; i++) {
        struct additional_ftm_data *additional_ftm_data = g_array_index(taskbar->foreign_toplevels, struct additional_ftm_data *, i) ;




        draw_centered_image(cr, cursor_x,center_y, 24, 24, additional_ftm_data->icon_path);
        cairo_set_source_rgba(cr, 0.0667, 0.0667, 0.0667, 1.0);
        cairo_arc(cr, cursor_x, height, 2.0, 0.0, 2.0 * M_PI);
        cairo_fill(cr);
        cursor_x += 32;
    }

    cairo_surface_flush(surface);
    cairo_destroy(cr);
    cairo_surface_destroy(surface);
}

void handle_new_toplevel(void *data, struct strandwl_foreign_toplevel *sft) {
    struct strand_taskbar *taskbar = data;

    sft->data = malloc(sizeof(struct additional_ftm_data));
    struct additional_ftm_data *additional_ftm_data = sft->data;

    additional_ftm_data->stb = taskbar;

    g_array_append_vals(taskbar->foreign_toplevels, &additional_ftm_data,1);
}

void handle_appid_toplevel(void *data, struct strandwl_foreign_toplevel *sft, const char *new_app_id) {
    struct additional_ftm_data *add = data;
    if (!sft->app_id) {
        printf("no app id??\n");
        return;
    }

    char path[PATH_MAX] = "";

    if (find_desktop_file(sft->app_id, "/usr/share/applications", path, sizeof(path)) != 1) {
        printf("not in /usr/share/applications\n");
        if (find_desktop_file(sft->app_id, "/var/lib/flatpak/exports/share/applications/",
                              path, sizeof(path)) != 1) {
            printf("not in flatpak export\n");
            return;
                              }
    }
    printf("path: %s\n", path);


    char icon_path[PATH_MAX];
    get_image_path_from_desktop_file(path, icon_path, sizeof(icon_path));
    printf("Image Path: %s\n", resolve_hicolor_icon(icon_path));
    printf("icon_path: %s\n", icon_path);
    snprintf(add->icon_path, sizeof(add->icon_path), "%s", resolve_hicolor_icon(icon_path));

}


void handle_closed_toplevel(void *data, struct strandwl_foreign_toplevel *sft) {
    struct additional_ftm_data *add = data;
    struct strand_taskbar *taskbar = add->stb;

    guint found_index = 0;
    gboolean found = FALSE;

    for (guint i = 0; i < taskbar->foreign_toplevels->len; i++) {
        struct additional_ftm_data *item =
            g_array_index(taskbar->foreign_toplevels, struct additional_ftm_data *, i);
        if (item == add) {           // == sft->data, same thing
            found_index = i;
            found = TRUE;
            break;
        }
    }

    if (found) {
        g_array_remove_index(taskbar->foreign_toplevels, found_index);
    }

    free(sft->data);
    sft->data = NULL;
}
static const struct strandwl_listener listener = {
    .draw = draw,
    .on_new_toplevel = handle_new_toplevel,
    .on_app_id_change = handle_appid_toplevel,
    .on_toplevel_closed = handle_closed_toplevel
};

int main(void) {
    printf("Hello i am a very stupid taskbar that refuses to work >:) \n");
    struct strand_taskbar *t = calloc(1, sizeof(struct strand_taskbar));

    t->foreign_toplevels = g_array_new(false, false, sizeof(struct additional_ftm_data *));


    struct strandwl_display *display = strandwl_create_display(&shm_formats[0], true, &wl_pointer_listener, t);
    struct strandwl_window *window = strandwl_create_layer_shell(display, 1, 40, "org.hexagonical.strand.taskbar", ZWLR_LAYER_SHELL_V1_LAYER_TOP, ZWLR_LAYER_SURFACE_V1_ANCHOR_BOTTOM | ZWLR_LAYER_SURFACE_V1_ANCHOR_LEFT | ZWLR_LAYER_SURFACE_V1_ANCHOR_RIGHT);
    strandwl_register_listener(window, &listener, t);
    printf("register\n");
    strandwl_run_window(window, display);
    printf("bye, shitty taskbar out\n");
}
