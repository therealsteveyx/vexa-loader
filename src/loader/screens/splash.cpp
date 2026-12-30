#include "loader/screens/splash.h"

#include "assets/images.h"
#include "core/product_info.h"
#include "loader/data/strings.h"
#include "loader/settings.h"
#include "ui/motion.h"
#include "ui/primitives.h"
#include "ui/theme.h"

namespace vexa::loader
{
namespace
{
constexpr float k_appear = 0.35f;
constexpr float k_appear_scale = 0.94f;
constexpr float k_logo_h = 44.f;
constexpr float k_bar_w = 140.f;
constexpr float k_bar_h = 2.f;
constexpr float k_bar_gap = 26.f;
constexpr float k_bar_track = 0.08f;
constexpr float k_text = 11.5f;
constexpr float k_text_gap = 14.f;
constexpr float k_text_alpha = 0.8f;
constexpr float k_version_alpha = 0.5f;
constexpr float k_version_bottom = 22.f;

void draw_bar(ImDrawList* dl, const ImVec2& top_left, float progress)
{
    const ImVec2 size = px(k_bar_w, k_bar_h);
    const float round = size.y * 0.5f;
    dl->AddRectFilled(top_left, top_left + size, motion::with_alpha(c_highlight, k_bar_track),
                      round);
    if (progress > 0.f)
        dl->AddRectFilled(top_left, top_left + ImVec2(size.x * progress, size.y), c_primary, round);
}
}

void draw_splash(ImDrawList* dl, const ImRect& frame, float clock)
{
    const int mark = vertex_mark(dl);
    const float appear =
        settings().animations ? motion::k_ease_out(ImSaturate(clock / k_appear)) : 1.f;
    const ImVec2 center = frame.GetCenter();
    ImFont* f = font_medium(k_text);

    const float logo_h = px(k_logo_h);
    const float block = logo_h + px(k_bar_gap) + px(k_bar_h) + px(k_text_gap) + f->LegacySize;
    float y = ImFloor(center.y - block * 0.5f);
    images::draw_logo(dl, ImVec2(ImFloor(center.x - images::logo_width(logo_h) * 0.5f), y), logo_h);
    y += logo_h + px(k_bar_gap);

    draw_bar(dl, ImVec2(ImFloor(center.x - px(k_bar_w) * 0.5f), y),
             motion::k_ease_in_out(ImSaturate(clock / k_splash_time)));
    y += px(k_bar_h) + px(k_text_gap);

    draw_text_centered(dl, f, center.x, y, motion::with_alpha(c_muted_foreground, k_text_alpha),
                       tr(text::splash_checking));

    char version[32];
    ImFormatString(version, IM_ARRAYSIZE(version), "v%s", product_info::k_version);
    draw_text_centered(dl, f, center.x, frame.Max.y - px(k_version_bottom) - f->LegacySize,
                       motion::with_alpha(c_muted_foreground, k_version_alpha), version);

    scale_vertices(dl, mark, motion::lerp(k_appear_scale, 1.f, appear), center);
    fade_vertices(dl, mark, appear);
}
}
