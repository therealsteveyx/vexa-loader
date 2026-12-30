#pragma once

#include "imgui.h"
#include "imgui_internal.h"

namespace vexa::loader
{
void toast(const char* title, const char* description);
void clear_toasts();
void draw_toasts(const ImRect& area);
}
