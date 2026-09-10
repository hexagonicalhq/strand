#include "wlr-layer-shell-unstable-v1-protocol.h"

#include <libstrandwl_client.h>
#include <cairo.h>
#include <stdio.h>
#include <stdlib.h>
#include <dirent.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

struct hex_color {
    uint32_t hex;
    double r;
    double g;
    double b;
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
        if (strcmp(entry->d_name, target) == 0) {
            snprintf(out_path, out_size, "%s/%s", path, entry->d_name);
            closedir(dir);

            return 1;
        }


    }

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


void draw(struct strandwl_buffer *buffer, int width, int height) {
    int stride = cairo_format_stride_for_width(CAIRO_FORMAT_ARGB32, width);
    struct hex_color color;

    cairo_surface_t *surface = cairo_image_surface_create_for_data((unsigned char*)buffer->shm_data, CAIRO_FORMAT_ARGB32, width, height, stride);

    double center_y = height / 2;
    double center_x = width / 2;

    cairo_t *cr = cairo_create(surface);
    cairo_set_source_rgb(cr, 1.0, 1.0, 1.0);

    cairo_rectangle(cr, 0, 0, width, 1.5);
    cairo_set_source_rgb(cr, 0.88, 0.88, 0.88);
    cairo_fill(cr);

    // draw start icon box
    draw_centered_image(cr, 16, center_y, 16, 16, "spark.png");

    double cursor_x = (16+(18/2)+28);
    to_hex(0x21DD76, &color);
    for (int i = 0; i < 4; i++) {
        draw_centered_rectangle(cr, cursor_x, center_y, 24, 24, &color);
        cursor_x += 32;
    }

    cairo_surface_flush(surface);
    cairo_destroy(cr);
    cairo_surface_destroy(surface);
}

static const struct strandwl_foreign_toplevel_manager_listener ftm_listener = {

};

static const struct strandwl_listener listener = {
    .draw = draw,
    .new_foreign_toplevel = {}
};

int main(void) {
    struct strandwl_display *display = strandwl_create_display(&shm_formats[0], true);
    struct strandwl_window *window = strandwl_create_layer_shell(display, 1, 40, "org.hexagonical.strand.taskbar", ZWLR_LAYER_SHELL_V1_LAYER_BOTTOM, ZWLR_LAYER_SURFACE_V1_ANCHOR_BOTTOM | ZWLR_LAYER_SURFACE_V1_ANCHOR_LEFT | ZWLR_LAYER_SURFACE_V1_ANCHOR_RIGHT);
    strandwl_register_listener(window, &listener);

    strandwl_run_window(window, display);
}
