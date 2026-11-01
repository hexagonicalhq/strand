//
// Created by jkoch on 9/10/26.
//
#include "library.c"
#include <cairo/cairo.h>
#include <strandwl/client.h>


void draw_image(cairo_t *cr, double x, double y, double w, double h, const char *image_path) {
    cairo_surface_t *image = cairo_image_surface_create_from_png(image_path);
    if (cairo_surface_status(image) == CAIRO_STATUS_SUCCESS) {
        double img_w = cairo_image_surface_get_width(image);
        double img_h = cairo_image_surface_get_height(image);

        if (img_w > 0 && img_h > 0) {
            cairo_save(cr);
            cairo_translate(cr, x, y);
            cairo_scale(cr, w / img_w, h / img_h);
            cairo_set_source_surface(cr, image, 0, 0);
            cairo_paint(cr);

            cairo_restore(cr);
        }

        cairo_surface_destroy(image);
    } else {
        fprintf(stderr, "failed to create surface for image\n");
    }
}

void draw(void *data, struct strandwl_buffer *buffer, int width, int height) {
    struct StrandUI *sui = data;
    int stride = cairo_format_stride_for_width(CAIRO_FORMAT_ARGB32, width);
    cairo_surface_t *surface = cairo_image_surface_create_for_data((unsigned char*)buffer->shm_data, CAIRO_FORMAT_ARGB32, width, height, stride);
    cairo_t *cr = cairo_create(surface);

    sui->reset_states = true;
    reset_element_states(sui->root, NULL);

    render_elements(cr, sui->root, NULL);

    draw_image(cr,32, 16, 240, 32, "strand_logomark.png");

    cairo_surface_flush(surface);
    cairo_destroy(cr);
    cairo_surface_destroy(surface);
}

const struct strandwl_listener sw_listener = {
    .draw = draw
};


void on_button_hover_enter(int *mouse_x, int *mouse_y) {
    printf("on_button_hover_enter\n");
}

void main() {

    int width = 510;
    int height = 200; //165 before

    struct Element *root = create_element(0,0,width,height, FIXED, FIXED,LAYOUT_OPTION_COL,(struct Gap){16,16,32,4}, (struct Gap){0,0,0,0});
    root->style.background_color = (struct Color){255,255,255,255};
    struct StrandUI *sui = create_strandui_ui(root);
    cairo_surface_t *surface = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, width, height);
    //calculate + define tree
    struct Element *e1 = create_element(0,0, 240, 32, FIXED, FIXED, LAYOUT_OPTION_COL,(struct Gap){4,4,4,4}, (struct Gap){0,24,0,0});
    struct Element *e2 = create_element(0,0, 240, 32, FIXED, FIXED, LAYOUT_OPTION_COL,(struct Gap){4,4,4,4}, (struct Gap){0,24,0,0});
    struct Text *t1 = create_text("Strand OS \nVersion -.-.- (Build -)\n© Jan Koch. AGPL-3",sui->pango);

    struct Text *t2 = create_text("BUTTON :3",sui->pango);

    t1->element->style.text_color = (struct Color){0,0,0,255};
    t1->element->style.font_string = "Poppins";

    t2->element->style.text_color = (struct Color){0,0,0,255};
    t2->element->style.font_string = "Poppins";

    e2->style.background_color = (struct Color){200,200,200,255};

    e2->on_hover_enter = on_button_hover_enter;


    add_child(root, e1);
    add_child(root, t1->element);

    add_child(root, e2);
    add_child(e2, t2->element);

    calculate_tree(sui);

    struct strandwl_display *display = strandwl_create_display(&shm_formats[0], true, sui->pointer_listener, sui);
    struct strandwl_window *window = strandwl_create_window(display, width, height, "cool window", "strand.ui.demo");



    strandwl_register_listener(window, &sw_listener, sui);

    strandwl_run_window(window, display);

    printf("Done\n");
}