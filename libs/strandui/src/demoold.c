//
// Created by jkoch on 9/10/26.
//
#include "library.c"
#include <cairo/cairo.h>
#include <strandwl/client.h>

void main() {
    struct Element *root = create_element(0,0,500,300, FIXED, FIXED,LAYOUT_OPTION_ROW,(struct Gap){4,4,4,4}, (struct Gap){0,0,0,0});
    root->style.background_color = (struct Color){255,255,255,255};
    struct StrandUI *sui = create_strandui_ui(root);
    cairo_surface_t *surface = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, 500, 300);
    //calculate + define tree
    struct Element *e1 = create_element(0,0, 200, 50, FIXED, FIXED, LAYOUT_OPTION_COL,(struct Gap){4,4,4,4}, (struct Gap){0,0,0,0});
    struct Text *t1 = create_text("Hello World!",sui->pango);


    t1->element->style.text_color = (struct Color){0,0,0,255};
    e1->style.background_color = random_color();

    add_child(root, e1);
    add_child(e1, t1->element);
    calculate_tree(sui);
    cairo_t *cr = cairo_create(surface);

    //render
    render_elements(cr, sui->root, NULL);
    cairo_surface_write_to_png(surface, "output.png");
    cairo_destroy(cr);
    cairo_surface_destroy(surface);
    printf("Done\n");
}