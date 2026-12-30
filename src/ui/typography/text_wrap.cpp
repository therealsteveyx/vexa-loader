#include "ui/typography/text_wrap.h"

#include "imgui_internal.h"

#include <cstring>

namespace vexa
{
namespace
{
struct span
{
    const char* begin;
    const char* end;
};

const char* skip_spaces(const char* at, const char* end)
{
    while (at < end && *at == ' ')
        at++;
    return at;
}

const char* skip_word(const char* at, const char* end)
{
    while (at < end && *at != ' ')
        at++;
    return at;
}

ImVector<span> wrap_forward(const wrapped_text& layout, const char* text)
{
    ImVector<span> lines;
    const char* const end = text + std::strlen(text);
    for (const char* line = text; line < end;)
    {
        const char* stop =
            layout.font->CalcWordWrapPosition(layout.font->LegacySize, line, end, layout.width);
        if (stop == line)
            stop++;
        lines.push_back({line, stop});
        line = skip_spaces(stop, end);
    }
    return lines;
}

ImVector<span> wrap_backward(const wrapped_text& layout, const char* text)
{
    ImVector<span> words;
    const char* const end = text + std::strlen(text);
    for (const char* at = skip_spaces(text, end); at < end; at = skip_spaces(at, end))
    {
        const char* stop = skip_word(at, end);
        words.push_back({at, stop});
        at = stop;
    }

    const auto width = [&](const char* begin, const char* stop)
    { return layout.font->CalcTextSizeA(layout.font->LegacySize, FLT_MAX, 0.f, begin, stop).x; };
    ImVector<span> lines;
    for (int i = words.Size - 1; i >= 0; i--)
    {
        const char* stop = words[i].end;
        while (i > 0 && width(words[i - 1].begin, stop) <= layout.width)
            i--;
        lines.push_back({words[i].begin, stop});
    }
    return lines;
}

ImVector<span> wrap(const wrapped_text& layout, const char* text)
{
    return layout.right_to_left ? wrap_backward(layout, text) : wrap_forward(layout, text);
}
}

float wrapped_height(const wrapped_text& layout, const char* text)
{
    const int lines = ImMax(wrap(layout, text).Size, 1);
    return static_cast<float>(lines) * layout.font->LegacySize * layout.leading;
}

float draw_wrapped(ImDrawList* dl, const wrapped_text& layout, const ImVec2& top_left, ImU32 col,
                   const char* text)
{
    const float size = layout.font->LegacySize;
    float y = top_left.y;
    for (const span& line : wrap(layout, text))
    {
        dl->AddText(layout.font, size, ImVec2(top_left.x, ImFloor(y)), col, line.begin, line.end);
        y += size * layout.leading;
    }
    return y - top_left.y;
}
}
