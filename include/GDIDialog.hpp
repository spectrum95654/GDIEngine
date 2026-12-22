#pragma once
#include "GDITheme.hpp"
#include "GDIActionModel.hpp"

namespace gdi_engine {
enum class DialogKind { Information, Confirmation, Error };
enum class DialogResult { Accepted, Cancelled, Failed };

struct DialogConfig {
    const wchar_t *title = L"Información";
    const wchar_t *subtitle = L"";
    const wchar_t *message = L"";
    DialogKind kind = DialogKind::Information;
    const wchar_t *accept = nullptr; // null: action_spec(accept_action).label
    const wchar_t *cancel = nullptr; // null: action_spec(cancel_action).label
    HICON icon = nullptr;            // borrowed
    Action accept_action = Action::Accept;
    Action cancel_action = Action::Cancel;
};

// Native modal loop, GDI content, custom header and scrollbar. UI thread only.
// Owner must be a valid window on that thread; strings borrowed until return.
DialogResult show_dialog(HWND owner, const DialogConfig &config) noexcept;
// Startup/shutdown errors without an application window. Creates and destroys a hidden
// temporary owner on the cursor monitor; same native modal implementation and theme.
// UI thread only. No change to show_dialog(nullptr, ...) failure contract.
DialogResult show_standalone_dialog(const DialogConfig &config, bool dark = system_prefers_dark()) noexcept;
}
