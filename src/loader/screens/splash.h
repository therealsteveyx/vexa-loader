#pragma once

#include "imgui.h"
#include "imgui_internal.h"

namespace vexa::loader
{
inline constexpr float k_splash_time = 0.9f;

void draw_splash(ImDrawList* dl, const ImRect& frame, float clock);
}
