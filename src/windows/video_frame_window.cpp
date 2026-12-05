#include "screencapture/windows/video_frame_window.h"
#include "screencapture/gfx/shadow_mask.h"
#include "screencapture/gfx/text_layout.h"
#include <algorithm>
#include <cmath>

namespace sc::windows {

void VideoFrameWindow::start(const core::RectI& rect, const std::string& hint) {
    rect_ = rect;
    hint_ = hint;
    const int sm = std::max(12, static_cast<int>(std::lround(24.f * dpi)));
    margin_ = static_cast<float>(sm);
    core::RectF bounds{
        static_cast<float>(rect.left - sm), static_cast<float>(rect.top - sm),
        static_cast<float>(rect.right + sm), static_cast<float>(rect.bottom + sm)};
    create("ScreenCapture Recording", bounds,
           {sc::ui::WindowFlag::Topmost, sc::ui::WindowFlag::ToolWindow,
            sc::ui::WindowFlag::NoActivate});
    // Every click (including on the glass ring) goes straight to the desktop.
    setMouseTransparent(true);
    blinkOn_ = true;
    rebuildBadge();
    setTimer(600, kBlinkTimer);
    refresh();
}

void VideoFrameWindow::onTimer(uint32_t id) {
    if (id != kBlinkTimer) return;
    blinkOn_ = !blinkOn_;
    refresh();
}

void VideoFrameWindow::setTimerText(const std::string& text) {
    if (timerText_ == text) return;
    timerText_ = text;
    rebuildBadge();
    refresh();
}

void VideoFrameWindow::rebuildBadge() {
    if (hint_.empty()) {
        badgeLayout_ = std::make_unique<gfx::TextLayout>("● " + timerText_,
                                                         11.f * dpi, 2000.f, 2000.f, "Sans");
    } else {
        badgeLayout_ = std::make_unique<gfx::TextLayout>(
            "● " + timerText_ + "   " + hint_, 11.f * dpi, 2000.f, 2000.f, "Sans");
    }
    badgeLayout_->setBold(true);
}

void VideoFrameWindow::onPaint(gfx::CanvasContext& ctx) {
    ctx.clear({0.f, 0.f, 0.f, 0.f});

    const float sm = margin_;
    const float cw = static_cast<float>(rect_.width());
    const float ch = static_cast<float>(rect_.height());
    if (sm <= 0.f || cw <= 0.f || ch <= 0.f) return;

    // Same visual language as PinWindow: soft glass shadow around the content.
    sc::gfx::drawShadowMask(ctx.native(), sm, cw, ch, 0.58f);

    core::RectF inner{sm, sm, sm + cw, sm + ch};
    // Blink only while actually recording; selection stays a solid red frame.
    const auto frameColor = blinkOn_
        ? core::ColorRgba::fromHex(0xFF4D4F)
        : core::ColorRgba::fromRgbaHex(0xFF4D4F44);
    ctx.strokeRect(inner, frameColor, (blinkOn_ ? 2.f : 1.f) * dpi);
    ctx.strokeRect(core::RectF{inner.left + 1.f, inner.top + 1.f,
                               inner.right - 1.f, inner.bottom - 1.f},
                   blinkOn_ ? core::ColorRgba::fromRgbaHex(0xFFFFFF55)
                            : core::ColorRgba::fromRgbaHex(0xFFFFFF20), 1.f);

    // The badge lives in the bottom shadow band, i.e. OUTSIDE the ffmpeg grab
    // rectangle, so it can never be baked into the recorded video.
    if (badgeLayout_) {
        auto m = badgeLayout_->metrics();
        const float h = std::min(m.height + 6.f * dpi, sm - 2.f);
        const float w = std::min(m.width + 14.f * dpi, cw);
        if (w > 8.f && h > 8.f) {
            core::RectF badge{sm + 3.f * dpi, sm + ch + (sm - h) * 0.5f,
                              sm + 3.f * dpi + w, sm + ch + (sm - h) * 0.5f + h};
            ctx.fillRoundedRect(badge, 4.f * dpi, core::ColorRgba::fromRgbaHex(0x141414E0));
            ctx.drawText(badge.left + 7.f * dpi, badge.top + 2.f * dpi,
                         *badgeLayout_, core::ColorRgba::fromHex(0xFFFFFF));
        }
    }
}

} // namespace sc::windows
