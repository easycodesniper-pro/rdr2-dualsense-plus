// A single fresh PS press can dispatch at most one NVIDIA shortcut.
#pragma once

#include "common.h"

namespace dsr2 {

enum class PsAction { None, Overlay, Screenshot };

class PsGesture {
public:
    void reset() { *this = PsGesture{}; }
    bool pending() const { return state_ == State::Pressed; }

    // Called only for new HID reports. Ignore the PS press used to wake a pad,
    // as well as incomplete presses spanning a disconnect or focus change.
    PsAction update(double t, bool down, bool foreground, double hold_s) {
        if (t < last_ || t - last_ > 0.25) reset();
        last_ = t;
        if (!foreground || state_ == State::WaitRelease) {
            state_ = down ? State::WaitRelease : State::Idle;
            return PsAction::None;
        }
        if (state_ == State::Idle) {
            if (down) {
                state_ = t < rearm_ ? State::WaitRelease : State::Pressed;
                since_ = t;
            }
            return PsAction::None;
        }
        const bool held = t >= since_ + hold_s;
        if (down && !held) return PsAction::None;
        state_ = down ? State::WaitRelease : State::Idle;
        if (t < since_ + 0.025) return PsAction::None;
        rearm_ = t + 0.18;
        return held ? PsAction::Screenshot : PsAction::Overlay;
    }

private:
    enum class State { WaitRelease, Idle, Pressed };
    State state_ = State::WaitRelease;
    double since_ = 0, last_ = -1, rearm_ = 0;
};

inline std::array<INPUT, 4> ps_chord(PsAction action) {
    std::array<INPUT, 4> keys{};
    const WORD vk = action == PsAction::Screenshot ? VK_F1 : 'Z';
    for (size_t i = 0; i < keys.size(); ++i) {
        auto& k = keys[i];
        k.type = INPUT_KEYBOARD;
        k.ki.wVk = (i == 0 || i == 3) ? VK_MENU : vk;
        k.ki.wScan = WORD(MapVirtualKeyW(k.ki.wVk, MAPVK_VK_TO_VSC));
        k.ki.dwFlags = i < 2 ? 0 : KEYEVENTF_KEYUP;
    }
    return keys;
}

}  // namespace dsr2
