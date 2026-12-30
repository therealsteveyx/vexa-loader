#include "loader/widgets/toast.h"

#include "ui/icons.h"
#include "ui/motion.h"
#include "ui/primitives.h"
#include "ui/theme.h"

#include <string>
#include <vector>

namespace vexa::loader
{
namespace
{
constexpr motion::spring_cfg k_stack{420.f, 34.f, 0.9f};
constexpr float k_life = 2.f;
constexpr float k_exit = 0.18f;
constexpr int k_max_visible = 4;
constexpr float k_margin = 16.f;
constexpr float k_stack_gap = 8.f;
constexpr float k_min_width = 240.f;
constexpr float k_max_width = 356.f;
constexpr float k_round = 8.f;
constexpr float k_pad_x = 16.f;
constexpr float k_pad_y = 12.f;
constexpr float k_icon = 16.f;
constexpr float k_icon_gap = 10.f;
constexpr float k_title_size = 14.f;
constexpr float k_title_line = 20.f;
constexpr float k_description_size = 12.f;
constexpr float k_description_line = 16.f;
constexpr float k_description_gap = 2.f;
constexpr float k_enter_rise = 22.f;
constexpr float k_enter_scale = 0.96f;
constexpr float k_enter_blur = 10.f;
constexpr float k_exit_scale = 0.96f;
constexpr float k_exit_slide = 32.f;
constexpr float k_exit_blur = 8.f;
constexpr float k_min_opacity = 0.004f;
constexpr float k_card_alpha = 0.95f;

struct entry
{
    std::string title;
    std::string description;
    float age = 0.f;
    float exit_age = 0.f;
    bool leaving = false;
    motion::spring y;
    motion::spring scale{.value = k_enter_scale, .seeded = true};
    motion::spring opacity{.seeded = true};
};

struct pose
{
    float y;
    float scale;
    float opacity;
    float slide;
    float blur;
};

std::vector<entry> g_entries;

ImFont* title_font()
{
    return font_medium(k_title_size);
}

ImFont* description_font()
{
    return font_regular(k_description_size);
}

float line_top(const ImFont* f, float line_height)
{
    return (line_height - f->LegacySize) * 0.5f;
}

void update_ages(float dt)
{
    const std::size_t count = g_entries.size();
    for (std::size_t i = 0; i < count; i++)
    {
        entry& e = g_entries[i];
        e.age += dt;
        e.leaving = e.leaving || e.age > k_life || count - i > k_max_visible;
        if (e.leaving)
            e.exit_age += dt;
    }
    std::erase_if(g_entries, [](const entry& e) { return e.exit_age > k_exit; });
}

ImVec2 measure(const entry& e, float max_width)
{
    const float chrome = px(k_pad_x) * 2.f + px(k_icon) + px(k_icon_gap);
    const float text_w = ImMax(text_width(title_font(), e.title.c_str()),
                               text_width(description_font(), e.description.c_str()));
    const float width = ImClamp(chrome + text_w, px(k_min_width), max_width);

    ImFont* f = description_font();
    const float wrapped =
        f->CalcTextSizeA(f->LegacySize, FLT_MAX, width - chrome, e.description.c_str()).y;
    const int lines = ImMax(1, static_cast<int>(wrapped / f->LegacySize + 0.5f));
    return ImVec2(width, px(k_pad_y) * 2.f + px(k_title_line) + px(k_description_gap) +
                             px(k_description_line) * static_cast<float>(lines));
}

pose animate(entry& e, float target_y, float dt)
{
    if (!e.y.seeded)
        e.y.snap(target_y + px(k_enter_rise));

    pose p{};
    p.y = e.y.to(target_y, k_stack, dt);
    if (e.leaving)
    {
        const float exit = motion::k_ease_out(ImSaturate(e.exit_age / k_exit));
        p.scale = motion::lerp(e.scale.value, k_exit_scale, exit);
        p.opacity = motion::lerp(1.f, 0.f, exit);
        p.slide = px(k_exit_slide) * exit;
        p.blur = px(k_exit_blur) * exit;
        return p;
    }
    p.scale = e.scale.to(1.f, k_stack, dt);
    p.opacity = e.opacity.to(1.f, k_stack, dt);
    p.blur = px(k_enter_blur) * (1.f - ImSaturate(p.opacity));
    return p;
}

void draw_entry(ImDrawList* dl, const entry& e, const pose& p, const ImVec2& center,
                const ImVec2& size)
{
    const ImVec2 half = size * 0.5f * p.scale;
    const ImRect card(center - half, center + half);
    const ImVec2 edge = px(0.5f, 0.5f);
    const float round = px(k_round) * p.scale;
    dl->AddRectFilled(card.Min, card.Max, motion::with_alpha(c_card, k_card_alpha * p.opacity),
                      round);
    dl->AddRect(card.Min + edge, card.Max - edge, motion::with_alpha(c_border, p.opacity), round,
                px(1.f));

    const float pad_x = px(k_pad_x) * p.scale;
    const float icon = px(k_icon) * p.scale;
    const float title_line = px(k_title_line);
    const float top = card.Min.y + px(k_pad_y) * p.scale;
    const ImVec2 icon_at(card.Min.x + pad_x, top + (title_line * p.scale - icon) * 0.5f);
    icons::draw(icons::id::bell, dl, icon_at, icon, motion::with_alpha(c_primary, p.opacity));

    const float text_x = icon_at.x + icon + px(k_icon_gap) * p.scale;
    dl->PushClipRect(ImVec2(text_x, card.Min.y),
                     ImVec2(ImMax(text_x, card.Max.x - pad_x), card.Max.y), true);
    draw_text_blur(dl, title_font(), ImVec2(text_x, top + line_top(title_font(), title_line)),
                   motion::with_alpha(c_foreground, p.opacity), e.title.c_str(), p.blur);

    ImFont* f = description_font();
    const float wrap = size.x - px(k_pad_x) * 2.f - px(k_icon) - px(k_icon_gap);
    dl->AddText(f, f->LegacySize,
                ImVec2(text_x, top + (title_line + px(k_description_gap)) * p.scale +
                                   line_top(f, px(k_description_line))),
                motion::with_alpha(c_muted_foreground, p.opacity), e.description.c_str(), nullptr,
                wrap);
    dl->PopClipRect();
}
}

void toast(const char* title, const char* description)
{
    for (entry& shown : g_entries)
        if (!shown.leaving && shown.title == title && shown.description == description)
        {
            shown.age = 0.f;
            return;
        }

    entry& added = g_entries.emplace_back();
    added.title = title;
    added.description = description;
}

void clear_toasts()
{
    g_entries.clear();
}

void draw_toasts(const ImRect& area)
{
    const float dt = ImGui::GetIO().DeltaTime;
    update_ages(dt);

    const float max_width = ImMin(area.GetWidth() - px(k_margin) * 2.f, px(k_max_width));
    const float right = area.Max.x - px(k_margin);
    float bottom = area.Max.y - px(k_margin);
    for (entry& e : g_entries)
    {
        const ImVec2 size = measure(e, max_width);
        const float top = bottom - size.y;
        const pose p = animate(e, top, dt);
        bottom = top - px(k_stack_gap);
        if (p.opacity > k_min_opacity)
            draw_entry(ImGui::GetForegroundDrawList(), e, p,
                       ImVec2(right - size.x * 0.5f + p.slide, p.y + size.y * 0.5f), size);
    }
}
}
