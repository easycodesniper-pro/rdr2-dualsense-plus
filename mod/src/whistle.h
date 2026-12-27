// Stateful whistle detector shared by the WASAPI capture path and offline tests.
#pragma once

#include "dsp.h"

namespace dsr2 {

class WhistleDetector {
public:
    explicit WhistleDetector(float sr)
        : sr_(sr), n_(sr <= 12000 ? 256 : sr <= 30000 ? 512 : sr <= 60000 ? 1024 : sr <= 120000 ? 2048 : 4096),
          bin_hz_(sr / n_), band_lo_(bin(250)), band_hi_(bin(6000)), frame_(n_), window_(n_), spec_(n_),
          powers_(band_hi_ - band_lo_ + 1) {
        for (int i = 0; i < n_; ++i) window_[i] = 0.5f - 0.5f * std::cos(2 * kPi * i / (n_ - 1));
    }

    // Return the pitch once per tone. A tone starting during Arthur's reply stays
    // suppressed until it ends, even if the cooldown expires in the middle.
    float push(float left, float right, float sensitivity, bool cooling) {
        frame_[count_++] = {left, right};
        if (count_ < n_) return 0;
        const float result = analyze(sensitivity, cooling);
        count_ = n_ / 2;
        std::copy(frame_.begin() + count_, frame_.end(), frame_.begin());
        return result;
    }

    float level() const { return level_; }

    void reset() {
        if (count_) std::fill(frame_.begin(), frame_.end(), Pair{});
        count_ = 0;
        low_bg_ = level_ = 0;
        end_tone();
    }

private:
    struct Pair { float left, right; };
    const float sr_;
    const int n_;
    const float bin_hz_;
    const int band_lo_, band_hi_;
    std::vector<Pair> frame_;
    std::vector<float> window_;
    std::vector<std::complex<float>> spec_;
    std::vector<float> powers_;
    int count_ = 0, hits_ = 0, span_ = 0, clear_ = 0, misses_ = 0;
    float low_bg_ = 0, level_ = 0, last_hz_ = 0;
    bool held_ = false;

    int bin(float hz) const { return clampv(int(hz / bin_hz_ + 0.5f), 1, n_ / 2 - 1); }
    void end_tone() {
        hits_ = span_ = clear_ = misses_ = 0;
        last_hz_ = 0;
        held_ = false;
    }

    float analyze(float sens, bool cooling) {
        // Normally mix stereo for noise rejection. If one channel is nearly
        // silent or the two cancel, use the stronger channel for this window.
        float l = 0, r = 0, sum = 0;
        for (auto [a, b] : frame_) {
            l += a * a;
            r += b * b;
            sum += (a + b) * (a + b);
        }
        const bool mix = sum > 1.5f * std::max(l, r);
        level_ = 0;
        for (int i = 0; i < n_; ++i) {
            auto [a, b] = frame_[i];
            const float s = mix ? (a + b) * 0.5f : (l >= r ? a : b);
            level_ = std::max(level_, std::fabs(s));
            spec_[i] = {s * window_[i], 0};
        }
        dsp::fft(spec_);
        const int lo = bin(700), hi = bin(4100);
        int best = lo;
        float total = 0, peak = 0, low = 0;
        for (int k = band_lo_; k <= band_hi_; ++k) {
            const float p = std::norm(spec_[k]);
            powers_[k - band_lo_] = p;
            total += p;
            if (k >= lo && k <= hi && p > peak) { peak = p; best = k; }
        }
        auto energy = [&](int center) {
            float e = 0;
            for (int k = std::max(1, center - 2); k <= std::min(n_ / 2 - 1, center + 2); ++k)
                e += std::norm(spec_[k]);
            return e;
        };
        const float tone = energy(best);
        for (int k = bin(80); k <= bin(400); ++k) low += std::norm(spec_[k]);
        const bool voiced = (low > 4 * low_bg_ && low > 0.35f * tone) ||
                            energy(bin(best * bin_hz_ / 2)) > 0.35f * tone ||
                            energy(bin(best * bin_hz_ / 3)) > 0.35f * tone;
        low_bg_ = low_bg_ <= 0 ? low : low_bg_ + 0.02f * (std::min(low, 3 * low_bg_) - low_bg_);
        const auto mid = powers_.begin() + powers_.size() / 2;
        std::nth_element(powers_.begin(), mid, powers_.end());
        const float hz = best * bin_hz_;
        // A real local maximum at the band edge is fine. Reject just the slope
        // of a louder out-of-band sound. Integrating the Hann main lobe keeps
        // a soft gliding whistle from dropping out between FFT bins.
        const bool local = peak > std::norm(spec_[best - 1]) && peak >= std::norm(spec_[best + 1]);
        const float amplitude = std::sqrt(tone / 1.5f) * (4.0f / n_);
        const float purity = tone / std::max(1e-12f, total);
        const float s = clampv(sens, 0.3f, 2.0f);
        const bool tonal = local && !voiced && amplitude > 0.0023f / s &&
                           peak > (144.0f / s) * std::max(*mid, 1e-14f) &&
                           purity > std::max(hz < 900 ? 0.65f : 0.40f, std::min(0.90f, 0.55f / std::sqrt(s)));
        const bool steady = !hits_ || std::fabs(hz - last_hz_) <= std::max(2 * bin_hz_, 0.12f * last_hz_);
        ++span_;
        if (!tonal || !steady) {
            if (!hits_ || ++misses_ > 2) end_tone();
            return 0;
        }
        last_hz_ = hz;
        misses_ = 0;
        held_ = held_ || cooling;
        if (held_) return 0;
        ++hits_;
        if (hz >= 900 && purity > 0.72f) ++clear_;
        // Short, clean whistles need ~100 ms. Weaker or lower pitches need
        // ~130 ms. Prevent isolated notes accumulating across repeated gaps.
        const float need = 4 * clear_ >= 3 * hits_ ? 0.095f : 0.13f;
        if (hits_ * (n_ / 2) < need * sr_ || 4 * hits_ < 3 * span_) return 0;
        held_ = true;
        return hz;
    }
};

}  // namespace dsr2
