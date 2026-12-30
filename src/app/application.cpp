#include "app/application.h"

#include "app/window_drag.h"
#include "assets/flags.h"
#include "assets/fonts/fallback_data.h"
#include "assets/images.h"
#include "core/product_info.h"
#include "graphics/d3d11_renderer.h"
#include "loader/loader.h"
#include "loader/style.h"
#include "loader/widgets/language_select.h"
#include "platform/win32_window.h"
#include "ui/imgui_session.h"
#include "ui/runtime.h"
#include "ui/theme.h"
#include "ui/typography/font_cache.h"

#include "imgui.h"
#include "imgui_impl_dx11.h"
#include "imgui_impl_win32.h"

#include <dxgi.h>

#include <optional>

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND window, UINT message,
                                                             WPARAM w_param, LPARAM l_param);

namespace vexa::app
{
namespace
{
constexpr float k_default_font = 14.f;
constexpr float k_cjk_scale = 1.08f;
constexpr float k_arabic_scale = 1.3f;
constexpr DWORD k_occluded_sleep_ms = 10;
constexpr int k_exit_failure = 1;

struct texture_scope
{
    texture_scope(ID3D11Device* device, ID3D11DeviceContext* context)
    {
        images::init(device, context);
        flags::init(device, context);
    }

    ~texture_scope()
    {
        images::shutdown();
        flags::shutdown();
    }

    texture_scope(const texture_scope&) = delete;
    texture_scope& operator=(const texture_scope&) = delete;
};

void set_dpi(UINT dpi, bool rebuild_fonts)
{
    const UINT safe_dpi = dpi > 0 ? dpi : USER_DEFAULT_SCREEN_DPI;
    ui_runtime::set_scale(
        static_cast<float>(safe_dpi) / static_cast<float>(USER_DEFAULT_SCREEN_DPI), rebuild_fonts);
}

std::optional<LRESULT> handle_message(HWND window, UINT message, WPARAM w_param, LPARAM l_param)
{
    if (ImGui_ImplWin32_WndProcHandler(window, message, w_param, l_param))
        return static_cast<LRESULT>(true);

    if (message == WM_DPICHANGED)
        set_dpi(static_cast<UINT>(HIWORD(w_param)), true);
    if (message == WM_KEYDOWN && w_param == VK_ESCAPE && !loader::language_select_open() &&
        !ImGui::GetIO().WantTextInput)
    {
        ::PostMessageW(window, WM_CLOSE, 0, 0);
        return static_cast<LRESULT>(0);
    }
    return std::nullopt;
}

void load_fonts()
{
    fonts.install_kerning();
    fonts.add_fallback(noto_sans_sc, k_cjk_scale);
    fonts.add_fallback(noto_sans_arabic, k_arabic_scale);
    font_regular(k_default_font);
}

bool apply_resize(platform::win32_window& window, graphics::d3d11_renderer& renderer)
{
    const std::optional<platform::client_extent> extent = window.take_pending_resize();
    if (!extent || extent->width == 0 || extent->height == 0)
        return true;
    return renderer.resize(extent->width, extent->height);
}

void fit_window(const platform::win32_window& window)
{
    const ImVec2 size = px(loader::style::k_width, loader::style::k_height);
    window.set_client_size({static_cast<UINT>(size.x + 0.5f), static_cast<UINT>(size.y + 0.5f)});
}
}

int run()
{
    ImGui_ImplWin32_EnableDpiAwareness();
    const UINT initial_dpi = ::GetDpiForSystem();
    set_dpi(initial_dpi, false);

    platform::window_config config;
    config.class_name = product_info::k_window_class;
    config.title = product_info::k_window_title;
    config.logical_width = static_cast<int>(loader::style::k_width);
    config.logical_height = static_cast<int>(loader::style::k_height);

    platform::win32_window window;
    if (!window.create(config, initial_dpi, handle_message))
        return k_exit_failure;

    graphics::d3d11_renderer renderer;
    if (!renderer.initialize(window.native_handle()))
        return k_exit_failure;

    window.show();

    imgui_session imgui;
    if (!imgui.initialize(window.native_handle(), renderer.device(), renderer.context()))
        return k_exit_failure;

    load_fonts();
    const texture_scope textures(renderer.device(), renderer.context());
    window_drag drag(window.native_handle());

    while (window.pump_messages())
    {
        const HRESULT visibility = renderer.test_occlusion();
        if (visibility == DXGI_STATUS_OCCLUDED)
        {
            ::Sleep(k_occluded_sleep_ms);
            continue;
        }
        if (FAILED(visibility) || !apply_resize(window, renderer))
            return k_exit_failure;

        fonts.update();
        imgui.new_frame();
        loader::render(ImVec2(0.f, 0.f));
        ui_runtime::collect_animation_states();
        drag.update();
        fit_window(window);

        ImGui::Render();
        renderer.clear({0.f, 0.f, 0.f, 0.f});
        ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());

        if (FAILED(renderer.present()))
            return k_exit_failure;
    }
    return 0;
}
}
