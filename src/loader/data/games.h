#pragma once

#include "assets/cover_data.h"

#include "imgui.h"

#include <iterator>

namespace vexa::loader
{
struct game
{
    const char* name;
    ImU32 tint;
    bool supported = true;
};

inline constexpr game k_games[] = {
    {"Rainbow Six Siege", IM_COL32(0x2A, 0x34, 0x48, 0xFF)},
    {"Valorant", IM_COL32(0x48, 0x26, 0x2C, 0xFF)},
    {"Fortnite", IM_COL32(0x30, 0x2A, 0x4A, 0xFF), false},
    {"Apex Legends", IM_COL32(0x4A, 0x2C, 0x24, 0xFF)},
    {"Rust", IM_COL32(0x3A, 0x32, 0x26, 0xFF)},
};

inline constexpr int k_game_count = static_cast<int>(std::size(k_games));
static_assert(k_game_count == k_cover_count);
}
