    {
        // 62.5 Hz world snapshots, 250 Hz controller reports. Unlike a gun, a bow
        // should not fire on the rising edge of RT in the standalone Rig.
        auto pose = [](Rig& r, float metres, int frames, int rt = 255, int lt = 200) {
            r.game_fires = false;
            r.hints.valid = true;
            r.hints.hip_fire = lt == 0;
            r.hints.bow_span = metres;
            for (int i = 0; i < frames; ++i) {
                r.hints.bow_frame_t = r.t;
                r.feed({rt, rt, rt, rt}, 0, lt);
            }
        };
        auto force = [](const Rig& r) { return fx::zones_of(r.frames.back().r2)[9]; };

        // First reports arrive before the hands have appreciably moved.
        Rig fast(cat.resolve_name("WEAPON_BOW"));
        pose(fast, 0.297f, 2, 0);
        const auto armed = fx::zones_of(fast.frames.back().r2);
        CHECK((armed == std::array<int,10>{0,1,2,3,4,5,5,5,5,5}),
              "The complete spatial ramp is armed before R2 starts moving");
        bool preloaded = true;
        for (int raw : {26, 52, 80, 105, 128, 205, 255}) {
            pose(fast, 0.297f, 1, raw);
            preloaded &= fx::zones_of(fast.frames.back().r2) == armed &&
                         fast.frames.back().game_rt == (raw < 51 ? 0 : 255);
        }
        CHECK(preloaded && !fast.count("bow_anchor"), "Fast physical pull stays progressive with a stationary pose");
        pose(fast, 0.557f, 16);
        const auto loaded = fx::zones_of(fast.frames.back().r2);
        CHECK(loaded[0] == 0 && loaded[1] == 4 && loaded[2] == 8 && loaded[9] == 8 &&
              fast.count("bow_anchor") == 1, "Full draw loads all zones past the short lead-in with one grip accent");
        printf("  Bow 1.8: travel:");
        for (int n : armed) printf(" %d", n);
        printf("\n");

        // Only the rest and end spans come from observed poses. Interpolate
        // the intermediate frames at two rates, keeping physical R2 bottomed.
        for (int reports : {4, 10}) {
            Rig draw(cat.resolve_name("WEAPON_BOW"));
            draw.game_fires = false;
            draw.hints.valid = true;
            draw.hints.hip_fire = false;
            const float end = reports == 4 ? 0.556f : 0.558f;
            const int steps = reports == 4 ? 56 : 22;
            std::set<int> levels;
            int last = 0;
            bool smooth = true;
            for (int i = 0; i <= steps; ++i) {
                draw.hints.bow_frame_t = draw.t;
                draw.hints.bow_span = 0.297f + (end - 0.297f) * i / steps;
                draw.feed(std::vector<int>(reports, 255), 0, 200);
                const int level = force(draw);
                levels.insert(level);
                smooth &= level >= last && (!last || level - last <= 1) && draw.frames.back().game_rt == 255;
                last = level;
            }
            CHECK(smooth && levels.size() == 4 && *levels.begin() == 5 && last == 8,
                  "R2 stays fully pulled while the remaining four resistance levels rise with arm motion");
            printf("  Bow 1.8: %.3f m, %.1f Hz, bottomed R2 force:", end, 250.0 / reports);
            for (int n : levels) printf(" %d", n);
            printf("\n");
            draw.hints.dead_eye = true;
            draw.hints.deadeye_marks = 1;
            pose(draw, end, 1);
            CHECK(draw.frames.back().r2[0] == fx::FEEDBACK && force(draw) == 8,
                  "Dead Eye marking cannot interrupt the string with on/off vibration");
            draw.hints.dead_eye = false;
            pose(draw, end, 330);
            int lowest = 8, highest = 0;
            for (auto it = draw.frames.end() - 90; it != draw.frames.end(); ++it) {
                int n = fx::zones_of(it->r2)[9];
                lowest = std::min(lowest, n);
                highest = std::max(highest, n);
            }
            CHECK(lowest >= 6 && lowest < highest && highest == 8, "Fatigue ripples without losing solid resistance");
            pose(draw, 0.395f, 15);
            CHECK(force(draw) <= 6 && draw.frames.back().game_rt == 255 && draw.count("bow_anchor")==1,
                  "Hand relaxation drops resistance without injecting an arrow release");
            pose(draw, 0.297f, 6, 255, 0);
            CHECK(draw.frames.back().r2 == fx::off() && draw.count("bow_letdown") == 1 && !draw.count("bow_release"),
                  "L2 cancellation immediately releases all bow tension");
        }
        Rig improved(cat.resolve_name("WEAPON_BOW_IMPROVED"));
        pose(improved, 0.297f, 4);
        const int improved_preload = force(improved);
        pose(improved, 0.558f, 20);
        CHECK(improved_preload == 6 && force(improved) == 8 &&
                  fx::zones_of(improved.frames.back().r2)[2] == 8, "Improved bow preserves its firmer preload");
        Rig short_draw(cat.resolve_name("WEAPON_BOW"));
        pose(short_draw, 0.297f, 2);
        pose(short_draw, 0.420f, 32);
        pose(short_draw, 0.420f, 6, 0);
        CHECK(!short_draw.count("bow_release") && short_draw.count("bow_letdown") == 1,
              "Tension tuning does not lower the existing simulated release threshold");

        Rig live(cat.resolve_name("WEAPON_BOW"));
        pose(live, 0.37f, 4, 0);
        CHECK(force(live) < 8 && live.frames.back().game_rt == 0, "aiming alone leaves room for the bow to tighten");
        pose(live, 0.37f, 5);
        pose(live, 0.39f, 60);
        const int start = force(live);
        CHECK(start == 5 && live.count("bow_creak") == 0 && live.frames.back().game_rt == 255,
              "stationary raised bow: RT reaches the game immediately, aim sway alone never draws");
        pose(live, 0.51f, 9);
        const int middle = force(live);
        pose(live, 0.68f, 10);
        CHECK(start < middle && middle < force(live) && force(live) == 8,
              "R2 already at the stop still tightens with measured hand travel");
        int speaker_creaks = 0;
        for (const auto& frame : live.frames)
            for (const auto& sound : frame.cues)
                if (sound.name == "bow_creak" && sound.speaker) ++speaker_creaks;
        CHECK(live.count("bow_creak") == 3 && speaker_creaks == 1,
              "one audible bow creak and two tactile milestones per draw");
        pose(live, 0.68f, 1, 0);
        CHECK(live.frames.back().game_rt == 0 && live.frames.back().r2 == fx::off() && !live.count("bow_release"),
              "physical release immediately drops tension and sends RT up before confirmation");
        live.hints.shooting = true;
        pose(live, 0.19f, 2, 0);
        CHECK(live.count("bow_release") == 1 && !live.count("bow_letdown"),
              "the next shooting frame confirms exactly one arrow");
        live.hints.shooting = false;
        pose(live, 0.19f, 1);
        CHECK(live.frames.back().game_rt == 255 && live.shots_rt() == 2,
              "a quick second draw reaches the game during the previous recoil");
        pose(live, 0.69f, 12);
        pose(live, 0.69f, 6, 0);
        CHECK(live.count("bow_release") == 2 && !live.count("bow_letdown"),
              "missing shooting frame falls back to the measured draw, even for a fast animation");

        Rig invalid(cat.resolve_name("WEAPON_BOW"));
        pose(invalid, -1.0f, 64);
        CHECK(force(invalid) == 8, "without hand bones the timed bow still reaches full resistance");
        pose(invalid, -1.0f, 5, 0);
        CHECK(invalid.count("bow_release") == 1, "missing bones and shooting flag retain timed release");

        Rig dropout(cat.resolve_name("WEAPON_BOW"));
        pose(dropout, 0.20f, 2);
        pose(dropout, 0.41f, 10);
        const int half = force(dropout);
        dropout.hold(255, 0.10, 200);
        CHECK(half > 4 && half < 8 && force(dropout) == half, "brief repeated game snapshot holds the last tension");
        dropout.hold(255, 0.85, 200);
        CHECK(force(dropout) == 8, "sustained stale pose continues the draw without a step change");
        pose(dropout, 0.40f, 3, 255, 0);
        pose(dropout, 0.20f, 8, 0, 0);
        CHECK(dropout.count("bow_letdown") == 1 && !dropout.count("bow_release") && !dropout.count("bow_nock"),
              "letting go of L2 first cancels a tracked draw without an arrow or nocking sound");

        Rig pending(cat.resolve_name("WEAPON_BOW"));
        pose(pending, 0.30f, 12);
        pose(pending, 0.30f, 1, 0);
        pose(pending, 0.30f, 1);
        CHECK(pending.count("bow_letdown") == 1 && pending.frames.back().game_rt == 255,
              "fast retry after a short tap is not suppressed by the release check");
        pose(pending, 0.70f, 16);
        pending.t += 1.5;
        pose(pending, 0.25f, 6, 0);
        CHECK(!pending.count("bow_release") && !pending.count("bow_nock"),
              "release during a paused or hidden frame does not replay an arrow on resume");
    }
