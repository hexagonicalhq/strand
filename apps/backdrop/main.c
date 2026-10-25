//
// Created by jkoch on 10/11/26.
//


#include "wlr-layer-shell-unstable-v1-protocol.h"

#include <stdio.h>
#include <strandwl/client.h>
#include <cairo/cairo.h>
#include <time.h>
#include <math.h>




void draw(void *data, struct strandwl_buffer *buffer, int width, int height) {

    int stride = cairo_format_stride_for_width(CAIRO_FORMAT_ARGB32, width);

    cairo_surface_t *surface = cairo_image_surface_create_for_data((unsigned char*)buffer->shm_data, CAIRO_FORMAT_ARGB32, width, height, stride);


    cairo_t *cr = cairo_create(surface);
    cairo_set_source_rgb(cr, 1.0, 1.0, 1.0);
    cairo_paint(cr);

    cairo_surface_t *image = cairo_image_surface_create_from_png("./BG.png");
    if (cairo_surface_status(image) == CAIRO_STATUS_SUCCESS) {

        double img_w = cairo_image_surface_get_width(image);
        double img_h = cairo_image_surface_get_height(image);

        double scale = fmax((double)width / img_w, (double)height / img_h);
        double scaled_w = img_w * scale;
        double scaled_h = img_h * scale;
        double offset_x = (width  - scaled_w) / 2.0;
        double offset_y = (height - scaled_h) / 2.0;
        cairo_translate(cr, offset_x, offset_y);
        cairo_scale(cr, scale, scale);
        cairo_set_source_surface(cr, image, 0, 0);
        cairo_paint(cr);
    }
    cairo_destroy(cr);
    cairo_surface_destroy(surface);
    cairo_surface_destroy(image);
}

static struct strandwl_listener listener = {
    .draw = draw
};

int main(void) {



    struct strandwl_display *display = strandwl_create_display(&shm_formats[0], true, NULL);
    struct strandwl_window *window = strandwl_create_layer_shell(display, 350, 425, "org.hexagonical.strand.startmenu", (enum zwlr_layer_shell_v1_layer)1, 1 | 2 | 4 | 8 );

    strandwl_register_listener(window, &listener, display);

    strandwl_run_window(window, display);
    return 0;
}