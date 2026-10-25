//
// Created by jkoch on 10/11/26.
//
#include <strandwl/client.h>
#include <cairo/cairo.h>
#include <time.h>

// Stub/test
//TODO: Actually make startmenu launch and animate correctly+show data

struct app_state {
    struct timespec start_time;
};


float cubicBezier(float p1x, float p1y, float p2x, float p2y, float t) {
    // Cubic Bézier formula components for Y:
    // B(t) = (1-t)^3*0 + 3(1-t)^2*t*y1 + 3(1-t)*t^2*y2 + t^3*1
    float u = 1.0f - t;
    float tt = t * t;
    float uu = u * u;
    float uuu = uu * u;
    float ttt = tt * t;

    // Assuming x approximates t well enough for simple tweens,
    // we evaluate the Y curve progression:
    float y = (3.0f * uu * t * p1y) + (3.0f * u * tt * p2y) + ttt;
    return y;
}

float lerp(float start, float end, float t) {
    return start + (end - start) * t;
}

void draw(void *data, struct strandwl_buffer *buffer, int width, int height) {
    struct app_state *state = (struct app_state *)data;

    struct timespec current_time;
    clock_gettime(CLOCK_MONOTONIC, &current_time);

    double elapsed_seconds =
        (current_time.tv_sec - state->start_time.tv_sec) +
        (current_time.tv_nsec - state->start_time.tv_nsec) / 1e9;

    int stride = cairo_format_stride_for_width(CAIRO_FORMAT_ARGB32, width);

    cairo_surface_t *phy_surface = cairo_image_surface_create_for_data((unsigned char*)buffer->shm_data, CAIRO_FORMAT_ARGB32, width, height, stride);
    cairo_t *phy_cr = cairo_create(phy_surface);


    cairo_surface_t *surface = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, 350, 400);
    cairo_t *cr = cairo_create(surface);


    cairo_set_source_rgba(phy_cr, 0, 0, 0,0);
    cairo_set_operator(phy_cr, CAIRO_OPERATOR_SOURCE);
    cairo_paint(phy_cr);
    cairo_set_operator(phy_cr, CAIRO_OPERATOR_OVER);


    cairo_set_source_rgba(cr, 1,1,1,1);
    cairo_paint(cr);

    float easedT = cubicBezier(0.45f, 1.45f, 0.8f, 1.0f, elapsed_seconds/0.2);

    if (elapsed_seconds >= 5) {
        clock_gettime(CLOCK_MONOTONIC, &state->start_time);
    }
    float result;
    if (elapsed_seconds<= 0.2) {
        result = lerp(425, 25, easedT);
    } else {
        result = 25;
    }


    cairo_set_source_surface(phy_cr, surface, 0, result);
    cairo_paint(phy_cr);

    // Clean up Cairo
    cairo_destroy(phy_cr);
    cairo_destroy(cr);
    cairo_surface_destroy(phy_surface);
    cairo_surface_destroy(surface);
}

static struct strandwl_listener listener = {
    .draw = draw
};

int main(void) {
    struct app_state state;
    clock_gettime(CLOCK_MONOTONIC, &state.start_time);

    struct strandwl_display *display = strandwl_create_display(&shm_formats[0], true);
    struct strandwl_window *window = strandwl_create_window(display, 350, 425, "start", "org.hexagonical.strand.startmenu");

    strandwl_register_listener(window, &listener, &state);

    strandwl_run_window(window, display);
    return 0;
}