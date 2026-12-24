#pragma once
#include <windows.h>
#include <optional>
#include "GDIColorModel.hpp"

namespace gdi_engine {
// Modal, allocation only while open. resource_module must contain GDIColorPicker.rc.
std::optional<color_model::LedColor> choose_color(HWND owner, color_model::LedColor initial,
                                                  HINSTANCE resource_module = nullptr);
// Non-modal owned popup; optionally dock to either side of the top-level owner.
enum class ColorPickerDock { Floating, Left, Right };
using ColorPickerAccepted = void (*)(void *, color_model::LedColor);

class ColorPickerPanel final {
    void *state_{};

public:
    ColorPickerPanel() = default;

    ~ColorPickerPanel() {
        close();
    }

    ColorPickerPanel(const ColorPickerPanel &) = delete;
    ColorPickerPanel &operator=(const ColorPickerPanel &) = delete;
    bool open(HWND owner, color_model::LedColor initial, ColorPickerAccepted accepted, void *context,
              ColorPickerDock dock = ColorPickerDock::Left, bool header = false,
              HINSTANCE resource_module = nullptr);
    void close() noexcept;
    HWND hwnd() const noexcept;
    void reposition() noexcept;
    // Retarget the displayed color without destroying/repositioning the popup.
    // Discards unaccepted edits; keeps callback/context; does not accept a color.
    bool update_color(color_model::LedColor initial) noexcept;
};
}
