{
    // Cover both class defaults and per-model overrides. No timing changes
    // in the game input stream are allowed when shaping controller feedback.
    for (const auto& p : trigger::profiles) {
        bool valid = p.pull.size() == 10 && p.stock.size() == 10 && p.aim.size() == 10 &&
                     p.stock.find_last_not_of('0') == p.pull.find_last_not_of('0');
        for (size_t i = 0; valid && i < 10; ++i) {
            valid = p.pull[i] >= '0' && p.pull[i] <= '8' && p.aim[i] >= '1' && p.aim[i] <= '3';
        }
        CHECK(valid && p.push_ms >= 10 && p.push_ms <= 60, "Trigger profile ranges and break zones");
    }
    Settings full;
    full.aim_resistance = 2;
    full.manual_action = false;
    auto sequence = [&](const char* name) {
        auto profile = cat.resolve_name(name);
        const auto* feel = trigger::find(name, profile.value("class", ""));
        Rig gun(profile, full);
        gun.feed({0});
        const auto pull = fx::zones_of(gun.frames.back().r2);
        CHECK(feel && fx::zones_of(gun.frames.back().l2) == trigger::zones(feel->aim), "Weapon L2 profile");
        CHECK(feel && pull == trigger::zones(feel->pull), name);
        auto stock = profile;
        stock["id"] = "TEST_UNPROFILED";
        stock["class"] = "unprofiled";
        Rig control(stock, full);
        control.feed({0});
        for (auto* sim : {&gun, &control})
            sim->pull(255, 42, 160).hold(255, 0.33, 160).release(30, 160).pull(255, 20, 160).hold(255, 0.3, 160);
        int vib = -1, end = -1;
        bool same_input = true;
        for (int i = 0; i < int(gun.frames.size()); ++i) {
            same_input &= gun.frames[i].game_rt == control.frames[i].game_rt &&
                          gun.frames[i].state == control.frames[i].state;
            if (vib < 0 && gun.frames[i].r2[0] == fx::VIBRATION) vib = i;
            if (end < 0 && vib >= 0 && gun.frames[i].r2[0] != fx::VIBRATION) end = i;
        }
        CHECK(same_input && vib >= 0 && end > vib, "Two-shot RT and cycling timeline matches stock");
        return std::make_pair(vib, end);
    };
    auto pump = sequence("WEAPON_SHOTGUN_PUMP");
    auto lever = sequence("WEAPON_SHOTGUN_REPEATING");
    CHECK(pump.first > lever.first && pump.second == lever.second,
          "Pump pushes longer than lever shotgun while retaining the same overall kick window");
    sequence("WEAPON_SHOTGUN_DOUBLEBARREL");
    sequence("WEAPON_SHOTGUN_SAWEDOFF");
    sequence("WEAPON_SHOTGUN_SEMIAUTO");
    sequence("WEAPON_REVOLVER_CATTLEMAN");
    sequence("WEAPON_REVOLVER_DOUBLEACTION");
    sequence("WEAPON_REVOLVER_SCHOFIELD");
    sequence("WEAPON_PISTOL_VOLCANIC");
    sequence("WEAPON_PISTOL_SEMIAUTO");
    sequence("WEAPON_PISTOL_M1899");
    sequence("WEAPON_PISTOL_MAUSER");
    sequence("WEAPON_REPEATER_CARBINE");
    sequence("WEAPON_REPEATER_WINCHESTER");
    sequence("WEAPON_REPEATER_HENRY");
    sequence("WEAPON_REPEATER_EVANS");
    sequence("WEAPON_RIFLE_VARMINT");
    sequence("WEAPON_RIFLE_SPRINGFIELD");
    sequence("WEAPON_SNIPERRIFLE_ROLLINGBLOCK");
    sequence("WEAPON_RIFLE_ELEPHANT");
    const auto bolt = sequence("WEAPON_RIFLE_BOLTACTION");
    const auto scoped = sequence("WEAPON_SNIPERRIFLE_CARCANO");
    CHECK(bolt.first > scoped.first && bolt.second == scoped.second, "Bolt and Carcano differ but keep cadence");
    auto custom = cat.resolve_name("WEAPON_RIFLE_BOLTACTION");
    custom["fire"]["curve"] = {0,1,2,2,3,4,5,0,0,0};
    custom["aim_curve"] = {1,2,2,3,3,4,4,5,5,5};
    for (int mode : {0, 1, 2}) {
        full.aim_resistance = mode;
        Rig gun(custom, full);
        gun.feed({0});
        auto z = fx::zones_of(gun.frames.back().l2);
        CHECK(z[0] == (mode ? 1 : 0) && z[9] == (mode == 2 ? 5 : 0) &&
              fx::zones_of(gun.frames.back().r2)[6] == 5, "Off, light, custom full aim and custom R2 curves");
    }
    printf("  Trigger 1.7: 22 gun models, L2 modes, curve bounds and two-shot timings checked\n");
}
