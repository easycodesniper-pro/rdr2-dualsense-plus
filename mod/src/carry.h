#pragma once

#include "world.h"
#include "haptics.h"
#include "log.h"

namespace dsr2 {

// Selected weapon, prop in the hand and weapon which just reached its sheath
// can be three different things. Only the last confirmed grip can be put away.
class CarrySync {
    struct Item {
        uint32_t id = 0;
        int object = 0;
        float gap = -1;
        const char* name = nullptr;
        bool longarm = false, audible = false, bow = false, hip = false;
        float grip_range() const { return longarm ? 0.24f : 0.17f; }
    };
    static Item selected(const GameSnapshot& g) {
        if (!g.armed) return {};
        static const auto rifle = joaat("GROUP_RIFLE"), repeater = joaat("GROUP_REPEATER"),
                          shotgun = joaat("GROUP_SHOTGUN"), sniper = joaat("GROUP_SNIPER"),
                          melee = joaat("GROUP_MELEE"), pistol = joaat("GROUP_PISTOL"),
                          revolver = joaat("GROUP_REVOLVER"), bow = joaat("WEAPON_BOW"),
                          improved = joaat("WEAPON_BOW_IMPROVED");
        Item i{g.weapon, g.carry.object, g.carry.gap};
        i.bow = g.weapon == bow || g.weapon == improved;
        i.longarm = i.bow || g.group == rifle ||
                    g.group == repeater || g.group == shotgun || g.group == sniper;
        if (i.longarm) i.name = "longarm";
        else if (!g.lantern && (g.group == pistol || g.group == revolver ||
                                g.attach_point == 2 || g.attach_point == 3)) i.name = "gun";
        else if (!g.lantern && g.group == melee) i.name = "blade";
        i.audible = i.name != nullptr;
        i.hip = !i.longarm && i.audible && (g.group == pistol || g.group == revolver) &&
                g.attach_point != 3 && !g.dual_wield;
        if (!i.name && g.attach_point >= 0) i.name = "gun"; // tactile only
        return i;
    }
    bool seen_ = false, changing_ = false;
    CarryPose prev_;
    Item held_;
    uint32_t last_ = 0, seated_ = 0;
    double frame_ = -1, motion_ = -1, changed_ = -1, take_ = -10, settled_ = -10;

public:
    void update(const GameSnapshot& g, double now, float gain, std::vector<Cue>& out) {
        if (g.wheel && !g.halted && !g.menu) {
            // Wheel highlights never become pending draws. Keep only the real grip.
            motion_ = changed_ = -1;
            changing_ = false;
            take_ = settled_ = -10;
            last_ = held_.id;
            frame_ = -1;
            return;
        }
        if (!g.valid || g.halted || g.menu || g.blocked || gain <= 0) {
            *this = CarrySync{};
            return;
        }
        const double t = g.time > 0 ? g.time : now;
        if (t == frame_) return; // many HID reports for a single animation frame
        const auto& c = g.carry;
        Item item = selected(g);
        if (!seen_ || c.ped != prev_.ped || (frame_ >= 0 && (t < frame_ || t-frame_ > 0.45))) {
            *this = CarrySync{};
            seen_ = true;
            if (!c.holstered) held_ = item;
            else seated_ = item.id;
            last_ = item.id;
            prev_ = c;
            frame_ = t;
            changing_ = g.holstering;
            return;
        }
        frame_ = t;
        const bool begin = g.holstering && !changing_, end = !g.holstering && changing_;
        const bool switched = item.id != last_;
        const bool seat = c.seat && !prev_.seat;
        const bool take = (c.draw && !prev_.draw) || (c.equip && !prev_.equip);
        const bool open = prev_.holstered && !c.holstered && item.id && !switched;
        if (begin || (switched && motion_ < 0)) motion_ = t;
        if (begin) settled_ = -10;
        if (end) settled_ = t;
        if (switched) {
            changed_ = t;
            seated_ = 0;
            if (last_) take_ = -10;
        }
        if (take || open) {
            take_ = t;
            seated_ = 0;
        }
        const bool same = item.id && item.id == held_.id;
        const bool near_hand = c.object && c.gap >= 0 && c.gap <= item.grip_range();
        // A gun created at the wrist on the very first frame of a change
        // is a spawn, not evidence that the hand has finished moving.
        const bool contact = near_hand && ((prev_.object != c.object && !switched && !begin) ||
                             (prev_.object == c.object && prev_.gap > item.grip_range() && c.gap < prev_.gap));
        const float old_gap = held_.object && held_.object == c.old_object ? c.old_gap :
                              held_.object && held_.object == c.object ? c.gap : -1;
        // Mounted grips have a larger offset at the wrist. Require actual
        // separation from the measured hold, only during a weapon transition.
        const float range = held_.grip_range();
        const float mounted = held_.longarm ? 0.46f : 0.23f;
        const bool separated = held_.gap >= 0 && held_.gap <= (g.on_mount ? mounted : range) &&
                               old_gap > std::max(range, held_.gap) + 0.055f && (g.holstering || !same || end);
        // A sidearm can remain visible in its holster while the game changes
        // props. Only accept an inward crossing during a mounted handoff.
        const bool atHip = g.on_mount && held_.hip && !same && !g.dual_wield &&
                           prev_.hip > 0.155f && c.hip >= 0 && c.hip <= 0.155f;
        const bool closed = !item.bow && c.holstered && !prev_.holstered && same;
        if (!c.holstered && !seat && contact && g.holstering) seated_ = 0;
        const double age = changed_ < 0 ? 0 : t - changed_;
        const double duration = motion_ < 0 ? 0 : t - motion_;
        const bool settled = !g.holstering && t - settled_ < 0.10;
        // The firearm holster flag can outlive a bow change. A handoff to
        // the bow is confirmed independently. Never replay it on each aim.
        const bool bowAim = item.bow && g.aiming && g.bow_span >= 0.04f;
        const bool bowTimeout = item.bow && !g.holstering && age >= 0.72;
        const bool bowGrip = item.bow && (take || contact || settled || bowAim || bowTimeout);
        if (bowGrip && changed_ >= 0 && !seat) seated_ = 0;
        const bool visible = item.id && (!c.holstered || bowGrip) && !seat && seated_ != item.id;
        if (switched && item.bow)
            LOGI("bow selected: holstered=%d changing=%d prop=%d gap=%.3fm",
                 int(c.holstered), int(g.holstering), c.object, c.gap);
        auto send = [&](const Item& i, bool draw, const char* signal) {
            if (!i.name || g.shooting) return;
            Cue q;
            q.name = std::string(i.name) + (draw ? "_draw" : "_holster");
            q.speaker = i.audible;
            q.carry_bow = i.bow;
            q.scripted = false;
            q.gain = gain * 1.2f;
            q.has_pan = true;
            q.pan = 0.5f;
            if (duration > 0.045 && duration < 1.5) {
                const float normal = i.longarm ? 0.38f : 0.26f;
                q.speed = clampv(1.0f + 0.55f*(normal - float(duration)), 0.88f, 1.15f);
            }
            LOGI("carry: %s via %s motion=%.0fms gap=%.3fm speed=%.2f%s", q.name.c_str(),
                 signal, duration*1000, draw ? c.gap : old_gap, q.speed, i.bow ? " weapon=bow" : "");
            out.push_back(std::move(q));
        };
        const char* grip = (take || (!last_ && t - take_ < 0.12)) ? "equip-event" :
                           open ? "unsheathed" : contact ? "hand-contact" :
                           settled ? "animation-end" : bowAim ? "bow-aim" : nullptr;
        // A late confirmation cannot improve a shot already in progress.
        if (g.shooting) {
            held_ = item;
            seated_ = 0;
            motion_ = changed_ = -1;
        } else {
            const char* store = seat ? "holster-event" : closed ? "sheathed" : atHip ? "hip-contact" :
                                separated ? "hand-release" : !same && settled ? "animation-end" : nullptr;
            if (!store && !same && !g.holstering && age > (held_.longarm ? 0.16 : 0.10))
                store = "fallback";
            // An instantaneous swap sometimes supplies only the incoming grip.
            // Skip the obsolete outgoing sample instead of mixing both at once.
            bool stored = false;
            if (held_.id && (store || (!same && visible && grip))) {
                if (store && (same || !visible || !grip)) {
                    send(held_, false, store);
                    stored = true;
                }
                if (same) seated_ = held_.id;
                held_ = {};
                motion_ = t;
            }
            if (!held_.id && visible && !stored && seated_ != item.id) {
                if (!grip && !g.holstering && age > (item.bow ? 0.72 : item.longarm ? 0.22 : 0.15))
                    grip = "fallback";
                if (grip) {
                    send(item, true, grip);
                    held_ = item;
                    motion_ = changed_ = -1;
                }
            } else if (same && held_.id && !g.holstering) {
                if (item.object) held_ = item;
                motion_ = changed_ = -1;
            }
            if (!held_.id && !item.id && !g.holstering) motion_ = -1;
        }
        if (motion_ >= 0 && t-motion_ > 2.5) {
            held_ = visible ? item : Item{};
            motion_ = changed_ = -1; // abandon a stuck/cancelled animation
        }
        prev_ = c;
        last_ = item.id;
        changing_ = g.holstering;
    }
};

} // namespace dsr2
