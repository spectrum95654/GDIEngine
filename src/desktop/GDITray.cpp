// Event-driven Explorer recovery derived from EliteHotkeys v0.2.40 Tray.cpp.
#include "GDITray.hpp"

namespace gdi_engine {
bool TrayIcon::add(HWND w, UINT id, UINT callback, HICON icon, const wchar_t *tip) noexcept {
    if (!w || !icon || !tip || callback < WM_USER)
        return false;
    remove();
    data_ = {};
    data_.cbSize = sizeof(data_);
    data_.hWnd = w;
    data_.uID = id;
    data_.uFlags = NIF_ICON | NIF_MESSAGE | NIF_TIP;
    data_.uCallbackMessage = callback;
    data_.hIcon = icon;
    lstrcpynW(data_.szTip, tip, ARRAYSIZE(data_.szTip));
    restart_message_ = RegisterWindowMessageW(L"TaskbarCreated");
    configured_ = true;
    // A failed initial add (Explorer not ready) may recover on TaskbarCreated.
    return Shell_NotifyIconW(NIM_ADD, &data_) != FALSE;
}

bool TrayIcon::handle_message(UINT m) noexcept {
    if (!configured_ || !restart_message_ || m != restart_message_)
        return false;
    Shell_NotifyIconW(NIM_ADD, &data_);
    return true;
}

bool TrayIcon::notify(const wchar_t *title, const wchar_t *text, DWORD flags) noexcept {
    if (!configured_ || !title || !text)
        return false;
    NOTIFYICONDATAW n{};
    n.cbSize = sizeof(n);
    n.hWnd = data_.hWnd;
    n.uID = data_.uID;
    n.uFlags = NIF_INFO;
    n.dwInfoFlags = flags;
    lstrcpynW(n.szInfoTitle, title, ARRAYSIZE(n.szInfoTitle));
    lstrcpynW(n.szInfo, text, ARRAYSIZE(n.szInfo));
    return Shell_NotifyIconW(NIM_MODIFY, &n) != FALSE;
}

void TrayIcon::remove() noexcept {
    if (configured_)
        Shell_NotifyIconW(NIM_DELETE, &data_);
    configured_ = false;
    restart_message_ = 0;
    data_ = {};
}
}
