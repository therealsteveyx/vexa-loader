#include "assets/images.h"

#include "assets/accent_split.h"
#include "assets/cover_data.h"
#include "assets/image_data.h"
#include "core/language.h"
#include "graphics/texture.h"

#include <memory>

#pragma warning(push, 0)
#define STB_IMAGE_IMPLEMENTATION
#define STBI_ONLY_PNG
#define STBI_ONLY_JPEG
#define STBI_NO_STDIO
#include "stb/stb_image.h"
#pragma warning(pop)

namespace vexa::images
{
namespace
{
static_assert(i18n::k_language_count == k_menu_png_count);

struct texture
{
    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> srv;
    ImVec2 size;
};

struct pixel_deleter
{
    void operator()(stbi_uc* pixels) const
    {
        stbi_image_free(pixels);
    }
};

struct bitmap
{
    std::unique_ptr<stbi_uc, pixel_deleter> pixels;
    int width = 0;
    int height = 0;
};

ID3D11Device* g_device = nullptr;
ID3D11DeviceContext* g_context = nullptr;
texture g_textures[static_cast<int>(id::count)];
texture g_covers[k_cover_count];
texture g_backdrops[k_cover_count];
int g_menu = -1;

texture& at(id which)
{
    return g_textures[static_cast<int>(which)];
}

ImTextureID texture_id(const texture& t)
{
    return reinterpret_cast<ImTextureID>(t.srv.Get());
}

bitmap decode(const std::vector<unsigned char>& bytes)
{
    bitmap image;
    int channels = 0;
    image.pixels.reset(stbi_load_from_memory(bytes.data(), static_cast<int>(bytes.size()),
                                             &image.width, &image.height, &channels, 4));
    return image;
}

texture upload(const unsigned char* pixels, int width, int height)
{
    texture t;
    t.srv =
        graphics::create_rgba_texture(g_device, g_context, pixels, static_cast<unsigned int>(width),
                                      static_cast<unsigned int>(height));
    t.size = ImVec2(static_cast<float>(width), static_cast<float>(height));
    return t;
}

texture load(const std::vector<unsigned char>& bytes)
{
    const bitmap image = decode(bytes);
    return image.pixels ? upload(image.pixels.get(), image.width, image.height) : texture{};
}

void load_menu(int index)
{
    const bitmap image = decode(menu_png[index]);
    if (!image.pixels)
        return;

    const accent_layers layers = split_accent(image.pixels.get(), image.width, image.height);
    at(id::menu) = upload(image.pixels.get(), image.width, image.height);
    at(id::menu_accent) = upload(layers.accent.data(), image.width, image.height);
    at(id::menu_label) = upload(layers.label.data(), image.width, image.height);
    g_menu = index;
}
}

void init(ID3D11Device* device, ID3D11DeviceContext* context)
{
    g_device = device;
    g_context = context;
    at(id::logo) = load(logo_png);
    at(id::avatar) = load(avatar_png);
    for (int i = 0; i < k_cover_count; i++)
    {
        g_covers[i] = load(cover_jpg[i]);
        g_backdrops[i] = load(cover_blur_jpg[i]);
    }
    load_menu(0);
}

void shutdown()
{
    for (texture& t : g_textures)
        t = {};
    for (texture& t : g_covers)
        t = {};
    for (texture& t : g_backdrops)
        t = {};
    g_menu = -1;
    g_device = nullptr;
    g_context = nullptr;
}

void select_menu(int language)
{
    if (language != g_menu && g_device)
        load_menu(language);
}

ImVec2 size(id which)
{
    return at(which).size;
}

void draw(ImDrawList* dl, id which, const ImRect& image, const ImRect& clip, float rounding,
          ImDrawFlags corners, ImU32 tint)
{
    const texture& t = at(which);
    ImRect shown = image;
    shown.ClipWithFull(clip);
    if (!t.srv || shown.GetWidth() <= 0.f || shown.GetHeight() <= 0.f)
        return;

    const ImVec2 extent = image.GetSize();
    dl->AddImageRounded(texture_id(t), shown.Min, shown.Max, (shown.Min - image.Min) / extent,
                        (shown.Max - image.Min) / extent, tint, rounding, corners);
}

float logo_width(float height)
{
    const ImVec2 source = size(id::logo);
    return source.y > 0.f ? height * source.x / source.y : 0.f;
}

void draw_logo(ImDrawList* dl, const ImVec2& top_left, float height, ImU32 tint)
{
    const ImRect rect(top_left, top_left + ImVec2(logo_width(height), height));
    draw(dl, id::logo, rect, rect, 0.f, ImDrawFlags_RoundCornersNone, tint);
}

bool draw_cover(ImDrawList* dl, int index, const ImRect& rect, float rounding)
{
    const texture& t = g_covers[index];
    if (!t.srv)
        return false;
    dl->AddImageRounded(texture_id(t), rect.Min, rect.Max, ImVec2(0.f, 0.f), ImVec2(1.f, 1.f),
                        IM_COL32_WHITE, rounding);
    return true;
}

void draw_backdrop(ImDrawList* dl, int index, const ImRect& rect, float rounding, ImU32 tint)
{
    const texture& t = g_backdrops[index];
    if (!t.srv)
        return;
    const float fit = (rect.GetWidth() / rect.GetHeight()) / (t.size.x / t.size.y);
    const float span = ImMin(1.f / fit, 1.f);
    const ImVec2 uv_min(0.f, (1.f - span) * 0.5f);
    const ImVec2 uv_max(1.f, uv_min.y + span);
    dl->AddImageRounded(texture_id(t), rect.Min, rect.Max, uv_min, uv_max, tint, rounding);
}
}
