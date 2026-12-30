#include "loader/widgets/text_input.h"

#include "loader/style.h"
#include "loader/widgets/item.h"
#include "ui/controls/caret.h"
#include "ui/icons.h"
#include "ui/motion.h"
#include "ui/primitives.h"
#include "ui/runtime.h"
#include "ui/theme.h"

namespace vexa::loader
{
namespace
{
constexpr float k_text = 14.f;
constexpr float k_icon = 16.f;
constexpr float k_icon_left = 16.f;
constexpr float k_text_left = 44.f;
constexpr float k_reveal_w = 44.f;
constexpr float k_caret_h = 18.f;
constexpr float k_well = 0.3f;
constexpr float k_ring = 3.f;
constexpr float k_ring_alpha = 0.22f;

struct input_state
{
    caret cursor;
    color_tween edge;
    color_tween ring;
    color_tween icon;
    color_tween reveal_ink;
    bool focused = false;
    bool revealed = false;
};
}

bool text_input(const char* id, const ImRect& rect, const input_desc& desc)
{
    ImGuiWindow* window = ImGui::GetCurrentWindow();
    ImDrawList* dl = window->DrawList;
    const float dt = ImGui::GetIO().DeltaTime;
    ImGui::PushID(id);
    input_state* s = ui_runtime::animation_state<input_state>(window->GetID("state"));

    const bool hovered = ImGui::IsMouseHoveringRect(rect.Min, rect.Max);
    const ImU32 edge = s->edge.update(s->focused ? c_primary
                                      : hovered  ? c_border_strong
                                                 : c_border,
                                      dt, motion::k_fade);
    const ImU32 ring = s->ring.update(
        motion::with_alpha(c_primary, s->focused ? k_ring_alpha : 0.f), dt, motion::k_fade);
    const ImU32 icon_ink =
        s->icon.update(s->focused ? c_foreground : c_muted_foreground, dt, motion::k_fade);

    const float round = px(style::k_control_rounding);
    if ((ring & IM_COL32_A_MASK) != 0)
    {
        const float grow = px(k_ring) * 0.5f;
        dl->AddRect(rect.Min - ImVec2(grow, grow), rect.Max + ImVec2(grow, grow), ring,
                    round + grow, px(k_ring));
    }
    dl->AddRectFilled(rect.Min, rect.Max, motion::mix(c_background, c_shadow, k_well), round);
    dl->AddRect(rect.Min, rect.Max, edge, round, px(1.f));

    const float icon = px(k_icon);
    icons::draw(desc.icon, dl,
                ImVec2(rect.Min.x + px(k_icon_left), rect.GetCenter().y - icon * 0.5f), icon,
                icon_ink);

    ImFont* f = font_medium(k_text);
    const float right_slot = desc.password ? px(k_reveal_w) : px(k_icon_left);
    const ImRect field(ImVec2(rect.Min.x + px(k_text_left), rect.Min.y),
                       ImVec2(rect.Max.x - right_slot, rect.Max.y));

    ui_runtime::push_font(f);
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding,
                        ImVec2(0.f, (field.GetHeight() - f->LegacySize) * 0.5f));
    ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize, 0.f);
    ImGui::PushStyleColor(ImGuiCol_FrameBg, IM_COL32_BLACK_TRANS);
    ImGui::PushStyleColor(ImGuiCol_FrameBgHovered, IM_COL32_BLACK_TRANS);
    ImGui::PushStyleColor(ImGuiCol_FrameBgActive, IM_COL32_BLACK_TRANS);
    ImGui::PushStyleColor(ImGuiCol_Text, c_foreground);
    ImGui::PushStyleColor(ImGuiCol_TextSelectedBg, motion::with_alpha(c_primary, 0.35f));
    ImGui::PushStyleColor(ImGuiCol_InputTextCursor, IM_COL32_BLACK_TRANS);
    ImGui::PushStyleColor(ImGuiCol_NavCursor, IM_COL32_BLACK_TRANS);

    ImGui::SetCursorScreenPos(field.Min);
    if (desc.focus)
        ImGui::SetKeyboardFocusHere();
    ImGui::SetNextItemWidth(field.GetWidth());
    ImGuiInputTextFlags flags = 0;
    if (desc.password)
        flags |= ImGuiInputTextFlags_NoUndoRedo;
    if (desc.password && !s->revealed)
        flags |= ImGuiInputTextFlags_Password;
    const bool changed =
        ImGui::InputText("##field", desc.buffer, static_cast<size_t>(desc.buffer_size), flags);
    s->focused = ImGui::IsItemActive();

    ImGui::PopStyleColor(7);
    ImGui::PopStyleVar(2);
    ui_runtime::pop_font();

    draw_caret(dl, s->cursor, field, px(k_caret_h), s->focused, c_foreground);

    if (desc.buffer[0] == '\0' && desc.placeholder)
        draw_text(dl, f, ImVec2(field.Min.x, ImFloor(field.GetCenter().y - f->LegacySize * 0.5f)),
                  c_muted_foreground, desc.placeholder);

    if (desc.password)
    {
        const ImRect reveal(ImVec2(rect.Max.x - px(k_reveal_w), rect.Min.y), rect.Max);
        const ImGuiID reveal_id = claim_item("reveal", reveal);
        bool reveal_hovered = false, held = false;
        if (ImGui::ButtonBehavior(reveal, reveal_id, &reveal_hovered, &held))
            s->revealed = !s->revealed;
        const ImU32 ink = s->reveal_ink.update(reveal_hovered ? c_foreground : c_muted_foreground,
                                               dt, motion::k_fade);
        const ImVec2 at = reveal.GetCenter() - ImVec2(icon, icon) * 0.5f;
        icons::draw(s->revealed ? icons::id::eye_off : icons::id::eye, dl, at, icon, ink);
    }

    ImGui::PopID();
    return changed;
}
}
