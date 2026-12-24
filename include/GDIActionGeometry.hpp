#pragma once
#include "GDICheckGeometry.hpp"
#include "detail/GDITechnicalGeometry.hpp"

// Shared 24-unit action paths. Keep the 2-unit rounded stroke and a clear optical margin.
namespace gdi_engine::action_geometry {
enum class ActionIcon : unsigned {
    Save = 1,
    Reset,
    Check,
    Battery,
    Stop,
    Cancel,
    Export,
    Import,
    Repeat,
    Gear,
    Info,
    Refresh,
    Trash
};

template <ActionIcon icon, class DrawContext> inline void action_glyph(DrawContext &c) {
    if constexpr (icon == ActionIcon::Save) {
        c.path({{3, 3}, {17, 3}, {21, 7}, {21, 21}, {3, 21}, {3, 3}});
        c.path({{7, 3}, {7, 10}, {16, 10}, {16, 3}});
        c.path({{7, 21}, {7, 14}, {17, 14}, {17, 21}});
    } else if constexpr (icon == ActionIcon::Reset) {
        c.curve(4, 9, {{6, 4}, {11, 2}, {16, 5}, {22, 8}, {22, 15}, {17, 19}, {13, 22}, {8, 21}, {5, 17}});
        c.path({{4, 3}, {4, 9}, {10, 9}});
    } else if constexpr (icon == ActionIcon::Check) {
        c.path({{check_geometry::ax, check_geometry::ay},
                {check_geometry::bx, check_geometry::by},
                {check_geometry::cx, check_geometry::cy}});
    } else if constexpr (icon == ActionIcon::Battery) {
        technical_geometry::battery_charge(c);
    } else if constexpr (icon == ActionIcon::Stop) {
        c.rounded(5, 5, 19, 19, 2);
    } else if constexpr (icon == ActionIcon::Cancel) {
        c.line(5, 5, 19, 19);
        c.line(5, 19, 19, 5);
    } else if constexpr (icon == ActionIcon::Export || icon == ActionIcon::Import) {
        c.path({{4, 3}, {15, 3}, {20, 8}, {20, 21}, {4, 21}, {4, 3}});
        c.path({{15, 3}, {15, 8}, {20, 8}});
        if constexpr (icon == ActionIcon::Export) {
            c.line(12, 18, 12, 10);
            c.path({{8, 14}, {12, 10}, {16, 14}});
        } else {
            c.line(12, 10, 12, 18);
            c.path({{8, 14}, {12, 18}, {16, 14}});
        }
    } else if constexpr (icon == ActionIcon::Repeat) {
        c.path({{3, 9}, {3, 6}, {20, 6}});
        c.path({{16, 2}, {20, 6}, {16, 10}});
        c.path({{21, 15}, {21, 18}, {4, 18}});
        c.path({{8, 14}, {4, 18}, {8, 22}});
    } else if constexpr (icon == ActionIcon::Gear) {
        c.circle(12, 12, 4);
        c.path({{10, 2},  {14, 2},  {15, 5},  {18, 6},  {21, 5},  {23, 9}, {20, 11}, {20, 13}, {23, 15},
                {21, 19}, {18, 18}, {15, 19}, {14, 22}, {10, 22}, {9, 19}, {6, 18},  {3, 19},  {1, 15},
                {4, 13},  {4, 11},  {1, 9},   {3, 5},   {6, 6},   {9, 5},  {10, 2}});
    } else if constexpr (icon == ActionIcon::Info) {
        c.circle(12, 12, 9);
        c.line(12, 11, 12, 17);
        c.line(12, 7, 12, 8);
    } else if constexpr (icon == ActionIcon::Refresh) {
        c.curve(20, 9, {{18, 4}, {13, 2}, {8, 4}, {3, 6}, {2, 11}, {4, 16}, {7, 22}, {16, 22}, {20, 16}});
        c.path({{14, 9}, {20, 9}, {20, 3}});
    } else if constexpr (icon == ActionIcon::Trash) {
        c.line(3, 6, 21, 6);
        c.path({{8, 6}, {8, 3}, {16, 3}, {16, 6}});
        c.path({{5, 6}, {6, 21}, {18, 21}, {19, 6}});
        c.line(10, 10, 10, 17);
        c.line(14, 10, 14, 17);
    }
}

template <class DrawContext> inline void action_glyph(DrawContext &c, ActionIcon icon) {
    switch (icon) {
    case ActionIcon::Save:
        action_glyph<ActionIcon::Save>(c);
        break;
    case ActionIcon::Reset:
        action_glyph<ActionIcon::Reset>(c);
        break;
    case ActionIcon::Check:
        action_glyph<ActionIcon::Check>(c);
        break;
    case ActionIcon::Battery:
        action_glyph<ActionIcon::Battery>(c);
        break;
    case ActionIcon::Stop:
        action_glyph<ActionIcon::Stop>(c);
        break;
    case ActionIcon::Cancel:
        action_glyph<ActionIcon::Cancel>(c);
        break;
    case ActionIcon::Export:
        action_glyph<ActionIcon::Export>(c);
        break;
    case ActionIcon::Import:
        action_glyph<ActionIcon::Import>(c);
        break;
    case ActionIcon::Repeat:
        action_glyph<ActionIcon::Repeat>(c);
        break;
    case ActionIcon::Gear:
        action_glyph<ActionIcon::Gear>(c);
        break;
    case ActionIcon::Info:
        action_glyph<ActionIcon::Info>(c);
        break;
    case ActionIcon::Refresh:
        action_glyph<ActionIcon::Refresh>(c);
        break;
    case ActionIcon::Trash:
        action_glyph<ActionIcon::Trash>(c);
        break;
    }
}
}
