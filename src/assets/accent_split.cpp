#include "assets/accent_split.h"

#include "imgui.h"
#include "imgui_internal.h"

namespace vexa::images
{
namespace
{
constexpr float k_accent_r = 0x2F;
constexpr float k_accent_g = 0x6B;
constexpr float k_accent_b = 0xFF;
constexpr float k_green_tolerance = 0.18f;
constexpr int k_enclose_reach = 14;
constexpr float k_enclose_alpha = 0.5f;
constexpr float k_min_keep = 0.02f;

float accent_amount(const unsigned char* pixel)
{
    const float r = pixel[0];
    const float g = pixel[1];
    const float b = pixel[2];
    const float amount = ImSaturate((b - r) / (k_accent_b - k_accent_r));
    const float expected_g = r + amount * (k_accent_g - k_accent_r);
    const bool off_hue = ImFabs(g - expected_g) > (k_accent_b - k_accent_r) * k_green_tolerance;
    return off_hue ? 0.f : amount;
}

bool enclosed(const std::vector<float>& amounts, int width, int x, int y)
{
    const auto solid = [&](int at)
    {
        return at >= 0 && at < width &&
               amounts[static_cast<std::size_t>(y * width + at)] > k_enclose_alpha;
    };
    bool left = false;
    bool right = false;
    for (int d = 1; d <= k_enclose_reach && !(left && right); d++)
    {
        left = left || solid(x - d);
        right = right || solid(x + d);
    }
    return left && right;
}

unsigned char to_byte(float value)
{
    return static_cast<unsigned char>(value * 255.f + 0.5f);
}

unsigned char remove_accent(unsigned char channel, float accent, float amount)
{
    const float keep = ImMax(1.f - amount, k_min_keep);
    return static_cast<unsigned char>(ImClamp((channel - amount * accent) / keep, 0.f, 255.f));
}
}

accent_layers split_accent(unsigned char* pixels, int width, int height)
{
    const std::size_t count = static_cast<std::size_t>(width) * static_cast<std::size_t>(height);
    std::vector<float> amounts(count);
    for (std::size_t i = 0; i < count; i++)
        amounts[i] = accent_amount(pixels + i * 4u);

    accent_layers layers;
    layers.accent.assign(count * 4u, 255u);
    layers.label.assign(count * 4u, 255u);
    for (int y = 0; y < height; y++)
        for (int x = 0; x < width; x++)
        {
            const std::size_t i = static_cast<std::size_t>(y * width + x);
            unsigned char* p = pixels + i * 4u;
            const float amount = amounts[i];
            unsigned char& accent = layers.accent[i * 4u + 3u];
            unsigned char& label = layers.label[i * 4u + 3u];

            float ink = 0.f;
            if (amount < 1.f && enclosed(amounts, width, x, y))
                ink = ImSaturate((p[0] - k_accent_r) / (255.f - k_accent_r));
            if (ink > 0.f)
            {
                accent = 255u;
                label = to_byte(ink);
                continue;
            }

            accent = to_byte(amount);
            label = 0u;
            if (amount <= 0.f)
                continue;
            p[0] = remove_accent(p[0], k_accent_r, amount);
            p[1] = remove_accent(p[1], k_accent_g, amount);
            p[2] = remove_accent(p[2], k_accent_b, amount);
        }
    return layers;
}
}
