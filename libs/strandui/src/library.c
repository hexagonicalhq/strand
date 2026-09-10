//
// Created by jkoch on 8/1/26.
//

#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <stdint.h>
#include <cairo.h>

enum LayoutMode {
    LAYOUT_OPTION_COL,
    LAYOUT_OPTION_ROW,
    LAYOUT_OPTION_HIDDEN
};

struct Color { uint8_t r, g, b, a; };

enum SizingType {
    FIXED,
    SHRINK,
    FILL
};

struct Gap {
    int top;
    int bottom;
    int left;
    int right;
};

struct Element {
    float x, y, w, h;
    struct Element *parent;

    enum LayoutMode layout;

    enum SizingType width_type;
    enum SizingType height_type;

    struct Gap padding, margin;

    struct Element **children;
    int children_count;
    int children_size;

    bool needs_sizing;
    bool needs_fill_sizing;
    bool needs_layout;
    bool needs_render;

    struct {
        struct Color background_color;
        struct Color text_color;
        struct Color text_background_color;
        int border_radius;
        float border_width;
        struct Color border_color;
    } style;
};

struct Text {
    struct Element *element;
    char *text;

};

struct Button {
    struct Element *element;
    char *label;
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

    e->needs_sizing = true;
    e->needs_layout = true;
    e->needs_render = true;

    /*reassign_buffer(e);*/

    return e;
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
            e->
        }
    }
    return 1;
}

int render_elements(cairo_t *cr, struct Element *e, struct Element *parent) {
    if (!e || !e->needs_render) {
        return 0;
    }



}