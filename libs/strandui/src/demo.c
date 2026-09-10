//
// Created by jkoch on 9/10/26.
//
#include "library.c"
#include "cairo/cairo.h"

void main() {
    struct Element *root = create_element(0,0, 500, 300, FIXED, FIXED, LAYOUT_OPTION_COL, (struct Gap){0,0,0,0}, (struct Gap){0,0,0,0});
    cairo_surface_t *surface = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, 500, 300);

    calculate_size(root);
    calculate_fill_sizing(root, NULL);
    calculate_layout(root, NULL);

    cairo_t *cr = cairo_create(surface);

    render_elements(cr, root, NULL);

    cairo_surface_write_to_png(surface, "output.png");
    cairo_destroy(cr);
    cairo_surface_destroy(surface);
}