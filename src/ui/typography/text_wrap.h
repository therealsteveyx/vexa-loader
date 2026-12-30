#pragma once

#include "imgui.h"

namespace vexa
{
struct wrapped_text
{
    ImFont* font;
    float width;
    float leading;
    bool right_to_left;
};

float wrapped_height(const wrapped_text& layout, const char* text);
float draw_wrapped(ImDrawList* dl, const wrapped_text& layout, const ImVec2& top_left, ImU32 col,
                   const char* text);
}
