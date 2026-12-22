#pragma once
#include <windows.h>
#include <string>
#include <cstring>
#include <cstddef>

namespace gdi_engine::detail {
inline constexpr std::size_t clipboard_text_limit = 1024u * 1024u;

// Clipboard owns the allocation only after SetClipboardData succeeds.
inline bool copy_clipboard_text(HWND owner, const std::wstring &text) noexcept {
    if (text.empty() || text.size() > clipboard_text_limit)
        return false;
    const std::size_t bytes = (text.size() + 1) * sizeof(wchar_t);
    HGLOBAL mem = GlobalAlloc(GMEM_MOVEABLE, bytes);
    if (!mem)
        return false;
    void *data = GlobalLock(mem);
    if (!data) {
        GlobalFree(mem);
        return false;
    }
    std::memcpy(data, text.c_str(), bytes);
    GlobalUnlock(mem);
    if (!OpenClipboard(owner)) {
        GlobalFree(mem);
        return false;
    }
    const bool ok = EmptyClipboard() && SetClipboardData(CF_UNICODETEXT, mem) != nullptr;
    CloseClipboard();
    if (!ok)
        GlobalFree(mem);
    return ok;
}

inline bool read_clipboard_text(HWND owner, std::wstring &output) noexcept {
    if (!OpenClipboard(owner))
        return false;
    bool ok = false;
    const auto mem = GetClipboardData(CF_UNICODETEXT);
    if (mem) {
        const auto bytes = GlobalSize(mem);
        if (bytes >= sizeof(wchar_t) && bytes <= (clipboard_text_limit + 1) * sizeof(wchar_t)) {
            const auto *data = static_cast<const wchar_t *>(GlobalLock(mem));
            if (data) {
                std::size_t n = 0, limit = bytes / sizeof(wchar_t);
                while (n < limit && data[n])
                    ++n;
                if (n < limit) {
                    try {
                        output.assign(data, n);
                        ok = true;
                    } catch (...) {}
                }
                GlobalUnlock(mem);
            }
        }
    }
    CloseClipboard();
    return ok;
}
}
