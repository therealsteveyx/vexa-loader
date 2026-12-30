#include "app/window_drag.h"

#include "imgui.h"

namespace vexa::app
{
window_drag::window_drag(HWND window) : window_(window) {}

void window_drag::update()
{
    const bool over_background = ImGui::IsWindowHovered(ImGuiHoveredFlags_AnyWindow) &&
                                 !ImGui::IsAnyItemHovered() && !ImGui::IsAnyItemActive();
    if (over_background && ImGui::IsMouseClicked(ImGuiMouseButton_Left))
    {
        dragging_ = true;
        ::GetCursorPos(&start_cursor_);
        ::GetWindowRect(window_, &start_rect_);
    }

    if (!ImGui::IsMouseDown(ImGuiMouseButton_Left))
        dragging_ = false;
    if (!dragging_)
        return;

    POINT cursor{};
    ::GetCursorPos(&cursor);
    ::SetWindowPos(window_, nullptr, start_rect_.left + (cursor.x - start_cursor_.x),
                   start_rect_.top + (cursor.y - start_cursor_.y), 0, 0,
                   SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
}
}
