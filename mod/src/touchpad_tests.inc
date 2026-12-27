// Integrated HID -> configured actions -> XInput/keyboard tests. No physical events.
{
    { std::ofstream o(tp_ini); o << "[Touchpad]\nClick=MAP\nLongPress=EAGLE_EYE\nLongPressMs=500\n"
        "SwipeUp=UP\nSwipeDown=DOWN\nSwipeLeft=JOURNAL\nSwipeRight=SATCHEL\nTwoFingerTap=KEY_F6\n"; }
    config().load(tp_ini.wstring());
    static std::vector<int> sent;
    sent.clear();
    int confirms = 0;
    auto feed = [&](Input& pad, int ms, uint32_t buttons = 0, int l2 = 0, bool aiming = false,
                    bool playing = true, bool foreground = true, TouchPoint a = {}, TouchPoint b = {},
                    bool first = false) -> WORD {
        InputState r{};
        r.t = ms * 0.001;
        r.buttons = buttons;
        r.l2 = l2;
        r.fresh = true;
        r.first_report = first;
        r.touch[0] = a;
        r.touch[1] = b;
        if (pad.track_touch(r, playing, aiming, foreground)) ++confirms;
        pad.publish(r, -1, true);
        XINPUT_STATE state{};
        return pad.get_state(0, &state) == ERROR_SUCCESS ? state.Gamepad.wButtons : 0xffff;
    };
    auto setup = [](Input& pad) {
        pad.configure();
        pad.set_key_sender_for_test([](uint16_t vk, bool on) { sent.push_back(on ? vk : -int(vk)); });
    };
    constexpr WORD eyes = XINPUT_GAMEPAD_LEFT_THUMB | XINPUT_GAMEPAD_RIGHT_THUMB;
    Input click;
    setup(click);
    CHECK(feed(click, 0, CREATE) == XINPUT_GAMEPAD_BACK && feed(click, 120, OPTIONS) == XINPUT_GAMEPAD_START &&
          feed(click, 180, PS) == 0, "Create, Options and PS unchanged");
    CHECK(feed(click, 200, TOUCHPAD) == 0 && feed(click, 270) == XINPUT_GAMEPAD_START && confirms == 0,
          "Short press waits for release and sends only map");
    Input hold;
    setup(hold);
    CHECK(feed(hold, 0, TOUCHPAD) == 0 && feed(hold, 200, TOUCHPAD) == 0 &&
          feed(hold, 400, TOUCHPAD) == 0 && feed(hold, 499, TOUCHPAD) == 0 &&
          feed(hold, 500, TOUCHPAD) == eyes && confirms == 1,
          "Eagle Eye fires at 500 ms with one tactile confirmation and no map");
    Sleep(180);
    CHECK(feed(hold, 690, TOUCHPAD) == 0 && feed(hold, 860, TOUCHPAD) == 0 && feed(hold, 930) == 0 &&
          confirms == 1, "Holding beyond pulse and releasing sends no additional action");
    CHECK(feed(hold, 1020, TOUCHPAD) == 0 && feed(hold, 1160) == XINPUT_GAMEPAD_START,
          "Map can follow a completed Eagle Eye gesture");
    Input boundary;
    setup(boundary);
    feed(boundary, 0, TOUCHPAD);
    feed(boundary, 200, TOUCHPAD);
    feed(boundary, 400, TOUCHPAD);
    CHECK(feed(boundary, 503) == eyes && confirms == 2, "Release just beyond threshold counts as a hold");
    CHECK(feed(boundary, 515, 0, 80) == 0, "Starting to aim clears remaining injected L3+R3");
    for (int i = 0; i < 5; ++i) {
        Input interrupted;
        setup(interrupted);
        feed(interrupted, 0, TOUCHPAD);
        feed(interrupted, 200, TOUCHPAD, i == 0 ? 180 : 0, i == 1, i != 2, i != 3, {}, {}, i == 4);
        feed(interrupted, 400, TOUCHPAD);
        CHECK(feed(interrupted, 540, TOUCHPAD) == 0 && feed(interrupted, 600) == 0 && confirms == 2,
              "L2, game aim, menu, focus loss or reconnect cancel hold without falling back to map");
    }
    Input stale;
    setup(stale);
    feed(stale, 20, TOUCHPAD);
    CHECK(feed(stale, 620, TOUCHPAD) == 0 && feed(stale, 680) == 0 && confirms == 2,
          "HID stall cancels gesture");
    auto point = [](int id, int x, int y) { return TouchPoint{true, id, x, y}; };
    for (int i = 0; i < 6; ++i) {
        Input swipe;
        setup(swipe);
        feed(swipe, 0, 0, i > 3 ? 120 : 0, false, true, true, point(1, 900, 500));
        const int x[] = {900, 900, 150, 1650, 900, 900};
        const int y[] = {50, 990, 530, 520, 50, 990};
        const WORD expected[] = {XINPUT_GAMEPAD_DPAD_UP, XINPUT_GAMEPAD_DPAD_DOWN, XINPUT_GAMEPAD_DPAD_LEFT,
                                 XINPUT_GAMEPAD_DPAD_RIGHT, 0, 0};
        feed(swipe, 90, 0, 0, false, true, true, point(1, x[i], y[i]));
        CHECK(feed(swipe, 115) == expected[i], "All four swipe directions and aim-safe vertical gestures");
    }
    const auto a = point(12, 400, 520), b = point(23, 1500, 515);
    for (int i = 0; i < 6; ++i) {
        Input skip;
        setup(skip);
        feed(skip, 0, 0, 0, false, true, true, a, b);
        feed(skip, 100, i == 0 ? TOUCHPAD : 0, 0, false, i != 1, i != 2, i == 3 ? point(12, 900, 520) : a,
             i == 4 ? point(23, 1500, 960) : b);
        feed(skip, 210, 0, 0, false, true, true, a, b);
        feed(skip, i == 5 ? 380 : 245);
        CHECK(sent.empty(), "Click, menu, focus loss, either moving finger and slow contact suppress photo mode");
    }
    Input photo;
    setup(photo);
    feed(photo, 0, 0, 0, false, true, true, a);
    feed(photo, 40, 0, 0, false, true, true, a, b);
    feed(photo, 90, 0, 0, false, true, true, {}, b);
    CHECK(sent.empty() && feed(photo, 140) == 0 && sent.size() == 1 && sent[0] == VK_F6,
          "Two staggered thumbs send F6 once, only after both lift, without gamepad buttons");
    Sleep(170);
    feed(photo, 320);
    CHECK(sent.size() == 2 && sent[1] == -VK_F6, "F6 releases once without auto-repeat");
    printf("  Touchpad 1.6: release, hold, aim guards, four swipes, two-finger F6, cancellation checked offline\n");
}
