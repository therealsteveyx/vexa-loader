#pragma once

#include "imgui.h"
#include "imgui_internal.h"

namespace vexa::loader
{
bool checkbox(const char* id, const ImVec2& top_left, const char* label, bool* value);
}
