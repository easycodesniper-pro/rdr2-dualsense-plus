// Controller speaker only. Keep the low-frequency grip recipes independent.
#pragma once
#include "mechanism_foley.h"
#include "dsp.h"
#include <span>
#include <string_view>

namespace dsr2::mechanism {

inline bool render(std::string_view name, float gain, float speed, int variation,
                   std::vector<float>& stereo) {
    stereo.clear();
    const float rate = speed * (variation & 1 ? 1.018f : 0.983f);
    auto play = [&](std::span<const std::int16_t> sample, float pitch, float weight, int at_ms = 0) {
        std::vector<float> pcm(sample.size());
        const float scale = std::min(0.79f, weight * gain) / 32768.0f;
        for (size_t i = 0; i < sample.size(); ++i) pcm[i] = sample[i] * scale;
        auto mono = dsp::resample(pcm.data(), pcm.size(), int(24000 * pitch * rate));
        const size_t offset = size_t(at_ms * dsp::kSR / (1000.0f * speed));
        stereo.resize(2 * std::max(stereo.size()/2, offset + mono.size()), 0.0f);
        for (size_t i = 0; i < mono.size(); ++i) {
            stereo[2*(i+offset)] += mono[i];
            stereo[2*(i+offset)+1] += mono[i];
        }
    };
    // Manually actuated weapons already send both halves on separate events.
    // Only an explicit single cycle needs both sounds scheduled here.
    if (name == "lever_open" || name == "lever_open_big" || name == "lever_close" ||
        name == "lever_close_big" || name == "lever_cycle" || name == "lever_cycle_big") {
        const bool heavy = name.ends_with("_big");
        const bool cycle = name.starts_with("lever_cycle");
        if (cycle || name.starts_with("lever_open")) play(lever, heavy ? 0.90f : 1.03f, 0.51f);
        if (cycle || name.starts_with("lever_close")) play(shut, heavy ? 0.83f : 0.98f, 0.66f, cycle ? 156 : 0);
    } else if (name == "bolt_open" || name == "bolt_close" || name == "bolt_cycle") {
        if (name != "bolt_close") play(slide, 0.96f, 0.56f);
        if (name != "bolt_open") play(latch, 0.84f, 0.64f, name == "bolt_cycle" ? 175 : 0);
    } else if (name == "pump_back" || name == "pump_forward" || name == "pump_cycle") {
        if (name != "pump_forward") play(rack, 0.80f, 0.58f);
        if (name != "pump_back") play(slide, 0.89f, 0.64f, name == "pump_cycle" ? 161 : 0);
    } else if (name == "slide_small_back" || name == "slide_small_forward" || name == "slide_small_cycle") {
        if (name != "slide_small_forward") play(rack, 1.15f, 0.47f);
        if (name != "slide_small_back") play(latch, 1.10f, 0.54f, name == "slide_small_cycle" ? 109 : 0);
    } else if (name == "hammer_cock") play(latch, 1.01f, 0.51f);
    else if (name == "hammer_cock_auto") play(pawl, 1.04f, 0.38f);
    else if (name == "dry_fire") play(pawl, 0.89f, 0.44f);
    else if (name == "reload_round") play(round, 1.08f, 0.34f);
    else if (name == "reload_shell") play(round, 0.82f, 0.39f);
    else if (name == "mag_in") play(shut, 0.91f, 0.56f);
    else if (name == "mag_out") play(lever, 1.09f, 0.42f);
    else if (name == "stripper_clip") play(slide, 1.08f, 0.47f);
    else if (name == "slide_release") play(rack, 1.12f, 0.56f);
    else if (name == "breech_open") play(lever, 0.93f, 0.50f);
    else if (name == "breech_close") play(shut, 0.86f, 0.67f);
    else if (name == "topbreak_open") play(rack, 1.09f, 0.48f);
    else if (name == "topbreak_close") play(latch, 0.95f, 0.58f);
    else if (name == "cylinder_gate") play(pawl, 0.94f, 0.39f);
    return !stereo.empty();
}
} // namespace dsr2::mechanism
