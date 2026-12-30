#pragma once

#include "imgui.h"
#include "imgui_internal.h"

struct ID3D11Device;
struct ID3D11DeviceContext;

namespace vexa::images
{
enum class id
{
    menu,
    menu_accent,
    menu_label,
    logo,
    avatar,
    count,
};

void init(ID3D11Device* device, ID3D11DeviceContext* context);
void shutdown();
void select_menu(int language);

ImVec2 size(id which);
void draw(ImDrawList* dl, id which, const ImRect& image, const ImRect& clip, float rounding = 0.f,
          ImDrawFlags corners = ImDrawFlags_RoundCornersNone, ImU32 tint = IM_COL32_WHITE);

float logo_width(float height);
void draw_logo(ImDrawList* dl, const ImVec2& top_left, float height, ImU32 tint = IM_COL32_WHITE);

bool draw_cover(ImDrawList* dl, int index, const ImRect& rect, float rounding);
void draw_backdrop(ImDrawList* dl, int index, const ImRect& rect, float rounding, ImU32 tint);
}
