#pragma once
#include <string>

namespace sc::core {

// Owns the two global X11 grabs: start capture and stop video recording.
// Registering one must never drop the other (the settings dialog used to
// unregister everything and only restore the capture key).
class HotkeyManager {
public:
    static void registerAll();
    static bool applyCapture(const std::string& spec);
    static bool applyStopVideo(const std::string& spec);
    static void resetCapture();
    static void resetStopVideo();
};

} // namespace sc::core
