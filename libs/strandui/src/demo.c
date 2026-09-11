//
// Created by jkoch on 9/10/26.
//
#include "library.c"
#include <cairo/cairo.h>

void main() {
    struct Element *root = create_element(0,0, 500, 300, FIXED, FIXED, LAYOUT_OPTION_ROW, (struct Gap){4,4,4,4}, (struct Gap){0,0,0,0});
    cairo_surface_t *surface = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, 500, 300);

    root->style.background_color = (struct Color){255, 255, 255, 255};

    struct Element *e1 = create_element(0,0, 0, 0, FILL, FILL, LAYOUT_OPTION_COL, (struct Gap){0,0,0,0}, (struct Gap){0,0,0,8});
    e1->style.background_color = random_color();

    struct Element *e2 = create_element(0,0, 0, 0, FILL, FILL, LAYOUT_OPTION_COL, (struct Gap){0,0,0,0}, (struct Gap){0,0,0,0});
    e2->style.background_color = random_color();

    struct Text *t1 = create_text("Hello World!", );

    add_child(root, e1);
    add_child(root, e2);

    calculate_size(root);
    calculate_fill_sizing(root, NULL);
    calculate_layout(root, NULL);

    cairo_t *cr = cairo_create(surface);

    render_elements(cr, root, NULL);

    cairo_surface_write_to_png(surface, "output.png");
    cairo_destroy(cr);
    cairo_surface_destroy(surface);
}