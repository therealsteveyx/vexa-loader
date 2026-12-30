#include "loader/screens/login.h"

#include "assets/images.h"
#include "core/product_info.h"
#include "loader/data/strings.h"
#include "loader/settings.h"
#include "loader/style.h"
#include "loader/widgets/button.h"
#include "loader/widgets/checkbox.h"
#include "loader/widgets/text_input.h"
#include "ui/icons.h"
#include "ui/motion.h"
#include "ui/primitives.h"
#include "ui/theme.h"

#include <cmath>
#include <cstring>

namespace vexa::loader
{
namespace
{
constexpr float k_pad = 40.f;
constexpr float k_logo_h = 30.f;
constexpr float k_logo_gap = 16.f;
constexpr float k_title_top = 96.f;
constexpr float k_title_size = 22.f;
constexpr float k_description_size = 13.f;
constexpr float k_description_gap = 8.f;
constexpr float k_input_h = 46.f;
constexpr float k_input_gap = 12.f;
constexpr float k_inputs_gap = 24.f;
constexpr float k_remember_h = 20.f;
constexpr float k_remember_gap = 18.f;
constexpr float k_button_h = 46.f;
constexpr float k_button_gap = 16.f;
constexpr float k_footer_bottom = 34.f;
constexpr float k_footer_size = 12.f;
constexpr float k_footer_dot = 2.f;
constexpr float k_footer_gap = 10.f;

constexpr float k_panel_split = 0.5f;
constexpr float k_panel_inset = 8.f;
constexpr float k_panel_lift = 0.05f;
constexpr float k_shot_left = 28.f;
constexpr float k_shot_top = 32.f;
constexpr float k_shot_scale = 0.72f;

constexpr float k_message_fade = 0.2f;
constexpr float k_message_rise = 4.f;
constexpr float k_message_icon = 14.f;
constexpr float k_message_gap = 6.f;
constexpr float k_shake_time = 0.4f;
constexpr float k_shake_amp = 6.f;
constexpr float k_shake_waves = 3.f;

enum class field
{
    none,
    username,
    password,
};

char g_username[64] = {};
char g_password[128] = {};
login_error g_error = login_error::none;
login_error g_message = login_error::none;
float g_message_shown = 0.f;
float g_shake = k_shake_time;
bool g_bad_username = false;
bool g_bad_password = false;
field g_focus = field::none;

text message_text(login_error error)
{
    switch (error)
    {
    case login_error::username:
        return text::err_username;
    case login_error::password:
        return text::err_password;
    case login_error::both:
        return text::err_both;
    case login_error::wrong:
        return text::err_wrong;
    case login_error::hwid:
        return text::err_hwid;
    case login_error::expired:
        return text::err_expired;
    default:
        return text::err_offline;
    }
}

void clear_password()
{
    std::memset(g_password, 0, sizeof(g_password));
}

void clear_error()
{
    g_error = login_error::none;
    g_bad_username = false;
    g_bad_password = false;
}

bool submit()
{
    const bool no_username = g_username[0] == '\0';
    const bool no_password = g_password[0] == '\0';
    if (!no_username && !no_password)
    {
        clear_error();
        return true;
    }
    show_login_error(no_username && no_password ? login_error::both
                     : no_username              ? login_error::username
                                                : login_error::password);
    return false;
}

void edited(bool& bad)
{
    bad = false;
    if (g_error == login_error::both)
        g_error = g_bad_username ? login_error::username : login_error::password;
    else if (!g_bad_username && !g_bad_password)
        g_error = login_error::none;
    if (g_error != login_error::none)
        g_message = g_error;
}

void update_message(float dt)
{
    const float step = settings().animations ? dt / k_message_fade : 1.f;
    g_message_shown =
        ImClamp(g_message_shown + (g_error != login_error::none ? step : -step), 0.f, 1.f);
    g_shake = ImMin(g_shake + dt, k_shake_time);
}

float shake_offset()
{
    if (g_shake >= k_shake_time || !settings().animations)
        return 0.f;
    const float t = g_shake / k_shake_time;
    return px(k_shake_amp) * std::sin(t * k_shake_waves * 2.f * IM_PI) * (1.f - t) * (1.f - t);
}

void draw_showcase(ImDrawList* dl, const ImRect& panel)
{
    const float round = px(style::k_rounding) - px(k_panel_inset);
    dl->AddRectFilled(panel.Min, panel.Max, motion::mix(c_background, c_highlight, k_panel_lift),
                      round);

    const ImVec2 top_left = panel.Min + px(k_shot_left, k_shot_top);
    const ImRect shot(top_left, top_left + images::size(images::id::menu) * px(k_shot_scale));
    const ImDrawFlags corners = ImDrawFlags_RoundCornersBottomRight;
    images::draw(dl, images::id::menu, shot, panel, round, corners);
    images::draw(dl, images::id::menu_accent, shot, panel, round, corners, c_primary);
    images::draw(dl, images::id::menu_label, shot, panel, round, corners, c_primary_foreground);
}

void draw_header(ImDrawList* dl, const ImVec2& top_left)
{
    const float logo_h = px(k_logo_h);
    images::draw_logo(dl, ImVec2(top_left.x, top_left.y - px(k_logo_gap) - logo_h), logo_h);

    ImFont* title = font_semibold(k_title_size);
    draw_text(dl, title, top_left, c_foreground, tr(text::welcome));
    draw_text(dl, font_medium(k_description_size),
              ImVec2(top_left.x, top_left.y + title->LegacySize + px(k_description_gap)),
              c_muted_foreground, tr(text::sign_in_desc));
}

void draw_version(ImDrawList* dl, ImFont* f, float left, float right, float y)
{
    char version[32];
    ImFormatString(version, IM_ARRAYSIZE(version), tr(text::version), product_info::k_version);
    const char* session = tr(text::session);
    const float session_w = text_width(f, session);
    const float w = session_w + text_width(f, version) + px(k_footer_gap) * 2.f;
    const float x = ImFloor((left + right - w) * 0.5f);
    const float dot_x = x + session_w + px(k_footer_gap);
    draw_text(dl, f, ImVec2(x, y), c_muted_foreground, session);
    dl->AddCircleFilled(ImVec2(dot_x, y + f->LegacySize * 0.5f), px(k_footer_dot),
                        c_muted_foreground);
    draw_text(dl, f, ImVec2(dot_x + px(k_footer_gap), y), c_muted_foreground, version);
}

void draw_message(ImDrawList* dl, ImFont* f, float left, float right, float y)
{
    const char* message = tr(message_text(g_message));
    const float icon = px(k_message_icon);
    const float w = icon + px(k_message_gap) + text_width(f, message);
    const float x = ImFloor((left + right - w) * 0.5f);
    const float cy = y + f->LegacySize * 0.5f;
    icons::draw(icons::id::alert, dl, ImVec2(x, cy - icon * 0.5f), icon, c_destructive);
    draw_text(dl, f, ImVec2(x + icon + px(k_message_gap), y), c_foreground, message);
}

void draw_footer(ImDrawList* dl, float left, float right, float y)
{
    const float message = motion::k_ease_out(g_message_shown);
    int mark = vertex_mark(dl);
    draw_version(dl, font_medium(k_footer_size), left, right, y);
    fade_vertices(dl, mark, 1.f - message);
    translate_vertices(dl, mark, ImVec2(0.f, -px(k_message_rise) * message));
    if (message <= 0.f)
        return;

    mark = vertex_mark(dl);
    draw_message(dl, font_semibold(k_footer_size), left, right, y);
    fade_vertices(dl, mark, message);
    translate_vertices(dl, mark, ImVec2(0.f, px(k_message_rise) * (1.f - message)));
}

void input_row(ImDrawList* dl, const char* id, const ImRect& rect, const input_desc& desc,
               bool& bad)
{
    const float shake = shake_offset();
    const int mark = vertex_mark(dl);
    if (text_input(id, rect, desc))
        edited(bad);
    if (bad)
        translate_vertices(dl, mark, ImVec2(shake, 0.f));
}

bool enter_pressed()
{
    return ImGui::IsKeyPressed(ImGuiKey_Enter, false) ||
           ImGui::IsKeyPressed(ImGuiKey_KeypadEnter, false);
}
}

bool draw_login(ImDrawList* dl, const ImRect& frame, bool busy)
{
    update_message(ImGui::GetIO().DeltaTime);

    const float inset = px(k_panel_inset);
    const ImRect panel(ImVec2(frame.Min.x + frame.GetWidth() * k_panel_split, frame.Min.y + inset),
                       frame.Max - ImVec2(inset, inset));
    draw_showcase(dl, panel);
    draw_header(dl, frame.Min + px(k_pad, k_title_top));

    const float left = frame.Min.x + px(k_pad);
    const float right = panel.Min.x - px(k_pad);
    const auto row = [&](float top, float height)
    { return ImRect(ImVec2(left, top), ImVec2(right, top + px(height))); };

    const float footer_y =
        frame.Max.y - px(k_footer_bottom) - font_medium(k_footer_size)->LegacySize;
    const float button_top = footer_y - px(k_button_gap) - px(k_button_h);
    const float remember_top = button_top - px(k_remember_gap) - px(k_remember_h);
    const float password_top = remember_top - px(k_inputs_gap) - px(k_input_h);
    const float username_top = password_top - px(k_input_gap) - px(k_input_h);

    draw_footer(dl, left, right, footer_y);

    bool submitted = false;
    if (button("login", row(button_top, k_button_h), tr(text::login), busy) && !busy)
        submitted = submit();

    const field focus = g_focus;
    input_row(dl, "username", row(username_top, k_input_h),
              {tr(text::username), g_username, IM_ARRAYSIZE(g_username), icons::id::user, false,
               focus == field::username},
              g_bad_username);
    input_row(dl, "password", row(password_top, k_input_h),
              {tr(text::password), g_password, IM_ARRAYSIZE(g_password), icons::id::lock, true,
               focus == field::password},
              g_bad_password);
    g_focus = field::none;

    if (!busy && !submitted && enter_pressed())
        submitted = submit();
    checkbox("remember_login", ImVec2(left, remember_top), tr(text::remember),
             &settings().remember);
    return submitted;
}

void show_login_error(login_error error)
{
    const bool wrong = error == login_error::wrong;
    g_error = error;
    g_message = error;
    g_bad_username = wrong || error == login_error::username || error == login_error::both;
    g_bad_password = wrong || error == login_error::password || error == login_error::both;
    if (wrong)
        clear_password();
    if (g_bad_username || g_bad_password)
        g_shake = 0.f;
    g_focus = g_bad_username && !wrong ? field::username
              : g_bad_password         ? field::password
                                       : field::none;
}

void reset_login(bool keep_username)
{
    clear_error();
    g_message_shown = 0.f;
    clear_password();
    if (!keep_username)
        g_username[0] = '\0';
}

const char* login_username()
{
    return g_username;
}
}
