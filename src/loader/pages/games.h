#pragma once

#include "loader/data/games.h"

#include "imgui.h"
#include "imgui_internal.h"

namespace vexa::loader
{
const game& selected_game();
void draw_games_backdrop(ImDrawList* dl, const ImRect& frame, bool visible);
void draw_games(ImDrawList* dl, const ImRect& frame, const ImRect& content);
}
