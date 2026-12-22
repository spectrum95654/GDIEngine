#pragma once
#include <windows.h>
#include <shellapi.h>

namespace gdi_engine {
// Optional host-owned notification icon. Host forwards TaskbarCreated; no polling.
// The HICON is borrowed and must outlive this object (including Explorer recovery).
class TrayIcon final {
    NOTIFYICONDATAW data_{};
    UINT restart_message_{};
    bool configured_{};

public:
    TrayIcon() = default;

    ~TrayIcon() {
        remove();
    }

    TrayIcon(const TrayIcon &) = delete;
    TrayIcon &operator=(const TrayIcon &) = delete;
    bool add(HWND owner, UINT id, UINT callback, HICON icon, const wchar_t *tip) noexcept;
    bool handle_message(UINT message) noexcept;
    bool notify(const wchar_t *title, const wchar_t *text, DWORD flags = NIIF_INFO) noexcept;
    void remove() noexcept;
};
}
