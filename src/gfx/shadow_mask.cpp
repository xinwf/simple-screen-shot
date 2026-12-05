#include "screencapture/gfx/shadow_mask.h"
#include <algorithm>

namespace sc::gfx {

void drawShadowMask(cairo_t* cr, float sm, float cw, float ch, float maxAlpha) {
    const float a = std::clamp(maxAlpha, 0.f, 1.f);
    if (sm <= 0.f || cw <= 0.f || ch <= 0.f || a <= 0.f) return;

    auto edge = [&](float x0, float y0, float x1, float y1,
                    float rx, float ry, float rw, float rh,
                    float innerAlpha, float outerAlpha) {
        cairo_pattern_t* pat = cairo_pattern_create_linear(x0, y0, x1, y1);
        cairo_pattern_add_color_stop_rgba(pat, 0.0, 0.0, 0.0, 0.0, innerAlpha);
        cairo_pattern_add_color_stop_rgba(pat, 1.0, 0.0, 0.0, 0.0, outerAlpha);
        cairo_set_source(cr, pat);
        cairo_rectangle(cr, rx, ry, rw, rh);
        cairo_fill(cr);
        cairo_pattern_destroy(pat);
    };

    // Top: transparent outside -> opaque at the inner edge.
    edge(0.f, 0.f, 0.f, sm, sm, 0.f, cw, sm, 0.f, a);
    // Bottom: opaque at the inner edge -> transparent outside.
    edge(0.f, sm + ch, 0.f, sm + ch + sm, sm, sm + ch, cw, sm, a, 0.f);
    // Left: transparent outside -> opaque at the inner edge.
    edge(0.f, 0.f, sm, 0.f, 0.f, sm, sm, ch, 0.f, a);
    // Right: opaque at the inner edge -> transparent outside.
    edge(sm + cw, 0.f, sm + cw + sm, 0.f, sm + cw, sm, sm, ch, a, 0.f);

    auto corner = [&](float cx, float cy, float rx, float ry) {
        cairo_pattern_t* pat = cairo_pattern_create_radial(cx, cy, 0.f, cx, cy, sm);
        cairo_pattern_add_color_stop_rgba(pat, 0.0, 0.0, 0.0, 0.0, a);
        cairo_pattern_add_color_stop_rgba(pat, 1.0, 0.0, 0.0, 0.0, 0.0);
        cairo_set_source(cr, pat);
        cairo_rectangle(cr, rx, ry, sm, sm);
        cairo_fill(cr);
        cairo_pattern_destroy(pat);
    };

    corner(sm, sm, 0.f, 0.f);
    corner(sm + cw, sm, sm + cw, 0.f);
    corner(sm, sm + ch, 0.f, sm + ch);
    corner(sm + cw, sm + ch, sm + cw, sm + ch);
}

} // namespace sc::gfx
