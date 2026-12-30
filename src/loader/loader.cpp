#include "loader/loader.h"

#include "assets/images.h"
#include "core/language.h"
#include "loader/screens/home.h"
#include "loader/screens/login.h"
#include "loader/screens/splash.h"
#include "loader/settings.h"
#include "loader/style.h"
#include "ui/motion.h"
#include "ui/primitives.h"
#include "ui/theme.h"

#include "imgui.h"
#include "imgui_internal.h"

namespace vexa::loader
{
namespace
{
constexpr ImGuiWindowFlags k_window_flags =
    ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoBackground |
    ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse |
    ImGuiWindowFlags_NoSavedSettings;

constexpr float k_entrance = 0.25f;
constexpr float k_entrance_scale = 0.97f;
constexpr float k_sign_in_time = 0.9f;
constexpr float k_swap = 0.35f;
constexpr float k_swap_rise = 8.f;

enum class screen
{
    splash,
    login,
    signing_in,
    home,
};

screen g_screen = screen::splash;
float g_clock = 0.f;
float g_shown = 0.f;
float g_splash_out = 0.f;
float g_login_out = 0.f;

void show(screen next)
{
    g_screen = next;
    g_clock = 0.f;
}

void advance(float& progress, float duration, float dt)
{
    progress = settings().animations ? ImMin(progress + dt / duration, 1.f) : 1.f;
}

void update_screen(float dt)
{
    g_clock += dt;
    if (g_screen == screen::splash)
    {
        if (g_clock >= k_splash_time)
            show(screen::login);
        return;
    }

    advance(g_splash_out, k_swap, dt);
    if (g_screen == screen::signing_in && g_clock >= k_sign_in_time)
        show(screen::home);
    if (g_screen == screen::home)
        advance(g_login_out, k_swap, dt);
}

void splash_layer(ImDrawList* dl, const ImRect& frame, float leaving)
{
    if (leaving >= 1.f)
        return;
    const int mark = vertex_mark(dl);
    draw_splash(dl, frame, g_screen == screen::splash ? g_clock : k_splash_time);
    fade_vertices(dl, mark, 1.f - leaving);
}

void login_layer(ImDrawList* dl, const ImRect& frame, float entering, float leaving)
{
    if (leaving >= 1.f || g_screen == screen::splash)
        return;
    const int mark = vertex_mark(dl);
    if (draw_login(dl, frame, g_screen == screen::signing_in) && g_screen == screen::login)
        show(screen::signing_in);
    fade_vertices(dl, mark, (1.f - leaving) * entering);
    translate_vertices(
        dl, mark, ImVec2(0.f, -px(k_swap_rise) * leaving + px(k_swap_rise) * (1.f - entering)));
}

void home_layer(ImDrawList* dl, const ImRect& frame, float entering)
{
    if (g_screen != screen::home)
        return;
    const int mark = vertex_mark(dl);
    const bool logout = draw_home(dl, frame, login_username());
    fade_vertices(dl, mark, entering);
    translate_vertices(dl, mark, ImVec2(0.f, px(k_swap_rise) * (1.f - entering)));
    if (!logout)
        return;

    reset_home();
    reset_login(settings().remember);
    ImGui::ClearActiveID();
    g_login_out = 0.f;
    show(screen::login);
}
}

void render(const ImVec2& origin)
{
    const float dt = ImGui::GetIO().DeltaTime;
    set_accent(settings().accent);
    images::select_menu(static_cast<int>(i18n::current()));
    advance(g_shown, k_entrance, dt);
    const float alpha = motion::k_ease_out(g_shown);

    ImGui::SetNextWindowPos(origin);
    ImGui::SetNextWindowSize(px(style::k_width, style::k_height));

    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.f, 0.f));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.f);
    ImGui::Begin("##vexa_loader", nullptr, k_window_flags);
    ImGui::PopStyleVar(2);

    ImGuiWindow* window = ImGui::GetCurrentWindow();
    ImDrawList* dl = window->DrawList;
    const ImRect frame(window->Pos, window->Pos + window->Size);
    dl->ChannelsSplit(2);
    dl->AddRectFilled(frame.Min, frame.Max, c_background, px(style::k_rounding));

    update_screen(dt);
    const float splash_out = motion::k_ease_out(g_splash_out);
    const float login_out = motion::k_ease_out(g_login_out);
    splash_layer(dl, frame, splash_out);
    login_layer(dl, frame, splash_out, login_out);
    home_layer(dl, frame, login_out);

    dl->ChannelsMerge();
    fade_vertices(dl, 0, alpha);
    scale_vertices(dl, 0, motion::lerp(k_entrance_scale, 1.f, alpha), frame.GetCenter());
    ImGui::End();
}

void reject_login(login_error error)
{
    show(screen::login);
    show_login_error(error);
}
}
