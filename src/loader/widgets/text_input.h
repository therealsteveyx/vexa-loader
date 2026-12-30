#pragma once

#include "ui/icons.h"

#include "imgui.h"
#include "imgui_internal.h"

namespace vexa::loader
{
struct input_desc
{
    const char* placeholder = nullptr;
    char* buffer = nullptr;
    int buffer_size = 0;
    icons::id icon = icons::id::user;
    bool password = false;
    bool focus = false;
};

bool text_input(const char* id, const ImRect& rect, const input_desc& desc);
}
