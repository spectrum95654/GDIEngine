// Adapted from AJ159APEXControl Settings.cpp: labels are not protocol values.
#include "GDIDesktop.hpp"
#include <limits>

namespace gdi_engine {
bool add_option(HWND combo, const wchar_t *label, std::uint32_t value) noexcept {
    if (!combo || !label)
        return false;
    const auto i = SendMessageW(combo, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(label));
    if (i < 0)
        return false;
    if (SendMessageW(combo, CB_SETITEMDATA, i, static_cast<LPARAM>(value)) == CB_ERR) {
        SendMessageW(combo, CB_DELETESTRING, i, 0);
        return false;
    }
    return true;
}

bool select_option(HWND combo, std::uint32_t value) noexcept {
    if (!combo)
        return false;
    const auto count = SendMessageW(combo, CB_GETCOUNT, 0, 0);
    for (LRESULT i = 0; i < count; ++i)
        if (SendMessageW(combo, CB_GETITEMDATA, i, 0) == static_cast<LRESULT>(value))
            return SendMessageW(combo, CB_SETCURSEL, i, 0) != CB_ERR;
    SendMessageW(combo, CB_SETCURSEL, static_cast<WPARAM>(-1), 0);
    return false;
}

bool selected_option(HWND combo, std::uint32_t &value) noexcept {
    if (!combo)
        return false;
    auto i = SendMessageW(combo, CB_GETCURSEL, 0, 0);
    if (i == CB_ERR)
        return false;
    auto n = SendMessageW(combo, CB_GETITEMDATA, i, 0);
    if (n < 0 || static_cast<std::uint64_t>(n) > UINT32_MAX)
        return false;
    value = static_cast<std::uint32_t>(n);
    return true;
}
}
