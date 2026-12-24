#pragma once
#include "GDIInput.hpp"
#include "GDITagModel.hpp"
#include "GDIControls.hpp"
#include "GDIAction.hpp"

namespace gdi_engine {
// Optional compound controls: owned by parent HWND, no workers or timers.
inline constexpr unsigned GDI_ENGINE_TAGS_CHANGED = 0x7104;
HWND create_tag_input(HWND parent, int id) noexcept;
bool tag_input_add(HWND, const wchar_t *) noexcept;
bool tag_input_remove(HWND, std::size_t) noexcept;
bool tag_input_values(HWND, std::vector<std::wstring> &) noexcept;

// An EDIT with an adjacent GDI eye button. Parent receives EN_CHANGE from field.
struct PasswordField {
    HWND edit = nullptr, button = nullptr;
};

PasswordField create_password_field(HWND parent, int edit_id, int button_id,
                                    const wchar_t *text = L"") noexcept;
// Host calls on the eye button's BN_CLICKED; field remains an ordinary EDIT.
bool toggle_password_field(PasswordField) noexcept;
void place_password_field(PasswordField, RECT) noexcept;

struct CommandEntry {
    unsigned id;
    const wchar_t *text;
};

// Synchronous searchable popup. Return 0 on cancel. No hooks or registration.
unsigned show_command_palette(HWND anchor, const CommandEntry *, int count) noexcept;
}

namespace gdi_engine {
struct SliderRowControls {
    HWND slider = nullptr, action = nullptr;
};

// Creates children in the existing parent; no container HWND, worker or timer.
// action_id=0 omits the action. Host owns commands (WM_HSCROLL / BN_CLICKED).
SliderRowControls create_slider_row(HWND parent, int slider_id, int low, int high, int value,
                                    int action_id = 0, const wchar_t *action_text = L"",
                                    ActionPresentation action = {}) noexcept;
bool layout_slider_row(HWND parent, SliderRowControls row, const SliderRowLayout &layout) noexcept;
// Borrowed icon/strings; fallback glyph is optional. Existing HWNDs draw controls.
void paint_slider_row(HDC, const SliderRowLayout &, unsigned, const Theme &, HFONT, const wchar_t *label,
                      const wchar_t *value, HICON icon = nullptr, Glyph fallback = Glyph::Count,
                      bool muted = false) noexcept;

// Generic credits popup; strings/icon borrowed until return; no app-specific text.
struct AboutLine {
    const wchar_t *text = nullptr;
    int size = 12;
    enum class Tone { Normal, Muted, Accent } tone = Tone::Normal;
};

struct AboutConfig {
    const wchar_t *title = L"Acerca de";
    const AboutLine *lines = nullptr;
    int count = 0;
    int width = 373;
    HICON icon = nullptr;
    ActionIconPainter emblem = nullptr;
};

bool show_about_popup(HWND anchor, const AboutConfig &) noexcept;
}
