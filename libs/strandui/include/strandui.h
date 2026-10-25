//
// Created by jkoch on 9/10/26.
//

#ifndef STRANDUI_H
#define STRANDUI_H

#include <stdint.h>
#include <stdbool.h>
#include <cairo.h>
#include <pango/pango.h>
#include <pango/pangoft2.h>
#include <pango/pangocairo.h>

#include <wayland-client.h>


enum LayoutMode {
    LAYOUT_OPTION_COL,
    LAYOUT_OPTION_ROW,
    LAYOUT_OPTION_HIDDEN
};

enum ImageFillMode {
    IMAGE_FILL_STRETCH,
    IMAGE_FILL_TILE,
    IMAGE_FILL_PRESERVEASPECT
};

struct Color { uint8_t r, g, b, a; };

enum SizingType { FIXED, SHRINK, FILL };

enum ElementType {
    ElementType_GENERIC,
    ElementType_TEXT,
    ElementType_BUTTON,
    ElementType_INPUT
};

struct Gap { int top, bottom, left, right; };

struct StrandUI {
    PangoContext *pango;
    float scale;
    struct Element *root;
    PangoFontMap *fontmap;
    const struct wl_pointer_listener *pointer_listener;
    const struct wl_keyboard_listener *keyboard_listener;

    uint32_t button_action;
    int mouse_x, mouse_y;

    bool reset_states;
};

struct Element {
    enum ElementType type;
    float x, y, w, h;
    struct Element *parent;
    enum LayoutMode layout;
    enum SizingType width_type, height_type;
    struct Gap padding, margin;
    struct Element **children;
    int children_count, children_size;
    bool needs_sizing, needs_fill_sizing, needs_layout, needs_render;
    struct {
        struct Color background_color;
        struct Color text_color;
        struct Color text_background_color;
        int border_radius;
        float border_width;
        struct Color border_color;
        const char *font_string;
        int font_size;
    } style;
    void *toplevel_element;
    struct StrandUI *sui;

    struct {
        bool hovered;
        bool focused;
    } states;

    // handlers
    void (*on_click)(int *mouse_x, int *mouse_y);
    void (*on_hover_enter)(int *mouse_x, int *mouse_y);
    void (*on_hover_leave)(int *mouse_x, int *mouse_y);
};

struct Text {
    struct Element *element;
    char *text;
    PangoLayout *layout;
};

struct Image {
    struct Element *element;
    char *alt;
    char *spritesheet; // sprite sheet path
    int sprite_x, sprite_y, sprite_w, sprite_h;
    enum ImageFillMode *fillmode;
};

struct Button {
    struct Element *element;
};

struct Element *create_element(float x, float y, int width, int height,
                               enum SizingType width_mode, enum SizingType height_mode,
                               enum LayoutMode layout_mode,
                               struct Gap padding, struct Gap margin);
void destroy_element(struct Element *e);
int add_child(struct Element *e, struct Element *child);
int calculate_size(struct Element *e);
int calculate_fill_sizing(struct Element *e, struct Element *parent);
int calculate_layout(struct Element *e, struct Element *parent);
int render_elements(cairo_t *cr, struct Element *e, struct Element *parent);
struct Color random_color(void);

#endif /* STRANDUI_H */