#include "loader/widgets/checkbox.h"

#include "loader/widgets/item.h"
#include "ui/icons.h"
#include "ui/motion.h"
#include "ui/primitives.h"
#include "ui/runtime.h"
#include "ui/theme.h"

namespace vexa::loader
{
namespace
{
constexpr float k_box = 20.f;
constexpr float k_round = 5.f;
constexpr float k_check = 14.f;
constexpr float k_gap = 10.f;
constexpr float k_text = 14.f;
constexpr float k_well = 0.3f;
constexpr float k_check_scale = 0.6f;

struct checkbox_state
{
    motion::spring on;
    color_tween fill;
    color_tween edge;
    color_tween ink;
};
}

bool checkbox(const char* id, const ImVec2& top_left, const char* label, bool* value)
{
    ImDrawList* dl = ImGui::GetWindowDrawList();
    const float dt = ImGui::GetIO().DeltaTime;
    ImFont* f = font_medium(k_text);
    const float text_w = text_width(f, label);
    const ImRect rect(top_left, top_left + ImVec2(px(k_box) + px(k_gap) + text_w, px(k_box)));
    const ImGuiID item_id = claim_item(id, rect);
    bool hovered = false, held = false;
    const bool pressed = ImGui::ButtonBehavior(rect, item_id, &hovered, &held);
    if (pressed)
        *value = !*value;

    checkbox_state* s = ui_runtime::animation_state<checkbox_state>(item_id);
    const float on = ImSaturate(s->on.to(*value ? 1.f : 0.f, motion::k_spring_swap, dt));
    const ImU32 fill = s->fill.update(
        *value ? c_primary : motion::mix(c_background, c_shadow, k_well), dt, motion::k_fade);
    const ImU32 edge = s->edge.update(*value ? motion::with_alpha(c_primary, 0.f)
                                             : (hovered ? c_border_strong : c_border),
                                      dt, motion::k_fade);
    const ImU32 ink =
        s->ink.update(*value || hovered ? c_foreground : c_muted_foreground, dt, motion::k_fade);

    const ImRect box(top_left, top_left + ImVec2(px(k_box), px(k_box)));
    dl->AddRectFilled(box.Min, box.Max, fill, px(k_round));
    dl->AddRect(box.Min, box.Max, edge, px(k_round), px(1.f));
    if (on > 0.f)
    {
        const int mark = vertex_mark(dl);
        const float check = px(k_check);
        icons::draw(icons::id::check, dl, box.GetCenter() - ImVec2(check, check) * 0.5f, check,
                    c_primary_foreground);
        fade_vertices(dl, mark, on);
        scale_vertices(dl, mark, motion::lerp(k_check_scale, 1.f, on), box.GetCenter());
    }
    draw_text(dl, f,
              ImVec2(box.Max.x + px(k_gap), ImFloor(box.GetCenter().y - f->LegacySize * 0.5f)), ink,
              label);
    return pressed;
}
}
