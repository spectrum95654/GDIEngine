#pragma once
#include <windows.h>

namespace gdi_engine {
// Optional accessibility module. Native controls retain their platform providers.
// Host must initialise COM on the calling UI thread. Name/description are copied
// by Windows; call clear when no longer needed (automatic on HWND destruction).
bool set_accessible_metadata(HWND, const wchar_t *name, const wchar_t *description = nullptr) noexcept;
void clear_accessible_metadata(HWND) noexcept;
// Notify native accessibility clients after a custom value/state change.
void accessible_value_changed(HWND) noexcept;
}

namespace gdi_engine {
// Optional UI Automation Value pattern for custom single-selection controls.
// Copies labels and name; callbacks execute synchronously on the HWND's UI
// thread. Setter must be silent; adapter emits the requested WM_COMMAND once.
struct AccessibleChoiceAdapter {
    const wchar_t *name = nullptr;
    const wchar_t *const *labels = nullptr;
    int count = 0;
    int (*get)(HWND) noexcept = nullptr;
    bool (*set)(HWND, int) noexcept = nullptr;
    unsigned change_code = 0;
};

bool attach_accessible_choice(HWND, const AccessibleChoiceAdapter &) noexcept;
void detach_accessible_choice(HWND) noexcept;
}
