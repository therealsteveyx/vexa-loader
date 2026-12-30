#pragma once

#include "imgui.h"
#include "imgui_internal.h"

namespace vexa::icons
{
enum class id
{
    check,
    chevron_down,
    crosshair,
    settings,
    user,
    lock,
    eye,
    eye_off,
    info,
    sliders,
    palette,
    logout,
    alert,
    cloud_off,
    bell,
};

void draw(id which, ImDrawList* dl, const ImVec2& top_left, float box, ImU32 col);
}
