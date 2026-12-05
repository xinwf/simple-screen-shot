#pragma once
#include "screencapture/ui/base_window.h"
#include <memory>
#include <string>

namespace sc::windows {

// Lightweight, fully click-through topmost frame shown while a screen
// recording is in progress. The inner rectangle is left completely empty so
// the live desktop underneath stays visible and interactive; the surrounding
// ring reuses the same gradient shadow as pinned screenshots.
class VideoFrameWindow : public sc::ui::BaseWindow {
public:
    void start(const core::RectI& rect, const std::string& hint);
    void setTimerText(const std::string& text);

    void onPaint(gfx::CanvasContext& ctx) override;
    void onTimer(uint32_t id) override;

private:
    void rebuildBadge();

    static constexpr uint32_t kBlinkTimer = 301;

    core::RectI rect_{};
    std::string hint_;
    std::string timerText_{"00:00"};
    float margin_{0.f};
    bool blinkOn_{true};
    std::unique_ptr<gfx::TextLayout> badgeLayout_;
};

} // namespace sc::windows
