#pragma once
#include "GDIResources.hpp"
#include <shellapi.h>

namespace gdi_engine {
// Reusable Windows Shell icon. The Shell supplies the artwork; GDIEngine owns
// the returned HICON and scales it into the consumer's destination rectangle.
class ShellIcon final {
    IconOwner icon_;

public:
    ShellIcon() noexcept = default;
    ShellIcon(const ShellIcon &) = delete;
    ShellIcon &operator=(const ShellIcon &) = delete;
    ShellIcon(ShellIcon &&) noexcept = default;
    ShellIcon &operator=(ShellIcon &&) noexcept = default;

    // Resolve the icon associated with an existing file or executable.
    bool load_file(const wchar_t *path, bool large = false) noexcept {
        if (!path || !*path)
            return false;
        SHFILEINFOW info{};
        const UINT flags = SHGFI_ICON | (large ? SHGFI_LARGEICON : SHGFI_SMALLICON);
        if (!SHGetFileInfoW(path, 0, &info, sizeof(info), flags) || !info.hIcon)
            return false;
        icon_.reset(info.hIcon);
        return true;
    }

    // Resolve an extension's default icon without requiring a file to exist.
    // Pass a dotted extension such as L".exe" or L".txt".
    bool load_type(const wchar_t *extension, bool large = false) noexcept {
        if (!extension || !*extension)
            return false;
        SHFILEINFOW info{};
        const UINT flags = SHGFI_ICON | SHGFI_USEFILEATTRIBUTES |
                           (large ? SHGFI_LARGEICON : SHGFI_SMALLICON);
        if (!SHGetFileInfoW(extension, FILE_ATTRIBUTE_NORMAL, &info, sizeof(info), flags) || !info.hIcon)
            return false;
        icon_.reset(info.hIcon);
        return true;
    }

    HICON get() const noexcept {
        return icon_.get();
    }

    explicit operator bool() const noexcept {
        return static_cast<bool>(icon_);
    }

    bool draw(HDC dc, RECT bounds) const noexcept {
        return paint_native_icon(dc, bounds, icon_.get());
    }

    void reset() noexcept {
        icon_.reset();
    }
};
}
