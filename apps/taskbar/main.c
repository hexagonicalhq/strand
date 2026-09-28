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


struct hex_color {
    uint32_t hex;
    double r;
    double g;
    double b;
};


struct strand_taskbar {
    struct strandwl_foreign_toplevel **foreign_toplevels;
    int toplevel_count;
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
        snprintf(out_path, out_size, "/home/jkoch/Downloads/application_icon.png");
    }

    snprintf(out_path, out_size, "/home/jkoch/Downloads/application_icon.png");

    g_key_file_free(kf);
}


void draw_centered_rectangle(cairo_t *cr, double x, double y, double w, double h, struct hex_color *c) {
    cairo_rectangle(cr, x - (w / 2.0), y - (h / 2.0), w, h);
    cairo_set_source_rgb(cr, c->r / 255.0, c->g / 255.0, c->b / 255.0);
    cairo_fill(cr);
}

void draw_centered_image(cairo_t *cr, double x, double y, double w, double h, char *image_path) {
    cairo_surface_t *image = cairo_image_surface_create_from_png(image_path);
    if (cairo_surface_status(image) == CAIRO_STATUS_SUCCESS) {
        cairo_set_source_surface(cr, image,  x - (w / 2.0), y - (h / 2.0));
        cairo_paint(cr);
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

    cairo_rectangle(cr, 0, 0, width, 1.5);
    cairo_set_source_rgb(cr, 0.88, 0.88, 0.88);
    cairo_fill(cr);

    // draw start icon box
    draw_centered_image(cr, 16, center_y, 16, 16, "spark.png");

    double cursor_x = (16+(18/2)+28);
    to_hex(0x000000, &color);
    for (int i = 0; i < taskbar->toplevel_count; i++) {
        struct strandwl_foreign_toplevel *sft = taskbar->foreign_toplevels[i];
        struct additional_ftm_data *additional_ftm_data = sft->data;



        draw_centered_image(cr, cursor_x,center_y, 24, 24, additional_ftm_data->icon_path);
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

    int new_count = taskbar->toplevel_count + 1;

    struct strandwl_foreign_toplevel **new_list = realloc(
        taskbar->foreign_toplevels,
        sizeof(struct strandwl_foreign_toplevel *) * new_count
    );

    if (!new_list) {
        return;
    }

    taskbar->foreign_toplevels = new_list;
    taskbar->foreign_toplevels[taskbar->toplevel_count] = sft;
    taskbar->toplevel_count = new_count;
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

    snprintf(add->icon_path, sizeof(add->icon_path), "%s", icon_path);
}


void handle_closed_toplevel(void *data, struct strandwl_foreign_toplevel *sft) {
    struct strand_taskbar *taskbar = data;
    printf("handle_closed_toplevel\n");
    taskbar->toplevel_count -= 1;
    free(sft->data);


}

static const struct strandwl_listener listener = {
    .draw = draw,
    .on_new_toplevel = handle_new_toplevel,
    .on_app_id_change = handle_appid_toplevel,
    .on_toplevel_closed = handle_closed_toplevel
};

int main(void) {
    printf("Hello i am a very stupid taskbar that refuses to work >:) \n");
    struct strand_taskbar *t = malloc(sizeof(struct strand_taskbar));
    t->toplevel_count = 0;
    t->foreign_toplevels = malloc(sizeof(struct strandwl_foreign_toplevel *));

    struct strandwl_display *display = strandwl_create_display(&shm_formats[0], true);
    struct strandwl_window *window = strandwl_create_layer_shell(display, 1, 40, "org.hexagonical.strand.taskbar", ZWLR_LAYER_SHELL_V1_LAYER_BOTTOM, ZWLR_LAYER_SURFACE_V1_ANCHOR_BOTTOM | ZWLR_LAYER_SURFACE_V1_ANCHOR_LEFT | ZWLR_LAYER_SURFACE_V1_ANCHOR_RIGHT);
    strandwl_register_listener(window, &listener, t);
    printf("register\n");
    strandwl_run_window(window, display);
    printf("bye, shitty taskbar out\n");
}
