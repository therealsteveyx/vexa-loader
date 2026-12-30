#pragma once

#include "loader/data/games.h"

#include "imgui.h"
#include "imgui_internal.h"

namespace vexa::loader
{
void update_launch(const game& target, float dt);
void cancel_launch();
bool launch_locked();

void draw_launch_status(ImDrawList* dl, float center_x, float y);
void draw_launch_button(ImDrawList* dl, const ImRect& rect);
void draw_launch_panel(ImDrawList* dl, const ImRect& content);
}
