#include "loader/data/help_pages.h"

namespace vexa::loader
{
namespace
{
constexpr help_block body(text key)
{
    return {help_block::kind::text, key};
}

constexpr help_block heading(text key)
{
    return {help_block::kind::heading, key};
}

constexpr help_block table(const help_table& content)
{
    return {help_block::kind::table, text::count, &content};
}

constexpr help_cell k_requirement_rows[][k_help_columns] = {
    {text::col_system, text::col_required},     {"Windows", text::req_windows_v},
    {text::account, text::req_account_v},       {text::req_game, text::req_game_v},
    {text::req_overlays, text::req_overlays_v},
};

constexpr help_cell k_account_error_rows[][k_help_columns] = {
    {text::col_error, text::col_meaning, text::col_fix},
    {"A001", text::e_a001_m, text::e_a001_f},
    {"A002", text::e_a002_m, text::e_a002_f},
    {"L001", text::e_l001_m, text::e_l001_f},
    {"L002", text::e_l002_m, text::e_l002_f},
};

constexpr help_cell k_launch_error_rows[][k_help_columns] = {
    {text::col_error, text::col_meaning, text::col_fix},
    {"G001", text::e_g001_m, text::e_g001_f},
    {"G002", text::e_g002_m, text::e_g002_f},
    {"U001", text::e_u001_m, text::e_u001_f},
};

constexpr help_table k_requirement_table{k_requirement_rows, 2, {0.38f, 0.62f}, false};
constexpr help_table k_account_errors{k_account_error_rows, 3, {0.18f, 0.37f, 0.45f}, true};
constexpr help_table k_launch_errors{k_launch_error_rows, 3, {0.18f, 0.37f, 0.45f}, true};

constexpr help_block k_introduction[] = {
    body(text::intro_p1),
    heading(text::how_it_works),
    body(text::intro_p2),
};

constexpr help_block k_quickstart[] = {
    heading(text::qs_h1), body(text::qs_p1),    heading(text::qs_h2),
    body(text::qs_p2),    heading(text::qs_h3), body(text::qs_p3),
};

constexpr help_block k_requirements[] = {
    body(text::req_p1),
    table(k_requirement_table),
};

constexpr help_block k_license[] = {
    body(text::lic_p1),
    heading(text::lifetime),
    body(text::lic_p2),
};

constexpr help_block k_hwid[] = {
    body(text::hwid_p1),
    heading(text::hwid_h),
    body(text::hwid_p2),
};

constexpr help_block k_faq[] = {
    heading(text::faq_q1),
    body(text::faq_a1),
    heading(text::faq_q2),
    body(text::faq_a2),
};

constexpr help_block k_errors[] = {
    body(text::err_p1),    heading(text::err_h1),  table(k_account_errors),
    heading(text::err_h2), table(k_launch_errors),
};
}

const help_page k_help_pages[k_help_page_count] = {
    {text::sec_getting_started, text::pg_intro, text::sub_intro, k_introduction},
    {text::sec_getting_started, text::pg_quickstart, text::sub_quickstart, k_quickstart},
    {text::sec_getting_started, text::pg_requirements, text::sub_requirements, k_requirements},
    {text::sec_using, text::pg_license, text::sub_license, k_license},
    {text::sec_using, text::pg_hwid, text::sub_hwid, k_hwid},
    {text::sec_support, text::pg_faq, text::sub_faq, k_faq},
    {text::sec_support, text::pg_errors, text::sub_errors, k_errors},
};
}
