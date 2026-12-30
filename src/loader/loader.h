#pragma once

#include "loader/screens/login.h"

#include "imgui.h"

namespace vexa::loader
{
void render(const ImVec2& origin);

void reject_login(login_error error);
void set_offline(bool offline);
}
