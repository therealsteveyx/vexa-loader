#include "loader/screens/home.h"

#include "assets/images.h"
#include "loader/data/strings.h"
#include "loader/pages/games.h"
#include "loader/pages/help.h"
#include "loader/pages/launch.h"
#include "loader/pages/settings.h"
#include "loader/widgets/language_select.h"
#include "loader/widgets/nav_tabs.h"
#include "loader/widgets/toast.h"
#include "ui/icons.h"
#include "ui/primitives.h"
#include "ui/theme.h"

namespace vexa::loader
{
namespace
{
constexpr float k_pad = 32.f;
constexpr float k_bar_h = 64.f;
constexpr float k_logo_h = 24.f;
constexpr float k_nav_gap = 24.f;
constexpr float k_nav_reach = 120.f;
constexpr float k_avatar = 34.f;
constexpr float k_user_gap = 12.f;
constexpr float k_user_text = 14.f;
constexpr float k_plan_text = 12.f;
constexpr float k_plan_gap = 2.f;

enum class home_page
{
    games,
    help,
    settings,
};

home_page g_page = home_page::games;

home_page draw_nav(ImDrawList* dl, const ImRect& bar)
{
    const float logo_h = px(k_logo_h);
    const ImVec2 logo(bar.Min.x + px(k_pad), bar.Min.y + (px(k_bar_h) - logo_h) * 0.5f);
    images::draw_logo(dl, logo, logo_h);

    const nav_entry entries[] = {
        {tr(text::tab_games), icons::id::crosshair},
        {tr(text::tab_help), icons::id::info},
        {tr(text::tab_settings), icons::id::settings},
    };
    const ImRect tabs(ImVec2(logo.x + images::logo_width(logo_h) + px(k_nav_gap), bar.Min.y),
                      ImVec2(bar.GetCenter().x + px(k_nav_reach), bar.Max.y));
    return static_cast<home_page>(nav_tabs(tabs, entries, IM_ARRAYSIZE(entries)));
}

void draw_user(ImDrawList* dl, const ImRect& bar, const char* username)
{
    const float cy = bar.GetCenter().y;
    const float radius = px(k_avatar) * 0.5f;
    const ImVec2 avatar(bar.Max.x - px(k_pad) - radius, cy);
    const ImRect picture(avatar - ImVec2(radius, radius), avatar + ImVec2(radius, radius));
    images::draw(dl, images::id::avatar, picture, picture, radius, ImDrawFlags_RoundCornersAll);
    dl->AddCircle(avatar, radius + px(0.5f), c_border_strong, 40, px(1.f));

    ImFont* name_font = font_semibold(k_user_text);
    ImFont* plan_font = font_medium(k_plan_text);
    const char* name = username[0] ? username : tr(text::guest);
    const char* plan = tr(text::lifetime);
    const float right = avatar.x - radius - px(k_user_gap);
    const float name_x = right - text_width(name_font, name);
    const float plan_x = right - text_width(plan_font, plan);
    const float block = name_font->LegacySize + px(k_plan_gap) + plan_font->LegacySize;
    const float top = ImFloor(cy - block * 0.5f);
    draw_text(dl, name_font, ImVec2(name_x, top), c_foreground, name);
    draw_text(dl, plan_font, ImVec2(plan_x, top + name_font->LegacySize + px(k_plan_gap)),
              c_muted_foreground, plan);
}
}

bool draw_home(ImDrawList* dl, const ImRect& frame, const char* username)
{
    draw_games_backdrop(dl, frame, g_page == home_page::games);
    draw_toasts(frame);

    const ImRect bar(frame.Min, ImVec2(frame.Max.x, frame.Min.y + px(k_bar_h)));
    g_page = draw_nav(dl, bar);
    draw_user(dl, bar, username);
    update_launch(selected_game(), ImGui::GetIO().DeltaTime);

    const ImRect content(ImVec2(frame.Min.x, bar.Max.y), frame.Max);
    switch (g_page)
    {
    case home_page::games:
        draw_games(dl, frame, content);
        break;
    case home_page::help:
        draw_help(dl, content);
        break;
    case home_page::settings:
        return draw_settings(dl, content, username);
    }
    return false;
}

void reset_home()
{
    cancel_launch();
    clear_toasts();
    close_language_select();
    reset_nav();
}
}
