#include "haptics.h"

#include "dsp.h"
#include "gear_foley.h"
#include "mechanism.h"
#include "log.h"

#include <fstream>

namespace dsr2 {

using nlohmann::json;
constexpr int kMaxVariants = 8;

static float jf(const json& j, const char* k, float d) {
    auto it = j.find(k);
    return it != j.end() && it->is_number() ? it->get<float>() : d;
}

static void place(Stereo& dst, const Stereo& src, float delay_ms, float gain = 1.0f) {
    delay_ms = std::max(0.0f, delay_ms);
    size_t off = size_t(dsp::kSR * delay_ms / 1000) * 2;
    if (dst.size() < off + src.size()) dst.resize(off + src.size(), 0.0f);
    for (size_t i = 0; i < src.size(); ++i) dst[off + i] += src[i] * gain;
}

void HapticLibrary::load(const fs::path& recipes_json, GameAudio* game) {
    std::lock_guard<std::recursive_mutex> l(mu_);
    game_ = game;
    buffers_.clear();
    speaker_cache_.clear();
    speaker_reported_.clear();
    kicks_.clear();
    source_.clear();
    std::ifstream in(recipes_json);
    try {
        recipes_ = json::parse(in);
    } catch (const std::exception& e) {
        LOGE("haptics.json: %s", e.what());
        recipes_ = json::object();
    }
    if (!recipes_.contains("bow_anchor"))
        recipes_["bow_anchor"] = {{"layers", json::array({
            {{"type","tone"}, {"hz",95}, {"to_hz",148}, {"attack_ms",14},
             {"decay_ms",17}, {"amp",0.41f}, {"pan",1.0f}}
        })}};
    int n = 0;
    for (auto& [name, r] : recipes_.items()) {
        if (name.empty() || name[0] == '_') continue;
        try {
            render_recipe(name, 0);
            ++n;
        } catch (const std::exception& e) {
            LOGW("recipe %s: %s", name.c_str(), e.what());
        }
    }
    LOGI("haptics: %d recipes", n);
}

Stereo HapticLibrary::synth_layer(const json& L, float fm, int variant, bool audible) {
    const std::string type = L.value("type", "");
    float amp = jf(L, "amp", 1.0f);
    std::vector<float> mono;
    if (type == "click") {
        float hz = clampv(jf(L, "hz", 250) * fm, 10.0f, dsp::kSR * 0.45f), cycles = std::max(0.25f, jf(L, "cycles", 1));
        // A pitched-up one-cycle impulse is nearly inaudible. Keep the audible click about 3 ms long.
        if (audible) cycles = std::max(cycles, 0.003f * hz);
        int n = std::max(2, int(dsp::kSR * cycles / hz));
        mono.resize(n);
        for (int i = 0; i < n; ++i) {
            float w = 0.5f - 0.5f * std::cos(2 * kPi * i / (n - 1));
            mono[i] = std::sin(2 * kPi * hz * i / dsp::kSR) * w * amp;
        }
    } else if (type == "tone") {
        float hz0 = clampv(jf(L, "hz", 60) * fm, 5.0f, dsp::kSR * 0.45f);
        float hz1 = clampv(jf(L, "to_hz", hz0 / fm) * fm, 5.0f, dsp::kSR * 0.45f);
        float att = jf(L, "attack_ms", 1) / 1000, dec = std::max(1e-4f, jf(L, "decay_ms", 50) / 1000);
        if (audible) {
            // On the tiny speaker, long haptic sine tones sound like electronic beeps; keep them as short, dry knocks
            att = std::min(att, 0.004f);
            dec = std::min(dec, 0.022f);
        }
        int n = int(dsp::kSR * (att + 5 * dec));
        mono.resize(n);
        float phase = 0;
        for (int i = 0; i < n; ++i) {
            float t = float(i) / dsp::kSR;
            float f = hz1 + (hz0 - hz1) * std::exp(-t / dec);
            phase += 2 * kPi * f / dsp::kSR;
            float env = t < att ? t / std::max(att, 1e-6f) : std::exp(-(t - att) / dec);
            mono[i] = std::sin(phase) * env * amp;
        }
    } else if (type == "noise") {
        float lo = clampv(jf(L, "lo", 60) * fm, 5.0f, dsp::kSR * 0.40f);
        float hi = clampv(jf(L, "hi", 300) * fm, lo + 10.0f, dsp::kSR * 0.45f);
        float att = jf(L, "attack_ms", 0.5f) / 1000, dec = std::max(1e-4f, jf(L, "decay_ms", 30) / 1000);
        if (audible) {
            // Long bandpass noise bursts sound like a salt shaker on the speaker; clamp to crisp mechanical friction
            att = std::min(att, 0.003f);
            dec = std::min(dec, 0.016f);
        }
        int n = int(dsp::kSR * (att + 5 * dec));
        Rng r((uint64_t(jf(L, "seed", 7)) + uint64_t(variant) * 101) * 7919 + 1);   // each variant its own grain
        dsp::Band band(lo, hi);
        std::vector<float> noise(n + 2400);
        for (auto& s : noise) s = band.run(r.gauss());
        noise.erase(noise.begin(), noise.begin() + 2400);         // let the filter settle
        float pk = 1e-9f;
        for (float s : noise) pk = std::max(pk, std::fabs(s));
        mono.resize(n);
        for (int i = 0; i < n; ++i) {
            float t = float(i) / dsp::kSR;
            float env = t < att ? t / std::max(att, 1e-6f) : std::exp(-(t - att) / dec);
            mono[i] = noise[i] / pk * env * amp;
        }
    } else {
        throw std::runtime_error("unknown layer type " + type);
    }
    float gl, gr;
    dsp::pan_gains(jf(L, "pan", 0), gl, gr);
    Stereo st(mono.size() * 2);
    for (size_t i = 0; i < mono.size(); ++i) {
        st[2 * i] = mono[i] * gl;
        st[2 * i + 1] = mono[i] * gr;
    }
    Stereo out;
    place(out, st, jf(L, "delay_ms", 0));
    return out;
}

const std::vector<Stereo>& HapticLibrary::render_recipe(const std::string& name, int depth, bool audible, float audible_fm) {
    const std::string key = audible ? name + "#spk" + std::to_string(int(std::lround(audible_fm * 10.0f))) : name;
    const float fm = audible ? audible_fm : 1.0f;
    auto it = buffers_.find(key);
    if (it != buffers_.end()) return it->second;
    if (depth > 4) throw std::runtime_error("references nest too deep");
    if (!recipes_.contains(name)) throw std::runtime_error("unknown recipe " + name);
    const json& r = recipes_[name];
    // "variants": N - N takes of a synthesized recipe (each its own noise grain, pitch a few % apart), one picked per
    // play: no two steps on the same ground feel identical
    static const float kJitter[8] = {1.0f, 0.96f, 1.04f, 0.98f, 1.03f, 0.95f, 1.05f, 1.01f};
    const int nvar = audible ? std::clamp(r.value("variants", 1), 1, 4) : std::clamp(r.value("variants", 1), 1, 8);
    std::vector<Stereo> statics(static_cast<size_t>(nvar));
    std::vector<std::vector<Stereo>> variant_layers;
    std::string src = "synth";
    for (const auto& L : r.value("layers", json::array())) {
        std::string type = L.value("type", "");
        if (type == "game" && audible) {
            // Only reached on the speaker path when the actual recording was unavailable.
            if (r.contains("fallback"))
                for (const auto& F : r["fallback"])
                    for (int v = 0; v < nvar; ++v) place(statics[v], synth_layer(F, fm * kJitter[v], v, true), 0);
            continue;
        } else if (type == "game") {
            std::vector<std::shared_ptr<const GameSound>> sounds;
            if (game_) sounds = game_->variants(L.value("bank", ""), L.value("role", "shot"));
            if (sounds.size() > size_t(kMaxVariants)) sounds.resize(kMaxVariants);
            if (!sounds.empty()) {
                src = "game " + L.value("bank", "") + " x" + std::to_string(sounds.size());
                std::vector<Stereo> vs;
                const auto& p = dsp::preset(L.value("convert", "mech"));
                for (const auto& s : sounds) {
                    Stereo b;
                    place(b, dsp::to_haptic(s->mono(), s->rate, p, jf(L, "pan", 0), jf(L, "amp", 1)), jf(L, "delay_ms", 0));
                    vs.push_back(std::move(b));
                }
                variant_layers.push_back(std::move(vs));
            } else if (r.contains("fallback")) {
                for (const auto& F : r["fallback"])
                    for (int v = 0; v < nvar; ++v) place(statics[v], synth_layer(F, fm * kJitter[v], v, audible), 0);
            }
        } else if (type == "ref") {
            const auto& ref = render_recipe(L.value("name", ""), depth + 1, audible, audible_fm);
            for (int v = 0; v < nvar && !ref.empty(); ++v)
                place(statics[v], ref[size_t(v) % ref.size()], jf(L, "delay_ms", 0), jf(L, "amp", 1));
        } else {
            for (int v = 0; v < nvar; ++v) place(statics[v], synth_layer(L, fm * kJitter[v], v, audible), 0);
        }
    }
    float gain = jf(r, "gain", 1);
    size_t count = size_t(nvar);
    for (auto& v : variant_layers) count = std::max(count, v.size());
    std::vector<Stereo> out;
    for (size_t i = 0; i < count; ++i) {
        Stereo b = statics[i % statics.size()];
        for (auto& v : variant_layers) place(b, v[i % v.size()], 0);
        for (auto& s : b) s = clampv(s * gain, -1.0f, 1.0f);
        if (b.empty()) b = {0, 0};
        out.push_back(std::move(b));
    }
    source_[key] = src;
    return buffers_[key] = std::move(out);
}

bool HapticLibrary::has(const std::string& name) {
    std::lock_guard<std::recursive_mutex> l(mu_);
    if (buffers_.count(name)) return true;
    if (!recipes_.contains(name)) return false;
    try { render_recipe(name, 0); } catch (...) { return false; }
    return true;
}

int HapticLibrary::variant_count(const std::string& name) {
    std::lock_guard<std::recursive_mutex> l(mu_);
    auto it = buffers_.find(name);
    return it == buffers_.end() ? 0 : int(it->second.size());
}

std::string HapticLibrary::source(const std::string& name) {
    std::lock_guard<std::recursive_mutex> l(mu_);
    auto it = source_.find(name);
    return it == source_.end() ? "" : it->second;
}

std::vector<std::vector<int>> HapticLibrary::kicks(const std::string& name) {
    std::lock_guard<std::recursive_mutex> l(mu_);
    auto it = kicks_.find(name);
    return it == kicks_.end() ? std::vector<std::vector<int>>{} : it->second;
}

static void respeed(const Stereo& in, float speed, Stereo& out) {
    size_t frames = in.size() / 2;
    if (frames == 0 || speed <= 1e-4f || !std::isfinite(speed)) {
        out.clear();
        return;
    }
    size_t n = std::max<size_t>(1, size_t(frames / speed));
    out.resize(n * 2);
    for (size_t i = 0; i < n; ++i) {
        float p = i * speed;
        size_t a = size_t(p);
        float f = p - a;
        size_t b = std::min(a + 1, frames - 1);
        a = std::min(a, frames - 1);
        out[2 * i] = in[2 * a] * (1 - f) + in[2 * b] * f;
        out[2 * i + 1] = in[2 * a + 1] * (1 - f) + in[2 * b + 1] * f;
    }
}

bool HapticLibrary::render(const Cue& cue, Stereo& out, int* chosen) {
    std::lock_guard<std::recursive_mutex> l(mu_);
    if (!has(cue.name)) return false;
    const auto& vs = buffers_[cue.name];
    int i = cue.variant >= 0 && cue.variant < int(vs.size()) ? cue.variant : rng_.below(int(vs.size()));
    if (chosen) *chosen = i;
    const Stereo& src = vs[size_t(i)];
    if (std::fabs(cue.speed - 1.0f) > 1e-3f) respeed(src, cue.speed, out);
    else out = src;
    if (cue.has_pan) {
        // keep the stronger channel, place it at the requested side
        double el = 0, er = 0;
        for (size_t k = 0; k < out.size(); k += 2) { el += std::fabs(out[k]); er += std::fabs(out[k + 1]); }
        int c = er > el ? 1 : 0;
        float gl, gr;
        dsp::pan_gains(cue.pan, gl, gr);
        for (size_t k = 0; k < out.size(); k += 2) {
            float m = out[k + c];
            out[k] = m * gl;
            out[k + 1] = m * gr;
        }
    }
    for (auto& s : out) s *= cue.gain;
    return true;
}

std::string HapticLibrary::ensure_weapon(const json& prof) {
    std::lock_guard<std::recursive_mutex> l(mu_);
    std::string bank = prof.contains("bank") && prof["bank"].is_string() ? prof["bank"].get<std::string>() : "";
    if (bank.empty() || !game_ || !game_->has_bank(bank)) return "";
    std::string name = prof.value("id", std::string("weapon")) + ":shot";
    if (buffers_.count(name)) return name;
    auto sounds = game_->variants(bank, "shot");
    if (sounds.empty()) return "";
    if (sounds.size() > size_t(kMaxVariants)) sounds.resize(kMaxVariants);
    json audio = prof.value("audio", json::object());
    const auto& p = dsp::preset(audio.value("convert", "handgun"));
    float pan = audio.value("pan", 0.0f), mix = audio.value("synth_mix", 0.4f);
    std::string synth = prof.value("recoil", json::object()).value("haptic", "");
    float step_ms = prof.value("recoil", json::object()).value("trigger", json::object()).value("step_ms", 16.0f);
    const Stereo* thump = nullptr;
    if (!synth.empty() && recipes_.contains(synth)) {
        try { thump = &render_recipe(synth, 0)[0]; } catch (...) {}
    }
    std::vector<Stereo> bufs;
    std::vector<std::vector<int>> kicks;
    for (const auto& s : sounds) {
        std::vector<float> mono = s->mono();
        Stereo b = dsp::to_haptic(mono, s->rate, p, pan, 1.0f - 0.3f * mix);
        if (thump) place(b, *thump, 0, mix);
        for (auto& v : b) v = clampv(v, -1.0f, 1.0f);
        bufs.push_back(std::move(b));
        kicks.push_back(dsp::kick_steps(mono, s->rate, step_ms));
    }
    source_[name] = "game " + bank + " x" + std::to_string(bufs.size()) + (thump ? " + " + synth : "");
    kicks_[name] = std::move(kicks);
    buffers_[name] = std::move(bufs);
    LOGI("weapon shot %s: %s", name.c_str(), source_[name].c_str());
    return name;
}

struct SpeakerSpec {
    SpeakerCategory cat = SpeakerCategory::None;
    const char* bank = "";
    const char* role = "";
    float gain = 1.0f;
    bool carry = false;
};

// Prefer labelled in-game recordings. Only specific equipment actions and two ticks
// can use an audible recipe if the bank has no matching recording.
static const SpeakerSpec& speaker_spec(const std::string& cue) {
    using C = SpeakerCategory;
    static const SpeakerSpec kNone{};
    static const std::map<std::string, SpeakerSpec> m = {
        // --- Actions: louder/longer weapon & gear recordings (off by default) ---
        {"gun_draw", {C::Actions, "", "draw", 1.05f, true}},
        {"gun_holster", {C::Actions, "", "holster", 0.94f, true}},
        {"longarm_draw", {C::Actions, "WEAPONS", "draw", 1.10f, true}},
        {"longarm_holster", {C::Actions, "WEAPONS", "holster", 1.01f, true}},
        {"blade_draw", {C::Actions, "WEAPONS", "blade_sheath", 1.0f, true}},
        {"blade_holster", {C::Actions, "WEAPONS", "blade_sheath", 0.89f, true}},
        {"deadeye_mark", {C::Actions, "", "", 0.73f}},
        {"reel_click", {C::Actions, "", "", 0.47f}},
        {"bow_release", {C::Actions, "WEAPONS", "bow_release", 0.90f}},
        {"lasso_spin", {C::Actions, "WEAPONS", "lasso_spin", 0.85f}},
        {"lasso_throw", {C::Actions, "WEAPONS", "lasso_throw", 0.90f}},
        {"rope_jerk", {C::Actions, "", "rope_jerk", 0.90f}},
        {"rope_catch", {C::Actions, "", "rope_jerk", 0.90f}},
        {"bow_creak", {C::Actions, "", "rope_creak", 0.65f}},
        {"impact_blade", {C::Actions, "", "knife_graze", 0.80f}},
        {"impact_blade_deep", {C::Actions, "", "knife_graze", 0.85f}},
        {"reload_round", {C::Actions, "", "reload", 0.95f}},
        {"reload_shell", {C::Actions, "", "reload", 0.95f}},
        {"stripper_clip", {C::Actions, "", "reload", 0.95f}},
        {"mag_in", {C::Actions, "", "reload", 0.95f}},
        {"mag_out", {C::Actions, "", "reload", 0.95f}},
        {"slide_release", {C::Actions, "", "reload", 0.95f}},
        {"topbreak_open", {C::Actions, "", "reload", 0.95f}},
        {"topbreak_close", {C::Actions, "", "reload", 0.95f}},
        {"breech_open", {C::Actions, "", "reload", 0.95f}},
        {"breech_close", {C::Actions, "", "reload", 0.95f}},
        {"cylinder_gate", {C::Actions, "", "reload", 0.95f}},

        // --- Mech: crisp, short mechanical clicks ---
        {"hammer_cock", {C::Mech, "", "cock", 0.95f}},
        {"hammer_cock_auto", {C::Mech, "", "cock", 0.95f}},
        {"lever_open", {C::Mech, "", "lever_open", 0.95f}},
        {"lever_open_big", {C::Mech, "", "lever_open", 0.95f}},
        {"lever_close", {C::Mech, "", "lever_close", 0.95f}},
        {"lever_close_big", {C::Mech, "", "lever_close", 0.95f}},
        {"lever_cycle", {C::Mech, "", "lever_close", 0.95f}},
        {"lever_cycle_big", {C::Mech, "", "lever_close", 0.95f}},
        {"bolt_open", {C::Mech, "", "bolt_open", 0.95f}},
        {"bolt_close", {C::Mech, "", "bolt_close", 0.95f}},
        {"bolt_cycle", {C::Mech, "", "bolt_close", 0.95f}},
        {"pump_back", {C::Mech, "", "pump_back", 0.95f}},
        {"slide_small_back", {C::Mech, "", "pump_back", 0.95f}},
        {"pump_forward", {C::Mech, "", "pump_forward", 0.95f}},
        {"slide_small_forward", {C::Mech, "", "pump_forward", 0.95f}},
        {"pump_cycle", {C::Mech, "", "pump_forward", 0.95f}},
        {"slide_small_cycle", {C::Mech, "", "pump_forward", 0.95f}},
        {"dry_fire", {C::Mech, "", "dry_fire", 1.00f}},

        // --- Ambient: subtle non-spammy RDR2 weather & skinning recordings ---
        {"rain_drop", {C::Ambient, "WATER", "rain_drop", 0.40f}},
        {"hail_drop", {C::Ambient, "WATER", "hail_drop", 0.50f}},
        {"skin_cut", {C::Ambient, "", "knife_graze", 0.55f}},

        // --- UI: subtle authentic RDR2 wheel / menu recordings ---
        {"wheel_tick", {C::UI, "FRONTEND", "wheel_tick", 0.72f}},
        {"ui_confirm", {C::UI, "FRONTEND", "ui_click", 0.35f}},
    };
    auto it = m.find(cue);
    return it == m.end() ? kNone : it->second;
}

SpeakerCategory HapticLibrary::speaker_category(const std::string& name) {
    return speaker_spec(name).cat;
}

bool SpeakerRouter::allow(const Cue& cue, int mode, bool ambient, bool ui, double now) {
    if (mode <= 0 || cue.gain <= 0.001f) return false;
    const auto& spec = speaker_spec(cue.name);
    switch (spec.cat) {
    case SpeakerCategory::Ambient: return ambient;
    case SpeakerCategory::UI:
        if (!ui) return false;
        // One trigger press may also report a new highlighted slot on the following frame.
        if (cue.name == "wheel_tick") {
            if (now >= last_wheel_ && now - last_wheel_ < 0.055) return false;
            last_wheel_ = now;
        }
        return true;
    case SpeakerCategory::Mech:
        if (mode < 2) return false;
        // A single pull may report the same rearward stroke at two detents.
        if (cue.name == "pump_back" || cue.name == "slide_small_back") {
            if (last_stroke_ == cue.name && now >= last_stroke_t_ && now - last_stroke_t_ < 0.13)
                return false;
            last_stroke_ = cue.name;
            last_stroke_t_ = now;
        } else last_stroke_.clear();
        return true;
    case SpeakerCategory::Actions:
        if (mode < 2) return false;
        // The generic gun_* haptic also fires on non-weapons. Respect the classifier.
        if (spec.carry || cue.name == "bow_creak") return cue.speaker;
        if (cue.name == "reel_click") {
            if (now >= last_reel_ && now - last_reel_ < 0.085) return false;
            last_reel_ = now;
        }
        return true;
    default: return false;
    }
}

// Shape a private playback copy only. The same cached recording can serve a
// draw and a holster with different timing, or another non-carry action.
static void prepare_carry(Stereo& out, float speed, bool recording) {
    if (recording) {
        constexpr size_t lead = dsp::kSR * 4 / 1000;
        constexpr size_t max_trim = dsp::kSR * 70 / 1000;
        const size_t frames = out.size() / 2;
        const size_t scan = std::min(frames, max_trim + lead);
        size_t first = 0;
        while (first < scan && std::fabs(0.5f * (out[2 * first] + out[2 * first + 1])) < 0.0015f) ++first;
        if (first > lead && first < frames)
            out.erase(out.begin(), out.begin() + 2 * (first - lead));
    }
    if (std::isfinite(speed) && speed > 0.0f && std::fabs(speed - 1.0f) > 1e-3f) {
        Stereo original = std::move(out);
        respeed(original, clampv(speed, 0.5f, 2.0f), out);
    }
    const size_t fade = std::min<size_t>(dsp::kSR / 400, out.size() / 2);
    for (size_t i = 0; i < fade; ++i) {
        const float t = float(i) / fade;
        const float gain = t * t * (3 - 2 * t);
        out[2 * i] *= gain;
        out[2 * i + 1] *= gain;
    }
}

bool HapticLibrary::speaker_sound(const Cue& cue, Stereo& out) {
    std::lock_guard<std::recursive_mutex> l(mu_);
    const SpeakerSpec& spec = speaker_spec(cue.name);
    if (spec.cat == SpeakerCategory::None || cue.gain <= 0.001f) return false;
    const bool draw = cue.name == "longarm_draw";
    const bool shoulder = draw || cue.name == "longarm_holster";
    const bool bow = shoulder && cue.carry_bow;
    const std::string label = bow ? (draw ? "bow_draw" : "bow_holster") : cue.name;
    const float speed = std::isfinite(cue.speed) ? clampv(cue.speed, 0.88f, 1.15f) : 1.0f;
    // A long gun uses the same two in-game roles as a sidearm, with a small
    // pitch shift. Keep native audio in memory only and never edit its cache.
    auto finish = [&](const char* source, const char* detail) {
        double energy = 0;
        float peak = 0;
        for (size_t i=0; i+1<out.size(); i+=2) {
            energy += double(out[i])*out[i];
            peak = std::max(peak, std::fabs(out[i]));
        }
        if (peak <= 0.0001f || !std::isfinite(energy)) return false;
        LOGI("Speaker+ %s (%s, %.0f ms, peak %.2f before master, RMS %.3f, %s)",
             label.c_str(), source, 500.0*out.size()/dsp::kSR, peak, std::sqrt(2*energy/out.size()), detail);
        return true;
    };
    auto leather = [&]() {
        auto key = draw ? "leather/take" : "leather/seat";
        auto it = speaker_cache_.find(key);
        if (it == speaker_cache_.end()) it = speaker_cache_.emplace(key, foley::leather(draw)).first;
        out = it->second;
        prepare_carry(out, (bow ? 1.065f : 0.98f)*speed, false);
        const float weight = clampv(cue.gain/0.60f, 0.f, 1.35f);
        for (float& v : out) {
            v *= weight;
            if (std::fabs(v) > 0.82f)
                v = std::copysign(0.82f + 0.07f*std::tanh((std::fabs(v)-0.82f)/0.07f),v);
        }
        return finish("recipe", bow ? "wood and leather" : "leather fallback");
    };
    if (bow) return leather();
    const float scale = clampv(spec.gain * clampv(cue.gain, 0.15f, 1.5f), 0.05f, 1.35f);
    // The controller speaker plays a mono fold-down. Measure that signal after summing,
    // leaving the stereo haptics, Windows endpoint and the user's master volume alone.
    const auto level = [&](bool recorded) {
        float peak = 0.0f;
        double energy = 0;
        for (size_t i = 0; i + 1 < out.size(); i += 2) {
            float mono = 0.5f * (out[i] + out[i + 1]);
            peak = std::max(peak, std::fabs(mono));
            energy += double(mono) * mono;
        }
        if (!(peak > 0.0001f)) return false;
        // The draw recordings have similar peaks but wildly different average levels.
        // Match RMS for recorded equipment. Preserve dynamics on brief mechanical ticks.
        const float rms = float(std::sqrt(2.0 * energy / out.size()));
        const float gain = recorded ? scale * std::min(3.0f, 0.115f / rms)
                                    : std::min(0.90f / peak, scale * std::min(6.0f, 0.90f / peak));
        peak = 0;
        for (size_t i = 0; i + 1 < out.size(); i += 2) {
            float mono = 0.5f * (out[i] + out[i + 1]) * gain;
            if (recorded && std::fabs(mono) > 0.65f)
                mono = std::copysign(0.65f + 0.25f * std::tanh((std::fabs(mono) - 0.65f) * 4.0f), mono);
            peak = std::max(peak, std::fabs(mono));
            out[i] = out[i + 1] = mono;
        }
        if (shoulder && recorded)
            return finish("recording", draw ? "WEAPONS/draw" : "WEAPONS/holster");
        const char* source = recorded ? "recording" : "recipe";
        if (speaker_reported_.emplace(cue.name + "/" + source).second)
            LOGI("Speaker+ %s (%s, %.0f ms, peak %.2f before master)", cue.name.c_str(),
                 source, 500.0 * out.size() / dsp::kSR, peak);
        return true;
    };
    if (game_ && spec.role[0] != '\0') {
        const std::vector<std::string> banks = spec.bank[0] != '\0'
            ? std::vector<std::string>{spec.bank}
            : std::vector<std::string>{cue.bank, std::string("WEAPONS")};
        for (const std::string& bank : banks) {
            if (bank.empty()) continue;
            auto vs = game_->variants(bank, spec.role);
            if (!vs.empty()) {
                const auto& s = vs[size_t(rng_.below(int(vs.size())))];
                std::string ck = bank + "/" + s->key;
                auto cit = speaker_cache_.find(ck);
                if (cit != speaker_cache_.end()) {
                    out = cit->second;
                } else {
                    LOGD("speaker: %s = recording %s/%s (%zu to pick from)", cue.name.c_str(), bank.c_str(), s->key.c_str(), vs.size());
                    std::vector<float> L = dsp::resample(s->left.data(), s->left.size(), s->rate);
                    if (L.empty()) continue;
                    std::vector<float> R = s->right.empty() ? L : dsp::resample(s->right.data(), s->right.size(), s->rate);
                    out.resize(L.size() * 2);
                    for (size_t i = 0; i < L.size(); ++i) {
                        out[2 * i] = L[i];
                        out[2 * i + 1] = R.empty() ? L[i] : R[std::min(i, R.size() - 1)];
                    }
                    speaker_cache_[ck] = out;
                }
                if (shoulder) {
                    prepare_carry(out, 0.95f * speed, true);
                    // Gently soften the very top of the slide, leaving the leather attack intact.
                    float smooth = 0;
                    for (size_t i=0; i+1<out.size(); i+=2) {
                        float dry = (out[i]+out[i+1])*0.5f;
                        smooth += 0.44f*(dry-smooth);
                        out[i] = out[i+1] = 0.81f*dry + 0.19f*smooth;
                    }
                } else if (spec.carry) prepare_carry(out, cue.speed, true);
                if (spec.carry || cue.name == "wheel_tick") {
                    if (level(true)) return true;
                    continue;
                }
                for (float& x : out) x = clampv(x * scale, -1.0f, 1.0f);
                return true;
            }
        }
    }
    if (shoulder) return leather();
    if (spec.cat == SpeakerCategory::Mech || std::string_view(spec.role) == "reload") {
        const int take = cue.variant >= 0 ? cue.variant : rng_.below(2);
        if (!mechanism::render(cue.name, scale, speed, take, out)) return false;
        if (!speaker_reported_.emplace(cue.name + "/foley").second) return true;
        return finish("foley","mechanical action");
    }
    const bool tick = cue.name == "deadeye_mark" || cue.name == "reel_click" || cue.name == "wheel_tick";
    if (!spec.carry && !tick) return false;
    try {
        // The same action timing as the haptics, in a separate cache and audible frequency range.
        const float fm = cue.name == "deadeye_mark" ? 6.5f : cue.name == "reel_click" ? 4.0f : 5.0f;
        const auto& variants = render_recipe(cue.name, 0, true, fm);
        if (variants.empty()) return false;
        out = variants[size_t(rng_.below(int(variants.size())))];
        if (spec.carry) prepare_carry(out, cue.speed, false);
        if (cue.name == "deadeye_mark" || cue.name == "wheel_tick") {
            // A short latch after the initial strike, still shorter than the 35 ms mark interval.
            const auto strike = out;
            place(out, strike, cue.name == "wheel_tick" ? 13.0f : 8.0f, 0.38f);
        }
        return level(false);
    } catch (const std::exception& e) {
        LOGW("Speaker+ %s: %s", cue.name.c_str(), e.what());
        return false;
    }
}

}  // namespace dsr2
