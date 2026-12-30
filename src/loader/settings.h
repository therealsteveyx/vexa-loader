#pragma once

#include "ui/theme.h"

#include "imgui.h"

namespace vexa::loader
{
struct loader_settings
{
    bool start_with_windows = false;
    bool close_after_launch = true;
    bool remember = true;
    bool animations = true;
    ImU32 accent = c_brand;
};

inline loader_settings& settings()
{
    static loader_settings s;
    return s;
}
}
