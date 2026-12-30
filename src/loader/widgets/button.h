#pragma once

#include "imgui.h"
#include "imgui_internal.h"

namespace vexa::loader
{
bool button(const char* id, const ImRect& rect, const char* label, bool busy = false);
}
