//
// Created by jkoch on 8/1/26.
//

#include "strandui.h"
#include <stdio.h>
#include <stdlib.h>
#include <math.h>



static void wl_pointer_listener_enter(void* data, struct wl_pointer* wl_pointer, uint32_t serial, struct wl_surface* surface, wl_fixed_t surface_x, wl_fixed_t surface_y) {
    printf("wl_pointer_listener_enter\n");
}

static void wl_pointer_listener_leave(void *data, struct wl_pointer *pointer, uint32_t serial, struct wl_surface *surface) {
    struct StrandUI *sui = data;
    printf("wl_pointer_listener_leave\n");

    sui->mouse_x = -1;
    sui->mouse_y = -1;
}

static void wl_pointer_listener_motion(void *data, struct wl_pointer *pointer, uint32_t time, wl_fixed_t surface_x, wl_fixed_t surface_y) {

    struct StrandUI *sui = data;

    double x = wl_fixed_to_double(surface_x);
    double y = wl_fixed_to_double(surface_y);

    //printf("x = %f, y = %f\n", x, y);

    sui->mouse_x = x;
    sui->mouse_y = y;
}

static void noop(void *data) { (void)data; }

const struct wl_pointer_listener wl_pointer_listener = {
    .enter  = wl_pointer_listener_enter,
    .leave  = (void *)noop,
    .motion = (void *)noop,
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


void destroy_element(struct Element *e) {

    for (int i=0; i<e->children_count; i++) {
        struct Element *child = e->children[i];
        destroy_element(child);
    }

    free(e->children);
    free(e);
}

int add_child(struct Element *e, struct Element *child) {
    child->parent = e;


    struct Element **children = e->children;
    children = realloc(e->children, (e->children_count+1) * sizeof(struct Element *));
    if (children == NULL) {
        fprintf(stderr, "Couldnt allocate memory for element");
        return -1;
    }
    e->children = children;
    e->children[e->children_count] = child;
    e->children_count++;

    if (e->sui) {
        child->sui = e->sui;
    }
    return 1;
}

/*static int reassign_buffer(struct Element *e) {
    if (e->buffer) {

        if (e->w <= 0 || e->h <= 0) return -1;

        //  first free so no memory leeks! :leek:
        free(e->buffer);
        e->buffer = NULL;

        unsigned char *new_buf = (unsigned char *)malloc(e->w*e->h*4);
        if (!new_buf) {
            return -1;
        }

        e->buffer = new_buf;
        return 1;
    }
}*/

static void measure_text(struct Text *t, PangoContext *ctx) {
    if (!t) {
        return;
    }
    struct Element *e = t->element;

    if (!t->layout) {
        t->layout = pango_layout_new(ctx);
        pango_layout_set_text(t->layout, t->text, -1);

        PangoFontDescription *fd = pango_font_description_from_string(e->style.font_string);
        pango_font_description_set_absolute_size(fd, e->style.font_size*PANGO_SCALE);
        pango_layout_set_font_description(t->layout, fd);
        pango_font_description_free(fd);
    }

    PangoRectangle logical;
    pango_layout_get_pixel_extents(t->layout, NULL, &logical);

    e->w = logical.width + e->padding.left + e->padding.right;
    e->h = logical.height + e->padding.top + e->padding.bottom;

}

struct StrandUI * create_strandui_ui(struct Element *root) {

    struct StrandUI *s = malloc(sizeof(struct StrandUI));

    s->root = root;

    PangoContext *pctx = pango_context_new();
    PangoFontMap *pfm = pango_cairo_font_map_new();

    s->mouse_x = -1;
    s->mouse_y = -1;

    s->pointer_listener = &wl_pointer_listener;
    pango_context_set_font_map(pctx, pfm);

    s->fontmap = pfm;
    s->pango = pctx;
    s->root->sui = s;

    return s;

}

struct Element * create_element(float x, float y, int width, int height, enum SizingType width_mode, enum SizingType height_mode, enum LayoutMode layout_mode, struct Gap padding, struct Gap margin) {
    struct Element *e = malloc(sizeof(struct Element));
    if (e == NULL) {
        fprintf(stderr, "Could not allocate memory for Element\n");
        exit(-1);
    }

    e->x = x;
    e->y = y;

    if (width && height) {
        e->w = width;
        e->h = height;
    }

    e->layout = layout_mode;
    e->width_type = width_mode;
    e->height_type = height_mode;
    e->padding = padding;
    e->margin = margin;
    e->children = NULL;
    e->children_count = 0;
    e->type = ElementType_GENERIC;

    e->needs_sizing = true;
    e->needs_layout = true;
    e->needs_render = true;

    /*reassign_buffer(e);*/

    return e;
}

struct Text * create_text(char *text, PangoContext *ctx) {
    struct Element *e = create_element(0,0,0,0, SHRINK, SHRINK, LAYOUT_OPTION_COL, (struct Gap){0,0,0,0},(struct Gap){0,0,0,0});
    struct Text *t = malloc(sizeof(struct Text));
    t->element = e;
    t->element->type = ElementType_TEXT;
    t->element->toplevel_element = t;
    t->text = text;
    t->element->style.font_size = 16;
    t->element->style.font_string = "monospace";
    return t;
}

int calculate_size(struct Element *e) {

    if (!e) {
        return 0;
    }

    if (!e->needs_sizing) {
        return 1;
    }
    float children_width = 0;
    float children_height = 0;

    for (int i=0; i<e->children_count; i++) {
        struct Element *child = e->children[i];
        calculate_size(child);
        children_width += (child->w + child->margin.left+child->margin.right);
        children_height += (child->h + child->margin.top+child->margin.bottom);
    }

    switch (e->type) {
        case ElementType_TEXT: {
            struct Text *t = e->toplevel_element;
            measure_text(t, e->sui->pango);
            break;
        } case ElementType_GENERIC: {
            if (e->width_type == FIXED && e->w) {
                e->needs_sizing = false;
            } else if (e->width_type == SHRINK) {

                e->w = children_width+(e->padding.left + e->padding.right);
                e->needs_sizing = false;
            } else if (e->width_type == FILL) {
                e->w = 0;
                e->needs_fill_sizing = true;
                e->needs_sizing = false;
            }

            if (e->height_type == FIXED && e->h) {
                e->needs_sizing = false;
            } else if (e->height_type == SHRINK) {
                e->h = children_height+(e->padding.top + e->padding.bottom);
                e->needs_sizing = false;
            } else if (e->height_type == FILL) {
                e->h = 0;
                e->needs_fill_sizing = true;
                e->needs_sizing = false;
            }
        }
    }

    /*reassign_buffer(e);*/
    return 1;
}

int calculate_fill_sizing(struct Element *e, struct Element *parent) {
    if (!e) {
        return 0;
    }
    if (!parent) {
        if (e->needs_sizing || e->needs_fill_sizing || e->width_type == FILL  || e->height_type == FILL) {
            fprintf(stderr, "You cannot calculate fill sizing on a non calculated or fixed element!");
            return -1;
        }
    }

    float contentW = e->w - e->padding.left - e->padding.right;
    float contentH = e->h - e->padding.top - e->padding.bottom;

    float *contentMain;

    if (e->layout == LAYOUT_OPTION_COL) {
        contentMain = &contentH;
    } else if (e->layout == LAYOUT_OPTION_ROW) {
        contentMain = &contentW;
    }

    float children_Main=0; // only fixed already calculated size
    struct Element *fill_children[e->children_count];
    int fill_count = 0;

    for (int i=0; i<e->children_count; i++) {
        struct Element *child = e->children[i];

        if (e->layout == LAYOUT_OPTION_COL) {
            children_Main += child->h + child->margin.top + child->margin.bottom;
            if (child->height_type == FILL) {
                fill_children[fill_count++] = child; // get children pointers that need fill
            }
        } else if (e->layout == LAYOUT_OPTION_ROW) {
            children_Main += child->w + child->margin.right + child->margin.left;
            if (child->width_type == FILL) {
                fill_children[fill_count++] = child;
            }
        }
    }
    if (fill_count > 0) {
        float availible_space = *contentMain - children_Main;
        for (int i=0; i<fill_count; i++) {
            struct Element *child = fill_children[i];

            if (e->layout == LAYOUT_OPTION_ROW) {
                child->w = availible_space/fill_count;
                child->h = e->h - ((e->padding.top + e->padding.bottom)+ (child->margin.top + child->margin.bottom));
            } else if (e->layout == LAYOUT_OPTION_COL) {
                child->h = availible_space/fill_count;
                child->w = e->w - ((e->padding.left +  e->padding.right) + (child->margin.left +  child->margin.right));
            }



            child->needs_fill_sizing = false;
        }
    }

    for (int i=0; i<e->children_count; i++) {
        struct Element *child = e->children[i];
        calculate_fill_sizing(child, e);
    }
    return 1;
}

struct Color random_color() {
    struct Color c;
    c.r = rand() % 256;
    c.g = rand() % 256;
    c.b = rand() % 256;
    c.a = 255;
    return c;
}

int calculate_layout(struct Element *e, struct Element *parent) {
    if (!e->needs_layout) {
        return 0;
    }



    float origin_x = e->x + e->padding.left;
    float origin_y = e->y + e->padding.top;

    for (int i=0; i<e->children_count; i++) {
        struct Element *child = e->children[i];

        if (e->layout == LAYOUT_OPTION_ROW) {
            child->x = origin_x + child->margin.left;
            child->y = origin_y + child->margin.top;
            origin_x += child->w + child->margin.left + child->margin.right;
        } else if (e->layout == LAYOUT_OPTION_COL) {
            child->x = origin_x + child->margin.left;
            child->y = origin_y + child->margin.top;
            origin_y += child->h + child->margin.top + child->margin.bottom;
        }

        calculate_layout(child, e);
    }


    return 1;
}

int reset_element_states(struct Element *e, struct Element *parent) {
    if (!e->sui->reset_states) {
        return 0;
    }

    bool amIBeingHit = false;

    if ((e->sui->mouse_x >= e->x && e->sui->mouse_x <= (e->x + e->w)) && (e->sui->mouse_y >= e->y && e->sui->mouse_y <= (e->y + e->h))) {
        amIBeingHit = true;
    }

    printf("x: %f, y: %f\n", e->sui->mouse_x, e->sui->mouse_y);

    if (amIBeingHit == true) {
        e->states.hovered = true;
        e->style.background_color = random_color();
    } else {
        e->states.hovered = false;
    }


    for (int i=0; i<e->children_count; i++) {
        struct Element *child = e->children[i];
        reset_element_states(child, e);
    }
    return 1;

}

int calculate_tree(struct StrandUI *sui) {
    if (!sui || !sui->root) {
        return 0;
    }

    int calc_size = calculate_size(sui->root);
    if (calc_size <= 0) {
        return -1;
    }

    int calc_fill_size = calculate_fill_sizing(sui->root,NULL);
    if (calc_fill_size <= 0) {
        return -1;
    }

    int calc_layout = calculate_layout(sui->root, NULL);
    if (calc_layout <= 0) {
        return -1;
    }

    return 1;
}

int render_elements(cairo_t *cr, struct Element *e, struct Element *parent) {
    if (!e || !e->needs_render) {
        return 0;
    }
    switch (e->type) {
        case ElementType_GENERIC: {
            struct Color c = e->style.background_color;
            cairo_set_source_rgba(cr, c.r / 255.0, c.g / 255.0, c.b / 255.0, c.a / 255.0);
            cairo_set_line_width(cr, e->style.border_width);


            if (e->style.border_radius) {
                cairo_new_sub_path(cr);
                cairo_arc(cr, e->x+e->style.border_radius, e->y+e->style.border_radius, e->style.border_radius, M_PI, 3*M_PI/2);
                cairo_arc(cr, e->x + e->w - e->style.border_radius, e->y+e->style.border_radius, e->style.border_radius, 3*M_PI/2, 2*M_PI);
                cairo_arc(cr, e->x + e->w - e->style.border_radius, e->y + e->w - e->style.border_radius, e->style.border_radius, 0, M_PI/2);
                cairo_arc(cr, e->x + e->style.border_radius, e->y + e->w - e->style.border_radius, e->style.border_radius, M_PI/2, 3*M_PI/2);
                cairo_close_path(cr);

            } else {
                cairo_rectangle(cr, e->x, e->y, e->w, e->h);
            }

            cairo_fill(cr);

            c = e->style.border_color;

            cairo_set_source_rgba(cr, c.r / 255.0, c.g / 255.0, c.b / 255.0, c.a / 255.0);

            cairo_stroke(cr);
            break;
        }
        case ElementType_TEXT: {
            struct Text *t = e->toplevel_element;
            if (!t || !t->layout) {
                printf("Error: this shi sucks, nothing is defined to draw text, exiting  \n");
                return -1;
            }


            struct Color c = e->style.text_color;
            cairo_set_source_rgba(cr, c.r / 255.0, c.g / 255.0, c.b / 255.0, c.a / 255.0);

            cairo_move_to(cr, e->x, e->y);
            pango_cairo_show_layout(cr, t->layout);
        }
    }

    for (int i=0; i<e->children_count; i++) {
        struct Element *child = e->children[i];
        render_elements(cr, child, e);
    }
    return 1;
}