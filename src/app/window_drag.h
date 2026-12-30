#pragma once

#include <windows.h>

namespace vexa::app
{
class window_drag final
{
  public:
    explicit window_drag(HWND window);

    void update();

  private:
    HWND window_;
    bool dragging_ = false;
    POINT start_cursor_{};
    RECT start_rect_{};
};
}
