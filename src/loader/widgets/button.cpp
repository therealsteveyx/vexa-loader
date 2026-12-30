#include "loader/widgets/button.h"

#include "loader/style.h"
#include "loader/widgets/item.h"
#include "ui/motion.h"
#include "ui/primitives.h"
#include "ui/runtime.h"
#include "ui/theme.h"

namespace vexa::loader
{
namespace
{
constexpr float k_text = 15.f;
constexpr float k_press = 0.98f;
constexpr float k_hover = 0.1f;
constexpr float k_spinner = 9.f;
constexpr float k_spinner_width = 2.f;
constexpr float k_spinner_arc = 1.4f;
constexpr float k_spinner_speed = 7.f;

struct button_state
{
    motion::spring press{.value = 1.f, .seeded = true};
    color_tween fill;
    motion::spring busy;
};
}

bool button(const char* id, const ImRect& rect, const char* label, bool busy)
{
    ImDrawList* dl = ImGui::GetWindowDrawList();
    const float dt = ImGui::GetIO().DeltaTime;
    const ImGuiID item_id = claim_item(id, rect);
    bool hovered = false, held = false;
    const bool pressed = ImGui::ButtonBehavior(rect, item_id, &hovered, &held) && !busy;

    button_state* s = ui_runtime::animation_state<button_state>(item_id);
    const float scale = s->press.to(held ? k_press : 1.f, motion::k_spring_press, dt);
    const ImU32 fill = s->fill.update(
        hovered ? motion::mix(c_primary, c_highlight, k_hover) : c_primary, dt, motion::k_fade);

    const ImVec2 center = rect.GetCenter();
    const ImVec2 half = rect.GetSize() * (0.5f * scale);
    dl->AddRectFilled(center - half, center + half, fill, px(style::k_control_rounding));

    const float spin = ImSaturate(s->busy.to(busy ? 1.f : 0.f, motion::k_spring_swap, dt));

    if (spin < 1.f)
    {
        ImFont* f = font_semibold(k_text);
        draw_text_centered(dl, f, center.x, ImFloor(center.y - f->LegacySize * 0.5f),
                           motion::with_alpha(c_primary_foreground, 1.f - spin), label);
    }
    if (spin > 0.f)
    {
        const float start = static_cast<float>(ImGui::GetTime()) * k_spinner_speed;
        dl->PathArcTo(center, px(k_spinner), start, start + IM_PI * k_spinner_arc, 24);
        dl->PathStroke(motion::with_alpha(c_primary_foreground, spin), px(k_spinner_width));
    }
    return pressed;
}
}
