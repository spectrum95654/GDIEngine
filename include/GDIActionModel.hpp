#pragma once
#include "GDILayout.hpp"
#include "GDIVisualMetrics.hpp"
#include "GDIActionGeometry.hpp"

namespace gdi_engine {
enum class Action { Accept, Cancel, Yes, No, Apply, Close, Save, Restore, Refresh, Import, Export, Delete };
enum class ActionRole { Primary, Secondary, Danger };
enum class ActionState { Normal, Hover, Pressed, Disabled };

struct ActionSpec {
    const wchar_t *label;
    action_geometry::ActionIcon icon;
    ActionRole role;
};

constexpr ActionSpec action_spec(Action action) noexcept {
    using I = action_geometry::ActionIcon;
    using R = ActionRole;
    switch (action) {
    case Action::Accept:
        return {L"Aceptar", I::Check, R::Primary};
    case Action::Cancel:
        return {L"Cancelar", I::Cancel, R::Secondary};
    case Action::Yes:
        return {L"Sí", I::Check, R::Primary};
    case Action::No:
        return {L"No", I::Cancel, R::Secondary};
    case Action::Apply:
        return {L"Aplicar", I::Check, R::Primary};
    case Action::Close:
        return {L"Cerrar", I::Cancel, R::Secondary};
    case Action::Save:
        return {L"Guardar", I::Save, R::Secondary};
    case Action::Restore:
        return {L"Restaurar", I::Reset, R::Secondary};
    case Action::Refresh:
        return {L"Actualizar", I::Refresh, R::Secondary};
    case Action::Import:
        return {L"Importar", I::Import, R::Secondary};
    case Action::Export:
        return {L"Exportar", I::Export, R::Secondary};
    case Action::Delete:
        return {L"Eliminar", I::Trash, R::Danger};
    }
    return {L"", I::Cancel, R::Secondary};
}

constexpr ActionState action_state(bool disabled, bool pressed, bool hover) noexcept {
    return disabled  ? ActionState::Disabled
           : pressed ? ActionState::Pressed
           : hover   ? ActionState::Hover
                     : ActionState::Normal;
}

struct ActionPalette {
    std::uint32_t paper, border, ink;
}; // 0xRRGGBB, independent of COLORREF

constexpr ActionPalette action_palette(bool dark, ActionRole role, ActionState state) noexcept {
    const bool hot = state == ActionState::Hover, down = state == ActionState::Pressed;
    const auto edge = dark ? 0x4B4B4Bu : 0xCCCCCCu, ink = dark ? 0xEEEEEEu : 0x252525u;
    if (state == ActionState::Disabled)
        return {dark ? 0x202020u : 0xEEEEEEu, dark ? 0x333333u : 0xDDDDDDu, dark ? 0x777777u : 0x999999u};
    if (role == ActionRole::Primary) {
        auto accent = dark ? 0x51A8EDu : 0x0078D7u;
        return {dark ? (down  ? 0x34536Eu
                        : hot ? 0x2C475Fu
                              : 0x243B50u)
                     : (down  ? 0xC7E2F8u
                        : hot ? 0xD5E9FAu
                              : 0xE1EFFCu),
                accent, ink};
    }
    if (role == ActionRole::Danger) {
        auto danger = dark ? 0xF08084u : 0xD13438u;
        return {dark ? (down  ? 0x653235u
                        : hot ? 0x50282Bu
                              : 0x252525u)
                     : (down  ? 0xF9C9CDu
                        : hot ? 0xFDE8EAu
                              : 0xFFFFFFu),
                hot || down ? danger : edge, danger};
    }
    return {dark ? (down  ? 0x454545u
                    : hot ? 0x353535u
                          : 0x252525u)
                 : (down  ? 0xDDDDDDu
                    : hot ? 0xEAEAEAu
                          : 0xFFFFFFu),
            edge, ink};
}

// Persistent selection is independent of the transient mouse press.
constexpr ActionPalette selected_action_palette(bool dark, ActionState state) noexcept {
    if (state == ActionState::Disabled)
        return action_palette(dark, ActionRole::Secondary, state);
    return {dark ? (state == ActionState::Pressed ? 0x234B68u
                    : state == ActionState::Hover ? 0x20445Fu
                                                  : 0x173B54u)
                 : (state == ActionState::Pressed ? 0xC7E2F8u
                    : state == ActionState::Hover ? 0xD5E9FAu
                                                  : 0xE1F0FCu),
            dark ? 0x60B8F4u : 0x0078D4u, dark ? 0x60B8F4u : 0x0078D4u};
}

inline constexpr int action_height = standard_visual_metrics.control_height, action_min_width = 100,
                     action_radius = standard_visual_metrics.button_radius,
                     action_icon_size = standard_visual_metrics.icon_size,
                     action_gap = standard_visual_metrics.gap, action_padding = 10, action_button_gap = 8,
                     action_font_size = standard_visual_metrics.text_size;

inline int action_width(int text_pixels, unsigned dpi) noexcept {
    auto width = static_cast<std::int64_t>(std::max(0, text_pixels)) + scale(action_icon_size, dpi) +
                 scale(action_gap, dpi) + 2LL * scale(action_padding, dpi);
    return std::max(scale(action_min_width, dpi), static_cast<int>(std::min<std::int64_t>(width, INT32_MAX)));
}

struct ActionContent {
    Box icon, label;
};

// Optional trailing indicator: reserve a separate region, never overlap the main content.
struct ActionTrailingLayout {
    Box content, indicator;
};

inline ActionTrailingLayout action_trailing_layout(Box bounds, unsigned dpi, int size = 16, int padding = 10,
                                                   int gap = 6) noexcept {
    ActionTrailingLayout out{bounds, {}};
    const int p = scale(std::clamp(padding, 0, 128), dpi), g = scale(std::clamp(gap, 0, 128), dpi);
    const int n =
        std::min({scale(std::clamp(size, 1, 128), dpi), std::max(0, bounds.height - 2 * scale(4, dpi)),
                  std::max(0, bounds.width - 2 * p - g)});
    if (n <= 0)
        return out;
    out.indicator = {bounds.x + bounds.width - p - n, bounds.y + (bounds.height - n) / 2, n, n};
    out.content.width = std::max(0, bounds.width - p - n - g);
    return out;
}
// Independent icon/text composition, usable without Win32.
enum class ActionIconPosition { Left, Right, Top, Bottom };
enum class ActionAlignment { Start, Center, End };

struct ActionLayout {
    int icon_size = action_icon_size, gap = action_gap, padding = action_padding, vertical_padding = 2,
        radius = action_radius;
    ActionIconPosition position = ActionIconPosition::Left;
    ActionAlignment alignment = ActionAlignment::Center;
};

inline Box action_preferred_size(int text_pixels, int text_height, unsigned dpi, ActionLayout style,
                                 bool show_icon, bool show_text) noexcept {
    const int px = scale(std::clamp(style.padding, 0, 128), dpi),
              py = scale(std::clamp(style.vertical_padding, 0, 128), dpi);
    const int n = show_icon ? scale(std::clamp(style.icon_size, 1, 128), dpi) : 0;
    const int tw = show_text ? std::clamp(text_pixels, 0, INT32_MAX / 4) : 0,
              th = tw ? std::clamp(text_height, 1, INT32_MAX / 4) : 0;
    const int gap = n && tw ? scale(std::clamp(style.gap, 0, 128), dpi) : 0;
    const bool vertical =
        style.position == ActionIconPosition::Top || style.position == ActionIconPosition::Bottom;
    return {0, 0, 2 * px + (vertical ? std::max(n, tw) : n + tw + gap),
            2 * py + (vertical ? n + th + gap : std::max(n, th))};
}

inline ActionContent action_content(Box b, int text_pixels, int text_height, unsigned dpi, ActionLayout style,
                                    bool show_icon, bool show_text) noexcept {
    ActionContent out{};
    const int px = scale(std::clamp(style.padding, 0, 128), dpi),
              py = scale(std::clamp(style.vertical_padding, 0, 128), dpi),
              gap = scale(std::clamp(style.gap, 0, 128), dpi);
    b.x += px;
    b.y += py;
    b.width = std::max(0, b.width - 2 * px);
    b.height = std::max(0, b.height - 2 * py);
    if (!b.width || !b.height)
        return out;
    bool vertical = style.position == ActionIconPosition::Top || style.position == ActionIconPosition::Bottom;
    int n = show_icon ? std::min({scale(std::clamp(style.icon_size, 1, 128), dpi), b.width, b.height}) : 0;
    int th = show_text && text_pixels > 0 ? std::clamp(text_height, 1, b.height) : 0;
    if (vertical && n && th)
        n = std::min(n, std::max(0, b.height - th - gap));
    if (!vertical && n && th && b.width <= n + gap)
        n = std::max(0, b.width - gap - 1);
    int tw = th ? std::min(text_pixels, std::max(0, b.width - (!vertical && n ? n + gap : 0))) : 0;
    if (!tw)
        th = 0;
    int totalw = vertical ? std::max(n, tw) : n + tw + (n && tw ? gap : 0),
        totalh = vertical ? n + th + (n && th ? gap : 0) : std::max(n, th);
    auto aligned = [&](int width) {
        return b.x + (style.alignment == ActionAlignment::Start ? 0
                      : style.alignment == ActionAlignment::End ? b.width - width
                                                                : (b.width - width) / 2);
    };
    int x = aligned(totalw), y = b.y + (b.height - totalh) / 2;
    if (vertical) {
        bool bottom = style.position == ActionIconPosition::Bottom;
        if (n)
            out.icon = {aligned(n), y + (bottom && th ? th + gap : 0), n, n};
        if (th)
            out.label = {aligned(tw), y + (!bottom && n ? n + gap : 0), tw, th};
    } else {
        bool right = style.position == ActionIconPosition::Right;
        if (n)
            out.icon = {x + (right && tw ? tw + gap : 0), b.y + (b.height - n) / 2, n, n};
        if (th)
            out.label = {x + (!right && n ? n + gap : 0), b.y + (b.height - th) / 2, tw, th};
    }
    return out;
}

}
