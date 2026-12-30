#include "loader/pages/games.h"

#include "assets/images.h"
#include "loader/data/strings.h"
#include "loader/loader.h"
#include "loader/pages/launch.h"
#include "loader/settings.h"
#include "loader/style.h"
#include "loader/widgets/button.h"
#include "loader/widgets/item.h"
#include "ui/icons.h"
#include "ui/motion.h"
#include "ui/primitives.h"
#include "ui/theme.h"

namespace vexa::loader
{
namespace
{
constexpr float k_card_w = 172.f;
constexpr float k_card_h = 232.f;
constexpr float k_card_round = 14.f;
constexpr float k_card_top = 78.f;
constexpr float k_card_spacing = 176.f;
constexpr float k_far_spacing = 0.82f;
constexpr float k_side_scale = 0.8f;
constexpr float k_far_scale = 0.66f;
constexpr float k_side_dim = 0.62f;
constexpr float k_far_dim = 0.25f;
constexpr float k_hover_dim = 0.15f;
constexpr float k_edge_fade_from = 1.5f;
constexpr float k_edge_fade_to = 2.5f;
constexpr float k_mark_h = 40.f;
constexpr float k_mark_alpha = 0.12f;
constexpr float k_tint_lift = 0.06f;
constexpr float k_tint_shade = 0.55f;

constexpr float k_name_top = 326.f;
constexpr float k_name_size = 20.f;
constexpr float k_status_gap = 6.f;
constexpr float k_launch_w = 220.f;
constexpr float k_launch_h = 44.f;
constexpr float k_launch_bottom = 30.f;

constexpr float k_backdrop_alpha = 0.5f;
constexpr float k_backdrop_fade = 0.45f;
constexpr float k_backdrop_shade = 0.1f;
constexpr float k_backdrop_end = 0.9f;

constexpr float k_offline_box = 52.f;
constexpr float k_offline_round = 14.f;
constexpr float k_offline_icon = 24.f;
constexpr float k_offline_title = 17.f;
constexpr float k_offline_text = 12.5f;
constexpr float k_offline_gap = 18.f;
constexpr float k_offline_line = 8.f;
constexpr float k_offline_button_gap = 22.f;
constexpr float k_offline_button_w = 180.f;
constexpr float k_offline_button_h = 42.f;

struct backdrop_state
{
    int current = 0;
    int previous = 0;
    float mix = 1.f;
    float shown = 0.f;
};

int g_selected = 0;
motion::spring g_position;
backdrop_state g_backdrop;
bool g_offline = false;

int wrap_index(int i)
{
    return ((i % k_game_count) + k_game_count) % k_game_count;
}

float wrap_offset(float d)
{
    const float n = static_cast<float>(k_game_count);
    d = ImFmod(d + n * 0.5f, n);
    if (d < 0.f)
        d += n;
    return d - n * 0.5f;
}

float offset_from(int index, float position)
{
    return wrap_offset(static_cast<float>(index) - position);
}

void draw_tint(ImDrawList* dl, const ImRect& card, const game& g, float round)
{
    vertical_gradient(dl, card, round, motion::mix(g.tint, c_highlight, k_tint_lift),
                      motion::mix(g.tint, c_shadow, k_tint_shade));
    const float h = px(k_mark_h) * card.GetWidth() / px(k_card_w);
    images::draw_logo(dl, card.GetCenter() - ImVec2(images::logo_width(h), h) * 0.5f, h,
                      motion::with_alpha(c_highlight, k_mark_alpha));
}

void draw_card(ImDrawList* dl, const ImRect& card, int index, float dim)
{
    const float round = px(k_card_round) * card.GetWidth() / px(k_card_w);
    if (!images::draw_cover(dl, index, card, round))
        draw_tint(dl, card, k_games[index], round);
    if (dim > 0.f)
        dl->AddRectFilled(card.Min, card.Max, motion::with_alpha(c_background, dim), round);
}

ImRect card_rect(const ImRect& frame, float offset)
{
    const float distance = ImFabs(offset);
    const float past_side = ImMax(distance - 1.f, 0.f);
    const float scale = distance <= 1.f ? ImLerp(1.f, k_side_scale, distance)
                                        : ImLerp(k_side_scale, k_far_scale, ImMin(past_side, 1.f));
    const float shift = distance <= 1.f ? distance : 1.f + past_side * k_far_spacing;
    const ImVec2 center(frame.GetCenter().x + (offset < 0.f ? -shift : shift) * px(k_card_spacing),
                        frame.Min.y + px(k_card_top) + px(k_card_h) * 0.5f);
    const ImVec2 half(px(k_card_w) * scale * 0.5f, px(k_card_h) * scale * 0.5f);
    return ImRect(center - half, center + half);
}

void game_card(ImDrawList* dl, const ImRect& frame, int index, float offset, bool locked)
{
    const ImRect card = card_rect(frame, offset);
    if (card.Max.x < frame.Min.x || card.Min.x > frame.Max.x)
        return;

    ImGui::PushID(index);
    const ImGuiID id = claim_item("card", card);
    ImGui::PopID();
    const bool current = index == wrap_index(g_selected);
    bool hovered = false, held = false;
    if (ImGui::ButtonBehavior(card, id, &hovered, &held) && !current && !locked)
        g_selected += static_cast<int>(ImFloor(offset + 0.5f));

    const float distance = ImFabs(offset);
    const float dim = ImMin(distance, 1.f) * k_side_dim + ImMax(distance - 1.f, 0.f) * k_far_dim -
                      (hovered && !current && !locked ? k_hover_dim : 0.f);
    const int mark = vertex_mark(dl);
    draw_card(dl, card, index, ImMax(dim, 0.f));
    if (distance > k_edge_fade_from)
        fade_vertices(dl, mark, ImSaturate(k_edge_fade_to - distance));
}

void draw_carousel(ImDrawList* dl, const ImRect& frame, bool locked)
{
    if (!g_position.seeded || !settings().animations)
        g_position.snap(static_cast<float>(g_selected));
    if (!locked && ImGui::IsKeyPressed(ImGuiKey_LeftArrow))
        g_selected--;
    if (!locked && ImGui::IsKeyPressed(ImGuiKey_RightArrow))
        g_selected++;
    const float position = g_position.to(static_cast<float>(g_selected), motion::k_spring_layout,
                                         ImGui::GetIO().DeltaTime);

    int order[k_game_count];
    for (int i = 0; i < k_game_count; i++)
        order[i] = i;
    for (int a = 0; a < k_game_count; a++)
        for (int b = a + 1; b < k_game_count; b++)
            if (ImFabs(offset_from(order[b], position)) > ImFabs(offset_from(order[a], position)))
                ImSwap(order[a], order[b]);

    ImGui::PushClipRect(frame.Min, frame.Max, true);
    for (const int index : order)
        game_card(dl, frame, index, offset_from(index, position), locked);
    ImGui::PopClipRect();
}

bool draw_offline(ImDrawList* dl, const ImRect& content)
{
    ImFont* title = font_semibold(k_offline_title);
    ImFont* body = font_medium(k_offline_text);
    const float box = px(k_offline_box);
    const float block = box + px(k_offline_gap) + title->LegacySize + px(k_offline_line) +
                        body->LegacySize + px(k_offline_button_gap) + px(k_offline_button_h);
    const float cx = content.GetCenter().x;
    float y = ImFloor(content.GetCenter().y - block * 0.5f);

    const ImRect frame(ImVec2(cx - box * 0.5f, y), ImVec2(cx + box * 0.5f, y + box));
    const ImVec2 icon = px(k_offline_icon, k_offline_icon);
    dl->AddRectFilled(frame.Min, frame.Max, c_card, px(k_offline_round));
    dl->AddRect(frame.Min, frame.Max, c_border, px(k_offline_round), px(1.f));
    icons::draw(icons::id::cloud_off, dl, frame.GetCenter() - icon * 0.5f, icon.x,
                c_muted_foreground);
    y += box + px(k_offline_gap);

    draw_text_centered(dl, title, cx, y, c_foreground, tr(text::offline_title));
    y += title->LegacySize + px(k_offline_line);
    draw_text_centered(dl, body, cx, y, c_muted_foreground, tr(text::offline_desc));
    y += body->LegacySize + px(k_offline_button_gap);

    const float half = px(k_offline_button_w) * 0.5f;
    return button("offline_retry",
                  ImRect(ImVec2(cx - half, y), ImVec2(cx + half, y + px(k_offline_button_h))),
                  tr(text::retry));
}
}

const game& selected_game()
{
    return k_games[wrap_index(g_selected)];
}

void draw_games_backdrop(ImDrawList* dl, const ImRect& frame, bool visible)
{
    backdrop_state& s = g_backdrop;
    if (const int target = wrap_index(g_selected); target != s.current)
    {
        s.previous = s.current;
        s.current = target;
        s.mix = 0.f;
    }
    const float step = settings().animations ? ImGui::GetIO().DeltaTime / k_backdrop_fade : 1.f;
    s.mix = ImMin(s.mix + step, 1.f);
    s.shown = ImClamp(s.shown + (visible && !g_offline ? step : -step), 0.f, 1.f);
    const float alpha = k_backdrop_alpha * motion::k_ease_out(s.shown);
    if (alpha <= 0.f)
        return;

    const float round = px(style::k_rounding);
    const float mix = motion::k_ease_out(s.mix);
    if (mix < 1.f)
        images::draw_backdrop(dl, s.previous, frame, round, motion::with_alpha(c_highlight, alpha));
    images::draw_backdrop(dl, s.current, frame, round,
                          motion::with_alpha(c_highlight, alpha * mix));

    const float split = frame.Min.y + frame.GetHeight() * k_backdrop_end;
    vertical_gradient(dl, ImRect(frame.Min, ImVec2(frame.Max.x, split)), round,
                      motion::with_alpha(c_background, k_backdrop_shade), c_background,
                      ImDrawFlags_RoundCornersTop);
    dl->AddRectFilled(ImVec2(frame.Min.x, split - px(1.f)), frame.Max, c_background, round,
                      ImDrawFlags_RoundCornersBottom);
}

void draw_games(ImDrawList* dl, const ImRect& frame, const ImRect& content)
{
    if (g_offline)
    {
        if (draw_offline(dl, content))
            g_offline = false;
        return;
    }

    const int before = g_selected;
    draw_carousel(dl, frame, launch_locked());
    if (g_selected != before)
        cancel_launch();

    const float cx = frame.GetCenter().x;
    ImFont* name_font = font_semibold(k_name_size);
    const float name_y = frame.Min.y + px(k_name_top);
    draw_text_centered(dl, name_font, cx, name_y, c_foreground, selected_game().name);
    draw_launch_status(dl, cx, name_y + name_font->LegacySize + px(k_status_gap));

    const float half = px(k_launch_w) * 0.5f;
    const float top = frame.Max.y - px(k_launch_bottom) - px(k_launch_h);
    draw_launch_button(dl, ImRect(ImVec2(cx - half, top), ImVec2(cx + half, top + px(k_launch_h))));
    draw_launch_panel(dl, content);
}

void set_offline(bool offline)
{
    g_offline = offline;
}
}
