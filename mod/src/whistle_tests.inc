    // Synthetic, in-memory input only. These tests never open a microphone.
    {
        auto tone = [](WhistleDetector& d, int ms, float start, float finish, float amp,
                       float sens = 1.6f, float right = 1.0f, bool cooling = false, int sr = 48000) {
            int count = 0;
            const int n = sr * ms / 1000;
            double phase = 0;
            for (int i = 0; i < n; ++i) {
                phase += 2.0 * kPi * (start + (finish - start) * i / n) / sr;
                const float sample = amp * float(std::sin(phase));
                count += d.push(sample, sample * right, sens, cooling) > 0;
            }
            return count;
        };
        WhistleDetector w(48000);
        CHECK(tone(w, 125, 1030, 1190, 0.0019f, 1.0f) == 0, "quiet whistle below normal threshold");
        w.reset();
        CHECK(tone(w, 125, 1030, 1190, 0.0019f) == 1, "brief quiet upward whistle at higher sensitivity");
        w.reset();
        CHECK(tone(w, 200, 790, 735, 0.004f) == 1, "sustained lower whistle");
        w.reset();
        CHECK(tone(w, 180, 1600, 1050, 0.002f, 1.6f, -1) == 1, "opposite-phase stereo must not cancel");
        w.reset();
        CHECK(tone(w, 180, 1125, 1125, 0.002f, 1.6f, 0) == 1, "quiet single active channel");
        w.reset();
        CHECK(tone(w, 60, 1125, 1125, 0.1f) == 0, "short beep ignored");
        w.reset();
        CHECK(tone(w, 65, 1125, 1125, 0.1f) == 0, "mute / discontinuity cannot stitch short tones");
        w.reset();
        CHECK(tone(w, 300, 600, 600, 0.04f) == 0, "out-of-band slope ignored");
        w.reset();
        int count = 0;
        uint32_t seed = 1;
        for (int i = 0; i < 24000; ++i) {
            seed = 1664525u * seed + 1013904223u;
            const float x = (float(seed >> 8) / 8388608.0f - 1) * 0.07f;
            count += w.push(x, x, 2, false) > 0;
        }
        CHECK(count == 0, "broadband noise ignored at maximum sensitivity");
        w.reset();
        count = 0;
        for (int i = 0; i < 24000; ++i) {
            const float t = 2 * kPi * i / 48000;
            const float x = 0.04f * std::sin(180 * t) + 0.03f * std::sin(540 * t) + 0.04f * std::sin(1080 * t);
            count += w.push(x, x, 2, false) > 0;
        }
        CHECK(count == 0, "harmonically voiced sound rejected");
        w.reset();
        int echo = tone(w, 200, 1125, 1125, 0.1f, 1.6f, 1, true);
        echo += tone(w, 250, 1125, 1125, 0.1f);
        CHECK(echo == 0, "reply crossing cooldown boundary is still blocked");
        tone(w, 100, 0, 0, 0);
        CHECK(tone(w, 500, 1125, 1125, 0.1f) == 1, "one detection per whistle after echo");
        tone(w, 100, 0, 0, 0);
        CHECK(tone(w, 180, 1125, 1125, 0.1f) == 1, "ignored menu candidate consumes no cooldown");
        for (int sr : {16000, 44100, 96000}) {
            WhistleDetector other{float(sr)};
            CHECK(tone(other, 165, 1100, 1300, 0.002f, 1.6f, 1, false, sr) == 1, "whistle timing across sample rates");
        }
    }
