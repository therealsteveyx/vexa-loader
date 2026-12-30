#pragma once

#include "ui/icons.h"

#include "imgui.h"
#include "imgui_internal.h"

namespace vexa::loader
{
struct nav_entry
{
    const char* label;
    icons::id icon;
};

int nav_tabs(const ImRect& bar, const nav_entry* entries, int count);
void reset_nav();
}
