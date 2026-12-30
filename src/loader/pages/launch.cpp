#include "loader/pages/launch.h"

#include "core/language.h"
#include "loader/data/strings.h"
#include "loader/settings.h"
#include "loader/style.h"
#include "loader/widgets/item.h"
#include "loader/widgets/toast.h"
#include "ui/icons.h"
#include "ui/motion.h"
#include "ui/primitives.h"
#include "ui/theme.h"

namespace vexa::loader
{
namespace
{
constexpr float k_connect_time = 1.f;
constexpr float k_inject_time = 2.6f;
constexpr float k_verify_time = 1.4f;
constexpr float k_ready_hold = 0.7f;
constexpr float k_phase_fade = 0.2f;

constexpr float k_status_size = 12.f;
constexpr float k_status_icon = 14.f;
constexpr float k_status_gap = 6.f;
constexpr float k_button_text = 15.f;
constexpr float k_button_press = 0.98f;
constexpr float k_button_hover = 0.1f;

constexpr float k_panel_fade = 0.25f;
constexpr float k_scrim = 0.8f;
constexpr float k_scrim_edge = 40.f;
constexpr float k_panel_w = 480.f;
constexpr float k_panel_round = 14.f;
constexpr float k_panel_pad_x = 22.f;
constexpr float k_panel_pad_y = 18.f;
constexpr float k_panel_rise = 8.f;
constexpr float k_stage_text = 12.5f;
constexpr float k_stage_number = 10.5f;
constexpr float k_stage_number_alpha = 0.7f;
constexpr float k_stage_gap = 6.f;
constexpr float k_stage_upcoming = 0.45f;
constexpr float k_track_gap = 14.f;
constexpr float k_track_h = 4.f;
constexpr float k_dash = 7.f;
constexpr float k_dash_gap = 2.f;
constexpr float k_dash_shade = 0.3f;
constexpr float k_knob = 7.f;
constexpr float k_knob_core = 3.f;
constexpr float k_knob_ring = 1.5f;
constexpr float k_knob_halo = 10.f;
constexpr float k_knob_halo_alpha = 0.25f;
constexpr float k_hint_gap = 12.f;
constexpr float k_hint_text = 11.5f;

constexpr text k_stages[] = {text::stage_connecting, text::stage_injecting, text::stage_verifying};
constexpr int k_stage_count = IM_ARRAYSIZE(k_stages);

enum class launch_phase
{
    idle,
    connecting,
    injecting,
    verifying,
    ready,
    failed,
};

struct launch_state
{
    launch_phase phase = launch_phase::idle;
    launch_phase previous = launch_phase::idle;
    float clock = 0.f;
    float swap = 1.f;
    int stage = 0;
    float panel = 0.f;
    motion::spring progress;
    motion::spring press{.value = 1.f, .seeded = true};
    color_tween fill;
    color_tween stage_ink[k_stage_count];
};

launch_state g_launch;

bool startable()
{
    return g_launch.phase == launch_phase::idle || g_launch.phase == launch_phase::failed;
}

int stage_of(launch_phase phase)
{
    switch (phase)
    {
    case launch_phase::injecting:
        return 1;
    case launch_phase::verifying:
        return 2;
    case launch_phase::ready:
        return k_stage_count;
    default:
        return 0;
    }
}

float progress_of(launch_phase phase, float clock)
{
    switch (phase)
    {
    case launch_phase::connecting:
        return 0.5f * ImSaturate(clock / k_connect_time);
    case launch_phase::injecting:
        return 0.5f + 0.5f * ImSaturate(clock / k_inject_time);
    default:
        return 1.f;
    }
}

void set_phase(launch_phase phase)
{
    g_launch.previous = g_launch.phase;
    g_launch.phase = phase;
    g_launch.clock = 0.f;
    g_launch.swap = settings().animations ? 0.f : 1.f;
    if (phase == launch_phase::connecting)
        g_launch.progress.snap(0.f);
}

void notify_ready(const game& target)
{
    char title[96];
    ImFormatString(title, IM_ARRAYSIZE(title), tr(text::toast_ready), target.name);
    toast(title, tr(text::toast_ready_desc));
}

void advance_phase(const game& target)
{
    const float clock = g_launch.clock;
    switch (g_launch.phase)
    {
    case launch_phase::connecting:
        if (clock >= k_connect_time)
            set_phase(target.supported ? launch_phase::injecting : launch_phase::failed);
        break;
    case launch_phase::injecting:
        if (clock >= k_inject_time)
            set_phase(launch_phase::verifying);
        break;
    case launch_phase::verifying:
        if (clock >= k_verify_time)
            set_phase(launch_phase::ready);
        break;
    case launch_phase::ready:
        if (clock >= k_ready_hold)
        {
            set_phase(launch_phase::idle);
            notify_ready(target);
        }
        break;
    default:
        break;
    }
}

void draw_status(ImDrawList* dl, launch_phase phase, float center_x, float y)
{
    if (phase != launch_phase::failed)
        return;

    ImFont* f = font_medium(k_status_size);
    const bool right_to_left = i18n::current() == i18n::language::arabic;
    char label[192];
    ImFormatString(label, IM_ARRAYSIZE(label), right_to_left ? "G002 · %s" : "%s · G002",
                   tr(text::e_g002_m));
    const float icon = px(k_status_icon);
    const float gap = px(k_status_gap);
    const float x = ImFloor(center_x - (icon + gap + text_width(f, label)) * 0.5f);
    icons::draw(icons::id::alert, dl, ImVec2(x, y + (f->LegacySize - icon) * 0.5f), icon,
                c_destructive);
    draw_text(dl, f, ImVec2(x + icon + gap, y), c_foreground, label);
}

void draw_button(ImDrawList* dl, const ImRect& rect, launch_phase phase, ImU32 fill)
{
    dl->AddRectFilled(rect.Min, rect.Max, fill, px(style::k_control_rounding));
    ImFont* f = font_semibold(k_button_text);
    const ImVec2 center = rect.GetCenter();
    draw_text_centered(dl, f, center.x, ImFloor(center.y - f->LegacySize * 0.5f),
                       c_primary_foreground,
                       tr(phase == launch_phase::failed ? text::retry : text::launch));
}

void draw_scrim(ImDrawList* dl, const ImRect& content, float shown)
{
    const ImU32 scrim = motion::with_alpha(c_background, k_scrim * shown);
    const ImU32 clear = motion::with_alpha(scrim, 0.f);
    const float edge = content.Min.y + px(k_scrim_edge);
    dl->AddRectFilledMultiColor(content.Min, ImVec2(content.Max.x, edge), clear, clear, scrim,
                                scrim);
    dl->AddRectFilled(ImVec2(content.Min.x, edge), content.Max, scrim, px(style::k_rounding),
                      ImDrawFlags_RoundCornersBottom);
}

ImU32 stage_ink(int index, int current)
{
    if (index == current)
        return c_foreground;
    return index < current ? c_muted_foreground
                           : motion::with_alpha(c_muted_foreground, k_stage_upcoming);
}

void draw_stages(ImDrawList* dl, ImFont* f, float left, float right, float y)
{
    ImFont* number_font = font_semibold(k_stage_number);
    const int current = ImMin(g_launch.stage, k_stage_count - 1);
    for (int i = 0; i < k_stage_count; i++)
    {
        const ImU32 ink = g_launch.stage_ink[i].update(stage_ink(i, current),
                                                       ImGui::GetIO().DeltaTime, motion::k_fade);
        const char* label = tr(k_stages[i]);
        char number[4];
        ImFormatString(number, IM_ARRAYSIZE(number), "%02d", i + 1);
        const float label_x = text_width(number_font, number) + px(k_stage_gap);
        const float w = label_x + text_width(f, label);
        const float x = i == 0                   ? left
                        : i == k_stage_count - 1 ? right - w
                                                 : ImFloor((left + right) * 0.5f - w * 0.5f);
        const float number_y = y + ImFloor((f->LegacySize - number_font->LegacySize) * 0.5f);
        draw_text(dl, number_font, ImVec2(x, number_y),
                  motion::with_alpha(ink, k_stage_number_alpha), number);
        draw_text(dl, f, ImVec2(x + label_x, y), ink, label);
    }
}

void draw_knob(ImDrawList* dl, const ImVec2& center, bool reached, bool current)
{
    if (current)
        dl->AddCircleFilled(center, px(k_knob_halo),
                            motion::with_alpha(c_primary, k_knob_halo_alpha), 32);
    if (reached)
    {
        dl->AddCircleFilled(center, px(k_knob), c_primary, 32);
        dl->AddCircleFilled(center, px(k_knob_core), c_foreground, 24);
        return;
    }
    dl->AddCircleFilled(center, px(k_knob), c_card, 32);
    dl->AddCircle(center, px(k_knob) - px(k_knob_ring) * 0.5f, c_border_strong, 32,
                  px(k_knob_ring));
}

void draw_track(ImDrawList* dl, float left, float right, float y)
{
    const float half = px(k_track_h) * 0.5f;
    dl->AddRectFilled(ImVec2(left, y - half), ImVec2(right, y + half), c_border_strong, half);

    const float end = ImLerp(left, right, ImSaturate(g_launch.progress.value));
    if (end > left + px(1.f))
    {
        dl->AddRectFilled(ImVec2(left, y - half), ImVec2(end, y + half), c_primary, half);
        const ImU32 shade = motion::mix(c_primary, c_card, k_dash_shade);
        for (float x = left + px(k_dash); x < end; x += px(k_dash) + px(k_dash_gap))
            dl->AddRectFilled(ImVec2(x, y - half), ImVec2(ImMin(x + px(k_dash_gap), end), y + half),
                              shade);
    }

    const float knobs[k_stage_count] = {left + px(k_knob), (left + right) * 0.5f,
                                        right - px(k_knob)};
    for (int i = 0; i < k_stage_count; i++)
        draw_knob(dl, ImVec2(knobs[i], y), i <= g_launch.stage, i == g_launch.stage);
}
}

void update_launch(const game& target, float dt)
{
    g_launch.swap = ImMin(g_launch.swap + dt / k_phase_fade, 1.f);
    g_launch.clock += dt;
    advance_phase(target);
    if (!launch_locked())
        return;

    g_launch.stage = stage_of(g_launch.phase);
    const float progress = progress_of(g_launch.phase, g_launch.clock);
    if (settings().animations)
        g_launch.progress.to(progress, motion::k_spring_layout, dt);
    else
        g_launch.progress.snap(progress);
}

void cancel_launch()
{
    g_launch.phase = launch_phase::idle;
    g_launch.swap = 1.f;
}

bool launch_locked()
{
    return !startable();
}

void draw_launch_status(ImDrawList* dl, float center_x, float y)
{
    const float swap = motion::k_ease_out(g_launch.swap);
    if (swap < 1.f)
    {
        const int previous = vertex_mark(dl);
        draw_status(dl, g_launch.previous, center_x, y);
        fade_vertices(dl, previous, 1.f - swap);
    }
    const int current = vertex_mark(dl);
    draw_status(dl, g_launch.phase, center_x, y);
    fade_vertices(dl, current, swap);
}

void draw_launch_button(ImDrawList* dl, const ImRect& rect)
{
    const float dt = ImGui::GetIO().DeltaTime;
    const ImGuiID id = claim_item("launch", rect);
    bool hovered = false, held = false;
    const bool pressed = ImGui::ButtonBehavior(rect, id, &hovered, &held) && startable();
    hovered = hovered && startable();
    held = held && startable();

    const float scale = g_launch.press.to(held ? k_button_press : 1.f, motion::k_spring_press, dt);
    const ImU32 fill = g_launch.fill.update(
        hovered ? motion::mix(c_primary, c_highlight, k_button_hover) : c_primary, dt,
        motion::k_fade);

    const bool relabel =
        (g_launch.previous == launch_phase::failed) != (g_launch.phase == launch_phase::failed);
    const float swap = relabel ? motion::k_ease_out(g_launch.swap) : 1.f;
    const int mark = vertex_mark(dl);
    if (swap < 1.f)
    {
        draw_button(dl, rect, g_launch.previous, fill);
        fade_vertices(dl, mark, 1.f - swap);
    }
    const int current = vertex_mark(dl);
    draw_button(dl, rect, g_launch.phase, fill);
    fade_vertices(dl, current, swap);
    scale_vertices(dl, mark, scale, rect.GetCenter());

    if (pressed)
        set_phase(launch_phase::connecting);
}

void draw_launch_panel(ImDrawList* dl, const ImRect& content)
{
    const float step = settings().animations ? ImGui::GetIO().DeltaTime / k_panel_fade : 1.f;
    g_launch.panel = ImClamp(g_launch.panel + (launch_locked() ? step : -step), 0.f, 1.f);
    const float shown = motion::k_ease_out(g_launch.panel);
    if (shown <= 0.f)
        return;

    draw_scrim(dl, content, shown);

    ImFont* stage_font = font_semibold(k_stage_text);
    ImFont* hint_font = font_medium(k_hint_text);
    const float knob_box = px(k_knob_halo) * 2.f;
    const float height = px(k_panel_pad_y) * 2.f + stage_font->LegacySize + px(k_track_gap) +
                         knob_box + px(k_hint_gap) + hint_font->LegacySize;
    const ImVec2 center = content.GetCenter();
    const ImVec2 half(px(k_panel_w) * 0.5f, height * 0.5f);
    const ImRect panel(ImFloor(center - half), ImFloor(center + half));

    const int mark = vertex_mark(dl);
    dl->AddRectFilled(panel.Min, panel.Max, c_card, px(k_panel_round));
    dl->AddRect(panel.Min, panel.Max, c_border, px(k_panel_round), px(1.f));

    const float left = panel.Min.x + px(k_panel_pad_x);
    const float right = panel.Max.x - px(k_panel_pad_x);
    float y = panel.Min.y + px(k_panel_pad_y);
    draw_stages(dl, stage_font, left, right, y);
    y += stage_font->LegacySize + px(k_track_gap);
    draw_track(dl, left, right, y + knob_box * 0.5f);
    y += knob_box + px(k_hint_gap);
    draw_text_centered(dl, hint_font, center.x, y, c_muted_foreground, tr(text::inject_hint));

    fade_vertices(dl, mark, shown);
    translate_vertices(dl, mark, ImVec2(0.f, (1.f - shown) * px(k_panel_rise)));
}
}
