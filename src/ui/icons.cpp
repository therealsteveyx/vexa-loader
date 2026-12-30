#include "ui/icons.h"

#include "ui/svg.h"

namespace vexa::icons
{
namespace
{
constexpr float k_view_box = 24.f;
constexpr float k_stroke = 2.f;
}

void draw(id which, ImDrawList* dl, const ImVec2& top_left, float box, ImU32 col)
{
    const auto shape = [&](const svg::shape& s)
    { svg::stroke(dl, s, top_left, box / k_view_box, col, k_stroke); };
    const auto path = [&](const char* d) { shape(svg::path(d)); };
    const auto circle = [&](float cx, float cy, float r) { shape(svg::circle(cx, cy, r)); };

    switch (which)
    {
    case id::check:
        path("M20 6 9 17l-5-5");
        break;

    case id::chevron_down:
        path("m6 9 6 6 6-6");
        break;

    case id::user:
        path("M19 21v-2a4 4 0 0 0-4-4H9a4 4 0 0 0-4 4v2");
        circle(12, 7, 4);
        break;

    case id::lock:
        shape(svg::rounded_rect(3, 11, 18, 11, 2));
        path("M7 11V7a5 5 0 0 1 10 0v4");
        break;

    case id::eye:
        path("M2.062 12.348a1 1 0 0 1 0-.696 10.75 10.75 0 0 1 19.876 0 1 1 0 0 1 0 .696 10.75 "
             "10.75 0 0 1-19.876 0");
        circle(12, 12, 3);
        break;

    case id::eye_off:
        path("M10.733 5.076a10.744 10.744 0 0 1 11.205 6.575 1 1 0 0 1 0 .696 10.747 10.747 0 0 "
             "1-1.444 2.49");
        path("M14.084 14.158a3 3 0 0 1-4.242-4.242");
        path("M17.479 17.499a10.75 10.75 0 0 1-15.417-5.151 1 1 0 0 1 0-.696 10.75 10.75 0 0 1 "
             "4.446-5.143");
        path("m2 2 20 20");
        break;

    case id::crosshair:
        circle(12, 12, 10);
        path("M22 12h-4");
        path("M6 12H2");
        path("M12 6V2");
        path("M12 22v-4");
        break;

    case id::settings:
        path("M9.671 4.136a2.34 2.34 0 0 1 4.659 0 2.34 2.34 0 0 0 3.319 1.915 2.34 2.34 0 0 1 "
             "2.33 4.033 2.34 2.34 0 0 0 0 3.831 2.34 2.34 0 0 1-2.33 4.033 2.34 2.34 0 0 "
             "0-3.319 1.915 2.34 2.34 0 0 1-4.659 0 2.34 2.34 0 0 0-3.32-1.915 2.34 2.34 0 0 "
             "1-2.33-4.033 2.34 2.34 0 0 0 0-3.831A2.34 2.34 0 0 1 6.35 6.051a2.34 2.34 0 0 0 "
             "3.319-1.915");
        circle(12, 12, 3);
        break;

    case id::info:
        circle(12, 12, 10);
        path("M12 16v-4");
        path("M12 8h.01");
        break;

    case id::sliders:
        path("M21 4h-7");
        path("M10 4H3");
        path("M21 12h-9");
        path("M8 12H3");
        path("M21 20h-5");
        path("M12 20H3");
        path("M14 2v4");
        path("M8 10v4");
        path("M16 18v4");
        break;

    case id::palette:
        path("M12 22a1 1 0 0 1 0-20 10 9 0 0 1 10 9 5 5 0 0 1-5 5h-2.25a1.75 1.75 0 0 0-1.4 "
             "2.8l.3.4a1.75 1.75 0 0 1-1.4 2.8z");
        path("M13.5 6.5h.01");
        path("M17.5 10.5h.01");
        path("M6.5 12.5h.01");
        path("M8.5 7.5h.01");
        break;

    case id::logout:
        path("m16 17 5-5-5-5");
        path("M21 12H9");
        path("M9 21H5a2 2 0 0 1-2-2V5a2 2 0 0 1 2-2h4");
        break;

    case id::alert:
        circle(12, 12, 10);
        path("M12 8v4");
        path("M12 16h.01");
        break;

    case id::cloud_off:
        path("m2 2 20 20");
        path("M5.782 5.782A7 7 0 0 0 9 19h8.5a4.5 4.5 0 0 0 1.307-.193");
        path("M21.532 16.5A4.5 4.5 0 0 0 17.5 10h-1.79A7.008 7.008 0 0 0 10 5.07");
        break;

    case id::bell:
        path("M10.268 21a2 2 0 0 0 3.464 0");
        path("M3.262 15.326A1 1 0 0 0 4 17h16a1 1 0 0 0 .74-1.673C19.41 13.956 18 12.499 18 8A6 6 "
             "0 0 0 6 8c0 4.499-1.411 5.956-2.738 7.326");
        break;
    }
}
}
