#include "screencapture/core/hotkey_manager.h"
#include "screencapture/core/config_manager.h"
#include "screencapture/platform/global_shortcut.h"
#include "screencapture/windows/capture_window.h"

namespace sc::core {
namespace {

std::function<void()> captureCallback() {
    return []() {
        if (!windows::CaptureWindow::hasWindow()) windows::CaptureWindow::init();
    };
}

std::function<void()> stopVideoCallback() {
    return []() { windows::CaptureWindow::stopVideoByHotkey(); };
}

void registerBoth() {
    auto* shortcuts = platform::GlobalShortcut::get();
    shortcuts->registerHotkey(ConfigManager::get()->getShortcutKey("cap"), captureCallback());
    shortcuts->registerHotkey(ConfigManager::get()->getShortcutKey("stopVideo"), stopVideoCallback());
}

void unregisterAll() {
    platform::GlobalShortcut::get()->unregisterAll();
}

} // namespace

void HotkeyManager::registerAll() {
    unregisterAll();
    registerBoth();
}

bool HotkeyManager::applyCapture(const std::string& spec) {
    auto* cfg = ConfigManager::get();
    unregisterAll();
    if (!platform::GlobalShortcut::get()->registerHotkey(spec, captureCallback())) {
        registerBoth();
        return false;
    }
    cfg->setShortcutKey("cap", spec);
    platform::GlobalShortcut::get()->registerHotkey(cfg->getShortcutKey("stopVideo"), stopVideoCallback());
    return true;
}

bool HotkeyManager::applyStopVideo(const std::string& spec) {
    auto* cfg = ConfigManager::get();
    unregisterAll();
    if (!platform::GlobalShortcut::get()->registerHotkey(spec, stopVideoCallback())) {
        registerBoth();
        return false;
    }
    cfg->setShortcutKey("stopVideo", spec);
    platform::GlobalShortcut::get()->registerHotkey(cfg->getShortcutKey("cap"), captureCallback());
    return true;
}

void HotkeyManager::resetCapture() {
    ConfigManager::get()->setShortcutKey("cap", "Ctrl+Alt+A");
    registerAll();
}

void HotkeyManager::resetStopVideo() {
    ConfigManager::get()->setShortcutKey("stopVideo", "Ctrl+Alt+S");
    registerAll();
}

} // namespace sc::core
