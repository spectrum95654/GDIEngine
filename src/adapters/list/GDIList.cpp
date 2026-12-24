#include "detail/GDITechnicalGeometry.hpp"
#include "GDICheckGeometry.hpp"
#include "GDIActionGeometry.hpp"
#include "GDIList.hpp"
#include <cwchar>
#include "GDISelection.hpp"

namespace gdi_engine {
const wchar_t *list_glyph_name(ListGlyph g) noexcept {
    switch (g) {

#if GDI_ENGINE_LIST_Refresh
    case ListGlyph::Refresh:
        return L"Refresh";
#endif

#if GDI_ENGINE_LIST_Sun
    case ListGlyph::Sun:
        return L"Sun";
#endif

#if GDI_ENGINE_LIST_Moon
    case ListGlyph::Moon:
        return L"Moon";
#endif

#if GDI_ENGINE_LIST_Close
    case ListGlyph::Close:
        return L"Close";
#endif

#if GDI_ENGINE_LIST_FolderMinus
    case ListGlyph::FolderMinus:
        return L"FolderMinus";
#endif

#if GDI_ENGINE_LIST_Drive
    case ListGlyph::Drive:
        return L"Drive";
#endif

#if GDI_ENGINE_LIST_Eye || GDI_ENGINE_LIST_EyeOff
#if GDI_ENGINE_LIST_Eye
    case ListGlyph::Eye:
#endif
#if GDI_ENGINE_LIST_EyeOff
    case ListGlyph::EyeOff:
#endif
        return L"Eye";
#endif

#if GDI_ENGINE_LIST_Down
    case ListGlyph::Down:
        return L"Down";
#endif

#if GDI_ENGINE_LIST_Up
    case ListGlyph::Up:
        return L"Up";
#endif

#if GDI_ENGINE_LIST_Check || GDI_ENGINE_LIST_Square
#if GDI_ENGINE_LIST_Check
    case ListGlyph::Check:
#endif
#if GDI_ENGINE_LIST_Square
    case ListGlyph::Square:
#endif
        return L"Check";
#endif

#if GDI_ENGINE_LIST_Circle
    case ListGlyph::Circle:
        return L"Circle";
#endif

#if GDI_ENGINE_LIST_CircleCheck
    case ListGlyph::CircleCheck:
        return L"CircleCheck";
#endif

#if GDI_ENGINE_LIST_Partial
    case ListGlyph::Partial:
        return L"Partial";
#endif

#if GDI_ENGINE_LIST_Stop
    case ListGlyph::Stop:
        return L"Stop";
#endif

#if GDI_ENGINE_LIST_Info
    case ListGlyph::Info:
        return L"Info";
#endif
    default:
        return L"";
    }
}

void draw_list_glyph(HDC dc, ListGlyph icon, RECT b, COLORREF color, COLORREF background) {
    int s = static_cast<int>((std::min)(b.right - b.left, b.bottom - b.top));
    if (!dc || s <= 0 || s > 256 || !RectVisible(dc, &b) || !*list_glyph_name(icon))
        return;
    const int cx = b.left + (b.right - b.left - s) / 2 + s / 2,
              cy = b.top + (b.bottom - b.top - s) / 2 + s / 2;
    auto geometry = [&](GlyphCanvas &c) {
        auto p = [](int x, int y) { return POINT{x, y}; };
        auto line = [&](std::initializer_list<POINT> a) { c.path(a); };
        auto ellipse = [&](int a, int top, int e, int f) {
            c.circle((a + e) / 2, (top + f) / 2, (e - a) / 2);
        };
        auto rect = [&](int a, int top, int e, int f) { c.rounded(a, top, e, f, 4); };
        auto curve = [&](std::initializer_list<POINT> a) {
            if (a.size() < 4)
                return;
            auto i = a.begin(); // all existing paths contain complete cubic segments
            // Use the original control points without allocating a vector.
            for (auto j = i + 1; a.end() - j >= 3; j += 3) {
                c.curve(static_cast<int>(i->x), static_cast<int>(i->y), {j[0], j[1], j[2]});
                i = j + 2;
            }
        };
        switch (icon) {
        default:
            break;

#if GDI_ENGINE_LIST_Refresh
        case ListGlyph::Refresh:
            action_geometry::action_glyph<action_geometry::ActionIcon::Refresh>(c);
            break;
#endif

#if GDI_ENGINE_LIST_Sun
        case ListGlyph::Sun:
            technical_geometry::sun(c);
            break;
#endif

#if GDI_ENGINE_LIST_Moon
        case ListGlyph::Moon:
            curve({p(13, 2), p(0, 3), p(0, 22), p(13, 22), p(17, 22), p(21, 19), p(22, 15), p(12, 19),
                   p(6, 10), p(13, 2)});
            break;
#endif

#if GDI_ENGINE_LIST_Close
        case ListGlyph::Close:
            line({p(5, 5), p(19, 19)});
            line({p(19, 5), p(5, 19)});
            break;
#endif

#if GDI_ENGINE_LIST_FolderMinus
        case ListGlyph::FolderMinus:
            line({p(2, 20), p(2, 5), p(9, 5), p(12, 8), p(22, 8), p(22, 20), p(2, 20)});
            line({p(8, 14), p(16, 14)});
            break;
#endif

#if GDI_ENGINE_LIST_Drive
        case ListGlyph::Drive:
            line({p(2, 15), p(6, 4), p(18, 4), p(22, 15), p(22, 20), p(2, 20), p(2, 15), p(22, 15)});
            line({p(6, 17), p(8, 17)});
            line({p(11, 17), p(13, 17)});
            break;
#endif

#if GDI_ENGINE_LIST_Eye || GDI_ENGINE_LIST_EyeOff
#if GDI_ENGINE_LIST_Eye
        case ListGlyph::Eye:
#endif
#if GDI_ENGINE_LIST_EyeOff
        case ListGlyph::EyeOff:
#endif
            curve({p(2, 12), p(8, 2), p(16, 2), p(22, 12), p(16, 22), p(8, 22), p(2, 12)});
            ellipse(9, 9, 15, 15);
            if (icon == ListGlyph::EyeOff)
                line({p(2, 2), p(22, 22)});
            break;
#endif

#if GDI_ENGINE_LIST_Down
        case ListGlyph::Down:
            line({p(5, 9), p(12, 16), p(19, 9)});
            break;
#endif

#if GDI_ENGINE_LIST_Up
        case ListGlyph::Up:
            line({p(5, 15), p(12, 8), p(19, 15)});
            break;
#endif

#if GDI_ENGINE_LIST_Circle
        case ListGlyph::Circle:
            ellipse(3, 3, 21, 21);
            break;
#endif

#if GDI_ENGINE_LIST_CircleCheck
        case ListGlyph::CircleCheck:
            c.filled_circle(12, 12, 10);
            c.white_path({p(check_geometry::ax, check_geometry::ay),
                          p(check_geometry::bx, check_geometry::by),
                          p(check_geometry::cx, check_geometry::cy)});
            break;
#endif

#if GDI_ENGINE_LIST_Partial
        case ListGlyph::Partial:
            rect(3, 3, 21, 21);
            line({p(7, 12), p(17, 12)});
            break;
#endif

#if GDI_ENGINE_LIST_Stop
        case ListGlyph::Stop:
            rect(5, 5, 19, 19);
            break;
#endif

#if GDI_ENGINE_LIST_Info
        case ListGlyph::Info:
            action_geometry::action_glyph<action_geometry::ActionIcon::Info>(c);
            break;
#endif

#if GDI_ENGINE_LIST_Check || GDI_ENGINE_LIST_Square
#if GDI_ENGINE_LIST_Check
        case ListGlyph::Check:
#endif
#if GDI_ENGINE_LIST_Square
        case ListGlyph::Square:
#endif
            rect(3, 3, 21, 21);
            if (icon == ListGlyph::Check)
                line({p(check_geometry::ax, check_geometry::ay), p(check_geometry::bx, check_geometry::by),
                      p(check_geometry::cx, check_geometry::cy)});
            break;
#endif
        }
    };
    // White foreground detail is not representable by a monochrome mask.
    if (icon == ListGlyph::CircleCheck) {
        GlyphCanvas c(dc, cx, cy, s, color, background, 24, 2, nullptr, nullptr, nullptr, true);
        geometry(c);
    } else
        detail::cached_geometry(dc, cx, cy, s, {detail::IconFamily::List, static_cast<unsigned>(icon)}, color,
                                background, geometry);
}
}
