#pragma once

#include "loader/data/strings.h"

#include <span>

namespace vexa::loader
{
struct help_cell
{
    constexpr help_cell() = default;
    constexpr help_cell(text k) : key(k) {}
    constexpr help_cell(const char* s) : literal(s) {}

    text key = text::count;
    const char* literal = nullptr;
};

inline constexpr int k_help_columns = 3;

struct help_table
{
    std::span<const help_cell[k_help_columns]> rows;
    int columns;
    float widths[k_help_columns];
    bool code_first;
};

struct help_block
{
    enum class kind
    {
        text,
        heading,
        table,
    };

    kind type;
    text key = text::count;
    const help_table* table = nullptr;
};

struct help_page
{
    text section;
    text title;
    text subtitle;
    std::span<const help_block> blocks;
};

inline constexpr int k_help_page_count = 7;
extern const help_page k_help_pages[k_help_page_count];
}
