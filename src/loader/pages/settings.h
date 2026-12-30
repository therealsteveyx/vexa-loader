#pragma once

#include "imgui.h"
#include "imgui_internal.h"

namespace vexa::loader
{
bool draw_settings(ImDrawList* dl, const ImRect& area, const char* username);
}
