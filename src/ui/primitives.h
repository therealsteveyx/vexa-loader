#pragma once

#include "ui/motion.h"

#include "imgui.h"
#include "imgui_internal.h"

namespace vexa
{
float text_width(ImFont* f, const char* s);
void draw_text(ImDrawList* dl, ImFont* f, const ImVec2& pos, ImU32 col, const char* s);
void draw_text_centered(ImDrawList* dl, ImFont* f, float center_x, float y, ImU32 col,
                        const char* s);
void draw_text_blur(ImDrawList* dl, ImFont* f, const ImVec2& pos, ImU32 col, const char* s,
                    float blur);
void drop_shadow(ImDrawList* dl, const ImVec2& min, const ImVec2& max, float rounding, int layers,
                 float alpha);
void vertical_gradient(ImDrawList* dl, const ImRect& rect, float rounding, ImU32 top, ImU32 bottom,
                       ImDrawFlags corners = ImDrawFlags_None);

int vertex_mark(const ImDrawList* dl);
void rotate_vertices(ImDrawList* dl, int first_vertex, float radians, const ImVec2& center);
void translate_vertices(ImDrawList* dl, int first_vertex, const ImVec2& offset);
void scale_vertices(ImDrawList* dl, int first_vertex, float scale, const ImVec2& center);
void fade_vertices(ImDrawList* dl, int first_vertex, float alpha);

template <typename F>
void shade_vertices(ImDrawList* dl, int first_vertex, const ImRect& rect, F&& color_at)
{
    const float height = ImMax(rect.GetHeight(), 1.f);
    for (int i = first_vertex; i < dl->VtxBuffer.Size; i++)
    {
        ImDrawVert& v = dl->VtxBuffer[i];
        const float coverage = static_cast<float>((v.col >> IM_COL32_A_SHIFT) & 0xFF) / 255.f;
        v.col = motion::with_alpha(color_at(ImSaturate((v.pos.y - rect.Min.y) / height)), coverage);
    }
}

struct color_tween
{
    ImVec4 current;
    ImVec4 from;
    ImVec4 to;
    float t = 0.f;
    bool seeded = false;

    ImU32 update(ImU32 target, float dt, float duration);
};
}
