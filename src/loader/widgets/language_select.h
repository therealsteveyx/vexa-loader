#pragma once

#include "imgui.h"
#include "imgui_internal.h"

namespace vexa::loader
{
inline constexpr float k_language_h = 28.f;

bool language_select(const ImVec2& right_center);
void close_language_select();
bool language_select_open();
}
