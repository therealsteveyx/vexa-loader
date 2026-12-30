#pragma once

#include "imgui.h"
#include "imgui_internal.h"

namespace vexa::loader
{
bool draw_home(ImDrawList* dl, const ImRect& frame, const char* username);
void reset_home();
}
