#include "loader/pages/settings.h"

#include "loader/data/strings.h"
#include "loader/settings.h"
#include "loader/widgets/item.h"
#include "loader/widgets/language_select.h"
#include "loader/widgets/toggle.h"
#include "ui/icons.h"
#include "ui/motion.h"
#include "ui/primitives.h"
#include "ui/theme.h"

namespace vexa::loader
{
namespace
{
constexpr float k_pad = 24.f;
constexpr float k_top = 16.f;
constexpr float k_gap = 12.f;
constexpr float k_card_round = 8.f;
constexpr float k_header_h = 42.f;
constexpr float k_header_icon = 15.f;
constexpr float k_header_gap = 8.f;
constexpr float k_header_text = 13.f;
constexpr float k_row_h = 42.f;
constexpr float k_row_pad = 14.f;
constexpr float k_row_text = 13.f;
constexpr float k_swatch = 16.f;
constexpr float k_swatch_gap = 6.f;
constexpr float k_swatch_ring = 1.5f;
constexpr float k_swatch_ring_gap = 2.f;
constexpr float k_logout_icon = 15.f;
constexpr float k_logout_bottom = 16.f;
constexpr float k_logout_hover = 0.3f;

constexpr ImU32 k_accents[] = {
    c_brand,
    IM_COL32(0xED, 0xED, 0xED, 0xFF),
    IM_COL32(0x8E, 0x5C, 0xD9, 0xFF),
    IM_COL32(0x4C, 0xC3, 0xC9, 0xFF),
    IM_COL32(0xE8, 0x57, 0x2A, 0xFF),
};

color_tween g_logout_ink;

ImRect card(ImDrawList* dl, const ImRect& rect, icons::id icon, const char* title)
{
    const float round = px(k_card_round);
    dl->AddRectFilled(rect.Min, rect.Max, c_card, round);
    dl->AddRect(rect.Min, rect.Max, c_border, round, px(1.f));
    const float header_y = rect.Min.y + px(k_header_h) * 0.5f;
    const float box = px(k_header_icon);
    icons::draw(icon, dl, ImVec2(rect.Min.x + px(k_row_pad), header_y - box * 0.5f), box,
                c_primary);
    ImFont* f = font_semibold(k_header_text);
    draw_text(dl, f,
              ImVec2(rect.Min.x + px(k_row_pad) + box + px(k_header_gap),
                     ImFloor(header_y - f->LegacySize * 0.5f)),
              c_foreground, title);
    dl->AddRectFilled(ImVec2(rect.Min.x, rect.Min.y + px(k_header_h)),
                      ImVec2(rect.Max.x, rect.Min.y + px(k_header_h) + px(1.f)), c_border);
    return ImRect(ImVec2(rect.Min.x, rect.Min.y + px(k_header_h)), rect.Max);
}

ImRect row(const ImRect& body, int index)
{
    const float y = body.Min.y + px(k_row_h) * static_cast<float>(index);
    return ImRect(ImVec2(body.Min.x + px(k_row_pad), y),
                  ImVec2(body.Max.x - px(k_row_pad), y + px(k_row_h)));
}

void label(ImDrawList* dl, const ImRect& r, const char* text)
{
    ImFont* f = font_medium(k_row_text);
    draw_text(dl, f, ImVec2(r.Min.x, ImFloor(r.GetCenter().y - f->LegacySize * 0.5f)), c_foreground,
              text);
}

void value(ImDrawList* dl, const ImRect& r, const char* text)
{
    ImFont* f = font_medium(k_row_text);
    draw_text(
        dl, f,
        ImVec2(r.Max.x - text_width(f, text), ImFloor(r.GetCenter().y - f->LegacySize * 0.5f)),
        c_muted_foreground, text);
}

void toggle_row(ImDrawList* dl, const ImRect& r, const char* id, const char* text, bool* on)
{
    label(dl, r, text);
    toggle(id, ImVec2(r.Max.x - px(k_toggle_w), r.GetCenter().y - px(k_toggle_h) * 0.5f), on);
}

float swatches_width()
{
    const int count = IM_ARRAYSIZE(k_accents);
    return px(k_swatch) * count + px(k_swatch_gap) * (count - 1) +
           (px(k_swatch_ring_gap) + px(k_swatch_ring)) * 2.f;
}

void swatches(ImDrawList* dl, const ImRect& r)
{
    ImU32& accent = settings().accent;
    const float size = px(k_swatch);
    const float ring = size * 0.5f + px(k_swatch_ring_gap) + px(k_swatch_ring) * 0.5f;
    const int count = IM_ARRAYSIZE(k_accents);
    float x = r.Max.x - size * count - px(k_swatch_gap) * (count - 1);
    for (int i = 0; i < count; i++)
    {
        const ImVec2 center(x + size * 0.5f, r.GetCenter().y);
        const ImRect hit(center - ImVec2(size, size) * 0.5f, center + ImVec2(size, size) * 0.5f);
        ImGui::PushID(i);
        const ImGuiID id = claim_item("swatch", hit);
        ImGui::PopID();
        bool hovered = false, held = false;
        if (ImGui::ButtonBehavior(hit, id, &hovered, &held))
            accent = k_accents[i];
        dl->AddCircleFilled(center, size * 0.5f, k_accents[i], 32);
        const bool selected = accent == k_accents[i];
        if (selected || hovered)
            dl->AddCircle(center, ring, selected ? c_foreground : c_border_strong, 32,
                          px(k_swatch_ring));
        x += size + px(k_swatch_gap);
    }
}

bool logout_link(ImDrawList* dl, const ImVec2& bottom_left)
{
    ImFont* f = font_semibold(k_row_text);
    const char* text = tr(text::log_out);
    const float icon = px(k_logout_icon);
    const float h = ImMax(icon, f->LegacySize);
    const ImRect rect(
        ImVec2(bottom_left.x, bottom_left.y - h),
        ImVec2(bottom_left.x + icon + px(k_header_gap) + text_width(f, text), bottom_left.y));
    const ImGuiID id = claim_item("logout", rect);
    bool hovered = false, held = false;
    const bool pressed = ImGui::ButtonBehavior(rect, id, &hovered, &held);
    const ImU32 ink = g_logout_ink.update(
        hovered ? motion::mix(c_destructive, c_highlight, k_logout_hover) : c_destructive,
        ImGui::GetIO().DeltaTime, motion::k_fade);

    const float cy = rect.GetCenter().y;
    icons::draw(icons::id::logout, dl, ImVec2(rect.Min.x, cy - icon * 0.5f), icon, ink);
    draw_text(dl, f,
              ImVec2(rect.Min.x + icon + px(k_header_gap), ImFloor(cy - f->LegacySize * 0.5f)), ink,
              text);
    return pressed;
}
}

bool draw_settings(ImDrawList* dl, const ImRect& area, const char* username)
{
    loader_settings& cfg = settings();
    const ImRect inner(ImVec2(area.Min.x + px(k_pad), area.Min.y + px(k_top)),
                       area.Max - ImVec2(px(k_pad), px(k_pad)));
    const float w = (inner.GetWidth() - px(k_gap) * 2.f) / 3.f;
    const auto column = [&](int i)
    {
        const float x = inner.Min.x + (w + px(k_gap)) * static_cast<float>(i);
        return ImRect(ImVec2(x, inner.Min.y), ImVec2(x + w, inner.Max.y));
    };

    const ImRect general = card(dl, column(0), icons::id::sliders, tr(text::general));
    label(dl, row(general, 0), tr(text::language));
    language_select(ImVec2(row(general, 0).Max.x, row(general, 0).GetCenter().y));
    toggle_row(dl, row(general, 1), "start_with_windows", tr(text::start_windows),
               &cfg.start_with_windows);
    toggle_row(dl, row(general, 2), "close_after_launch", tr(text::close_after),
               &cfg.close_after_launch);
    toggle_row(dl, row(general, 3), "remember_session", tr(text::remember), &cfg.remember);

    const ImRect appearance = card(dl, column(1), icons::id::palette, tr(text::appearance));
    const ImRect accent_row = row(appearance, 0);
    label(dl, accent_row, tr(text::accent));
    const bool stacked = text_width(font_medium(k_row_text), tr(text::accent)) + px(k_swatch_gap) +
                             swatches_width() >
                         accent_row.GetWidth();
    swatches(dl, stacked ? row(appearance, 1) : accent_row);
    toggle_row(dl, row(appearance, stacked ? 2 : 1), "animations", tr(text::animations),
               &cfg.animations);

    const ImRect account = card(dl, column(2), icons::id::user, tr(text::account));
    label(dl, row(account, 0), tr(text::username));
    value(dl, row(account, 0), username[0] ? username : tr(text::guest));
    label(dl, row(account, 1), tr(text::plan));
    value(dl, row(account, 1), tr(text::lifetime));
    label(dl, row(account, 2), tr(text::hwid));
    value(dl, row(account, 2), tr(text::linked));

    return logout_link(dl,
                       ImVec2(account.Min.x + px(k_row_pad), account.Max.y - px(k_logout_bottom)));
}
}
