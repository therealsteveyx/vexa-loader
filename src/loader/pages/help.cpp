#include "loader/pages/help.h"

#include "core/language.h"
#include "loader/data/help_pages.h"
#include "loader/widgets/item.h"
#include "ui/controls/scroll.h"
#include "ui/motion.h"
#include "ui/primitives.h"
#include "ui/theme.h"
#include "ui/typography/text_wrap.h"

namespace vexa::loader
{
namespace
{
constexpr float k_side_left = 24.f;
constexpr float k_side_top = 12.f;
constexpr float k_side_w = 168.f;
constexpr float k_side_heading = 10.5f;
constexpr float k_side_heading_gap = 14.f;
constexpr float k_side_heading_bottom = 8.f;
constexpr float k_side_item = 12.5f;
constexpr float k_side_item_h = 27.f;
constexpr float k_side_pad = 10.f;
constexpr float k_side_round = 7.f;
constexpr float k_side_selected = 0.045f;

constexpr float k_doc_left = 212.f;
constexpr float k_doc_right = 28.f;
constexpr float k_doc_pad = 24.f;
constexpr float k_doc_top = 14.f;
constexpr float k_doc_bottom = 28.f;
constexpr float k_doc_fade = 40.f;

constexpr float k_title_size = 22.f;
constexpr float k_subtitle_size = 13.f;
constexpr float k_subtitle_gap = 6.f;
constexpr float k_rule_gap = 14.f;
constexpr float k_body_size = 12.5f;
constexpr float k_body_leading = 1.65f;
constexpr float k_body_mute = 0.25f;
constexpr float k_block_gap = 14.f;
constexpr float k_heading_size = 15.f;
constexpr float k_heading_top = 4.f;
constexpr float k_heading_gap = 10.f;

constexpr float k_table_round = 10.f;
constexpr float k_table_head_size = 10.5f;
constexpr float k_table_text_size = 12.f;
constexpr float k_table_leading = 1.5f;
constexpr float k_table_pad_x = 12.f;
constexpr float k_table_pad_y = 9.f;
constexpr float k_table_head_lift = 0.012f;
constexpr float k_table_gap = 20.f;

int g_page = 0;
smooth_scroll g_scroll;
float g_content_h = 0.f;
color_tween g_ink[k_help_page_count];
color_tween g_fill[k_help_page_count];

const char* cell_text(const help_cell& cell)
{
    return cell.literal ? cell.literal : tr(cell.key);
}

wrapped_text wrap_layout(ImFont* f, float width, float leading)
{
    return {f, width, leading, i18n::current() == i18n::language::arabic};
}

wrapped_text cell_layout(const help_table& table, int column, float table_w)
{
    return wrap_layout(font_medium(k_table_text_size),
                       table.widths[column] * table_w - px(k_table_pad_x) * 2.f, k_table_leading);
}

float row_height(const help_table& table, std::size_t row, float table_w)
{
    if (row == 0)
        return font_semibold(k_table_head_size)->LegacySize + px(k_table_pad_y) * 2.f;

    float height = font_medium(k_table_text_size)->LegacySize;
    for (int c = 0; c < table.columns; c++)
        height = ImMax(
            height, wrapped_height(cell_layout(table, c, table_w), cell_text(table.rows[row][c])));
    return height + px(k_table_pad_y) * 2.f;
}

void draw_row(ImDrawList* dl, const help_table& table, std::size_t row, const ImVec2& top_left,
              float table_w)
{
    float x = top_left.x;
    for (int c = 0; c < table.columns; c++)
    {
        const ImVec2 at = ImVec2(x, top_left.y) + px(k_table_pad_x, k_table_pad_y);
        const char* content = cell_text(table.rows[row][c]);
        if (row == 0)
            draw_text(dl, font_semibold(k_table_head_size), at, c_muted_foreground, content);
        else if (c == 0 && table.code_first)
            draw_text(dl, font_semibold(k_table_text_size), at, c_foreground, content);
        else
            draw_wrapped(dl, cell_layout(table, c, table_w), at, c_foreground, content);
        x += table_w * table.widths[c];
    }
}

float draw_table(ImDrawList* dl, const help_table& table, const ImVec2& top_left, float width)
{
    const float round = px(k_table_round);
    const float right = top_left.x + width;
    dl->AddRectFilled(top_left, ImVec2(right, top_left.y + row_height(table, 0, width)),
                      motion::mix(c_background, c_highlight, k_table_head_lift), round,
                      ImDrawFlags_RoundCornersTop);

    float y = top_left.y;
    for (std::size_t row = 0; row < table.rows.size(); row++)
    {
        if (row > 0)
            dl->AddRectFilled(ImVec2(top_left.x, y), ImVec2(right, y + px(1.f)), c_border);
        draw_row(dl, table, row, ImVec2(top_left.x, y), width);
        y += row_height(table, row, width);
    }
    dl->AddRect(top_left, ImVec2(right, y), c_border, round, px(1.f));
    return y - top_left.y;
}

void index_item(ImDrawList* dl, const ImRect& row, int page)
{
    ImGui::PushID(page);
    const ImGuiID id = claim_item("page", row);
    ImGui::PopID();
    bool hovered = false, held = false;
    if (ImGui::ButtonBehavior(row, id, &hovered, &held) && g_page != page)
    {
        g_page = page;
        g_scroll.jump(0.0);
    }

    const float dt = ImGui::GetIO().DeltaTime;
    const bool selected = g_page == page;
    const ImU32 fill = g_fill[page].update(
        motion::with_alpha(c_highlight, selected ? k_side_selected : 0.f), dt, motion::k_fade);
    const ImU32 ink = g_ink[page].update(selected || hovered ? c_foreground : c_muted_foreground,
                                         dt, motion::k_fade);
    if ((fill & IM_COL32_A_MASK) != 0)
        dl->AddRectFilled(row.Min, row.Max, fill, px(k_side_round));

    ImFont* f = selected ? font_semibold(k_side_item) : font_medium(k_side_item);
    draw_text(dl, f,
              ImVec2(row.Min.x + px(k_side_pad), ImFloor(row.GetCenter().y - f->LegacySize * 0.5f)),
              ink, tr(k_help_pages[page].title));
}

void draw_index(ImDrawList* dl, const ImRect& side)
{
    ImFont* heading = font_semibold(k_side_heading);
    float y = side.Min.y;
    text section = text::count;
    for (int i = 0; i < k_help_page_count; i++)
    {
        if (section != k_help_pages[i].section)
        {
            section = k_help_pages[i].section;
            if (i > 0)
                y += px(k_side_heading_gap);
            draw_text(dl, heading, ImVec2(side.Min.x + px(k_side_pad), y), c_muted_foreground,
                      tr(section));
            y += heading->LegacySize + px(k_side_heading_bottom);
        }
        index_item(dl, ImRect(ImVec2(side.Min.x, y), ImVec2(side.Max.x, y + px(k_side_item_h))), i);
        y += px(k_side_item_h);
    }
}

float draw_title(ImDrawList* dl, const help_page& page, const ImVec2& top_left, float width)
{
    ImFont* title = font_semibold(k_title_size);
    ImFont* subtitle = font_medium(k_subtitle_size);
    float y = top_left.y;
    draw_text(dl, title, top_left, c_foreground, tr(page.title));
    y += title->LegacySize + px(k_subtitle_gap);
    draw_text(dl, subtitle, ImVec2(top_left.x, y), c_muted_foreground, tr(page.subtitle));
    y += subtitle->LegacySize + px(k_rule_gap);
    dl->AddRectFilled(ImVec2(top_left.x, y), ImVec2(top_left.x + width, y + px(1.f)), c_border);
    return y + px(k_rule_gap);
}

float draw_block(ImDrawList* dl, const help_block& block, const ImVec2& top_left, float width)
{
    switch (block.type)
    {
    case help_block::kind::text:
    {
        ImFont* f = font_medium(k_body_size);
        const float height =
            draw_wrapped(dl, wrap_layout(f, width, k_body_leading), top_left,
                         motion::mix(c_foreground, c_muted_foreground, k_body_mute), tr(block.key));
        return height + px(k_block_gap) - f->LegacySize * (k_body_leading - 1.f);
    }

    case help_block::kind::heading:
    {
        ImFont* f = font_semibold(k_heading_size);
        draw_text(dl, f, ImVec2(top_left.x, top_left.y + px(k_heading_top)), c_foreground,
                  tr(block.key));
        return px(k_heading_top) + f->LegacySize + px(k_heading_gap);
    }

    case help_block::kind::table:
        return draw_table(dl, *block.table, top_left, width) + px(k_table_gap);
    }
    return 0.f;
}

void draw_document(ImDrawList* dl, const ImRect& doc)
{
    const float offset = scroll_area(g_scroll, doc, g_content_h);
    const float left = doc.Min.x + px(k_doc_pad);
    const float width = doc.Max.x - left;
    const help_page& page = k_help_pages[g_page];

    dl->PushClipRect(doc.Min, doc.Max, true);
    float y = draw_title(dl, page, ImVec2(left, doc.Min.y + px(k_doc_top) - offset), width);
    for (const help_block& block : page.blocks)
        y += draw_block(dl, block, ImVec2(left, y), width);
    g_content_h = y + offset - doc.Min.y + px(k_doc_bottom);
    dl->PopClipRect();

    const ImU32 clear = motion::with_alpha(c_background, 0.f);
    dl->AddRectFilledMultiColor(ImVec2(doc.Min.x + px(1.f), doc.Max.y - px(k_doc_fade)), doc.Max,
                                clear, clear, c_background, c_background);
}
}

void draw_help(ImDrawList* dl, const ImRect& area)
{
    const ImVec2 side = area.Min + px(k_side_left, k_side_top);
    draw_index(dl, ImRect(side, ImVec2(side.x + px(k_side_w), area.Max.y)));

    const ImRect doc(ImVec2(area.Min.x + px(k_doc_left), area.Min.y),
                     ImVec2(area.Max.x - px(k_doc_right), area.Max.y));
    dl->AddRectFilled(ImVec2(doc.Min.x, side.y), ImVec2(doc.Min.x + px(1.f), doc.Max.y), c_border);
    draw_document(dl, doc);
}
}
