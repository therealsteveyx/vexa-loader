#pragma once

#include "imgui.h"
#include "imgui_internal.h"

namespace vexa::loader
{
enum class login_error
{
    none,
    username,
    password,
    both,
    wrong,
    hwid,
    expired,
    offline,
};

bool draw_login(ImDrawList* dl, const ImRect& frame, bool busy);
void show_login_error(login_error error);
void reset_login(bool keep_username);
const char* login_username();
}
