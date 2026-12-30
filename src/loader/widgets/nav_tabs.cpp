#include "loader/widgets/nav_tabs.h"

#include "loader/widgets/item.h"
#include "ui/motion.h"
#include "ui/primitives.h"
#include "ui/theme.h"

namespace vexa::loader
{
namespace
{
constexpr int k_max_entries = 8;
constexpr float k_pad_x = 14.f;
constexpr float k_icon = 16.f;
constexpr float k_icon_gap = 8.f;
constexpr float k_text = 14.f;
constexpr float k_underline = 2.f;
constexpr float k_glow_h = 20.f;
constexpr float k_glow_alpha = 0.22f;

struct nav_state
{
    int active = 0;
    motion::spring x;
    motion::spring w;
    color_tween ink[k_max_entries];
};

nav_state& state()
{
    static nav_state s;
    return s;
}
}

void reset_nav()
{
    state() = {};
}

int nav_tabs(const ImRect& bar, const nav_entry* entries, int count)
{
    nav_state& s = state();
    ImDrawList* dl = ImGui::GetWindowDrawList();
    const float dt = ImGui::GetIO().DeltaTime;
    ImFont* f = font_medium(k_text);
    count = ImMin(count, k_max_entries);

    ImRect rects[k_max_entries];
    float x = bar.Min.x;
    for (int i = 0; i < count; i++)
    {
        const float label_w = text_width(f, entries[i].label);
        const float w = px(k_pad_x) * 2.f + px(k_icon) + px(k_icon_gap) + label_w;
        rects[i] = ImRect(ImVec2(x, bar.Min.y), ImVec2(x + w, bar.Max.y));
        x += w;
    }

    bool hovered[k_max_entries] = {};
    for (int i = 0; i < count; i++)
    {
        ImGui::PushID(i);
        const ImGuiID id = claim_item("nav", rects[i]);
        ImGui::PopID();
        bool held = false;
        if (ImGui::ButtonBehavior(rects[i], id, &hovered[i], &held))
            s.active = i;
    }

    const ImRect& active = rects[s.active];
    const float marker_x =
        bar.Min.x + s.x.to(active.Min.x - bar.Min.x, motion::k_spring_layout, dt);
    const float marker_w = s.w.to(active.GetWidth(), motion::k_spring_layout, dt);
    dl->AddRectFilledMultiColor(
        ImVec2(marker_x, bar.Max.y - px(k_glow_h)), ImVec2(marker_x + marker_w, bar.Max.y),
        motion::with_alpha(c_primary, 0.f), motion::with_alpha(c_primary, 0.f),
        motion::with_alpha(c_primary, k_glow_alpha), motion::with_alpha(c_primary, k_glow_alpha));
    dl->AddRectFilled(ImVec2(marker_x, bar.Max.y - px(k_underline)),
                      ImVec2(marker_x + marker_w, bar.Max.y), c_primary);

    for (int i = 0; i < count; i++)
    {
        const ImU32 target = i == s.active ? c_primary
                             : hovered[i]  ? c_foreground
                                           : c_muted_foreground;
        const ImU32 ink = s.ink[i].update(target, dt, motion::k_fade);
        const float cy = rects[i].GetCenter().y;
        const float icon_x = rects[i].Min.x + px(k_pad_x);
        icons::draw(entries[i].icon, dl, ImVec2(icon_x, cy - px(k_icon) * 0.5f), px(k_icon), ink);
        draw_text(dl, f,
                  ImVec2(icon_x + px(k_icon) + px(k_icon_gap), ImFloor(cy - f->LegacySize * 0.5f)),
                  ink, entries[i].label);
    }
    return s.active;
}
}
