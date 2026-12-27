// Controller feel only. Do not change the game's fire, reset, cycling or ammo logic.
#pragma once

#include <array>
#include <string_view>

namespace dsr2::trigger {
struct Profile {
    std::string_view key;             // a weapon ID takes precedence over its class
    int push_ms;                      // first, solid part of the existing recoil window
    std::string_view stock, pull;     // ten R2 zones, 0 off, 1..8 resistance
    std::string_view aim;             // L2 only in full-travel mode
};

// Preserve unique variants unless the stock curve matches. In particular
// the two shotguns that shared both trigger and kick data now feel distinct.
inline constexpr Profile profiles[] = {
    {"WEAPON_PISTOL_M1899",          16, "0113500000", "0112500000", "1111111111"},
    {"WEAPON_PISTOL_MAUSER",         23, "0122346000", "0112346000", "1111111122"},
    {"WEAPON_PISTOL_MAUSER_DRUNK",   23, "0122346000", "0112346000", "1111111122"},
    {"WEAPON_REVOLVER_SCHOFIELD",    34, "0016800000", "0015800000", "1111111222"},
    {"WEAPON_REVOLVER_LEMAT",        38, "0017800000", "0016800000", "1111122222"},
    {"WEAPON_REPEATER_CARBINE",      26, "0112670000", "0112470000", "1111122222"},
    {"WEAPON_REPEATER_EVANS",        30, "0112670000", "0123570000", "1111222222"},
    {"WEAPON_REPEATER_HENRY",        37, "0113780000", "0113680000", "1111222233"},
    {"WEAPON_SNIPERRIFLE_CARCANO",   34, "0111268000", "0011247000", "1111122223"},
    {"WEAPON_SNIPERRIFLE_ROLLINGBLOCK",        46, "0001400000", "0001400000", "1111222233"},
    {"WEAPON_SNIPERRIFLE_ROLLINGBLOCK_EXOTIC", 46, "0001300000", "0001300000", "1111222233"},
    {"WEAPON_SHOTGUN_SAWEDOFF",      39, "0012680000", "0013580000", "1111111222"},
    {"revolver_sa",                  29, "0016700000", "0014700000", "1111111122"},
    {"revolver_da",                  24, "0234678000", "0124568000", "1111111112"},
    {"pistol_semi",                  19, "0112460000", "0111360000", "1111111111"},
    {"pistol_lever",                 25, "0113600000", "0123600000", "1111111222"},
    {"repeater_lever",               32, "0112670000", "0112570000", "1111222222"},
    {"rifle_pump_small",             13, "0113600000", "0112400000", "1111111111"},
    {"rifle_single_shot",            43, "0012600000", "0012600000", "1111222223"},
    {"rifle_bolt",                   41, "0111268000", "0111248000", "1111222233"},
    {"rifle_double",                 57, "0012680000", "0024780000", "1112223333"},
    {"shotgun_double",               52, "0012680000", "0013780000", "1111222233"},
    {"shotgun_pump",                 47, "0112680000", "0113580000", "1112222233"},
    {"shotgun_lever",                39, "0112680000", "0124680000", "1111222223"},
    {"shotgun_semi",                 32, "0124700000", "0113700000", "1111122222"},
};

inline const Profile* find(std::string_view id, std::string_view group) {
    for (const auto& p : profiles) if (p.key == id) return &p;
    for (const auto& p : profiles) if (p.key == group) return &p;
    return nullptr;
}
inline std::array<int, 10> zones(std::string_view digits) {
    std::array<int, 10> z{};
    if (digits.size() == z.size())
        for (size_t i = 0; i < z.size(); ++i) z[i] = digits[i] - '0';
    return z;
}
}  // namespace dsr2::trigger
