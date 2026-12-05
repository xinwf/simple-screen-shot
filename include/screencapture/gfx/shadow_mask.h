#pragma once
#include <cairo/cairo.h>

namespace sc::gfx {

// Draws the soft "glass" shadow ring used by pinned images and by the
// recording frame. `sm` is the ring thickness in device pixels; `cw`/`ch`
// are the dimensions of the untouched inner rectangle (also device pixels).
// The four edges use linear gradients and the four corners radial gradients,
// so the shadow fades out in every direction without a bitmap asset.
void drawShadowMask(cairo_t* cr, float sm, float cw, float ch, float maxAlpha = 0.6f);

} // namespace sc::gfx
