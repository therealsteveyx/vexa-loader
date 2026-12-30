#include "loader/widgets/bevel.h"

#include "ui/motion.h"
#include "ui/primitives.h"
#include "ui/theme.h"

namespace vexa::loader
{
namespace
{
constexpr float k_edge = 1.f;

struct ramp
{
    ImU32 top;
    ImU32 middle;
    ImU32 bottom;
    float middle_at;
};

ImU32 sample(const ramp& r, float t)
{
    if (t <= r.middle_at)
        return motion::mix(r.top, r.middle, t / r.middle_at);
    return motion::mix(r.middle, r.bottom, (t - r.middle_at) / (1.f - r.middle_at));
}

void shade(ImDrawList* dl, int first_vertex, const ImRect& rect, const ramp& r)
{
    shade_vertices(dl, first_vertex, rect, [&](float t) { return sample(r, t); });
}

void fill(ImDrawList* dl, const ImRect& rect, float rounding, ImDrawFlags corners, const ramp& r)
{
    const int first = dl->VtxBuffer.Size;
    dl->AddRectFilled(rect.Min, rect.Max, c_highlight, rounding, corners);
    shade(dl, first, rect, r);
}

void stroke(ImDrawList* dl, const ImRect& rect, float rounding, ImDrawFlags corners, const ramp& r)
{
    const float half = px(k_edge) * 0.5f;
    const int first = dl->VtxBuffer.Size;
    dl->AddRect(rect.Min + ImVec2(half, half), rect.Max - ImVec2(half, half), c_highlight, rounding,
                px(k_edge), corners);
    shade(dl, first, rect, r);
}
}

void raised(ImDrawList* dl, const ImRect& rect, float rounding, ImDrawFlags corners)
{
    fill(dl, rect, rounding, corners,
         {motion::mix(c_card, c_highlight, 0.05f), c_card, motion::mix(c_card, c_shadow, 0.12f),
          0.35f});
    stroke(dl, rect, rounding, corners,
           {motion::mix(c_card, c_highlight, 0.16f), motion::mix(c_card, c_highlight, 0.08f),
            motion::mix(c_card, c_highlight, 0.04f), 0.3f});
}
}
