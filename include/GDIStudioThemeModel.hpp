#pragma once
#include <array>
#include <cstdint>
#include <sstream>
#include <iomanip>
#include <locale>
#include <string>

namespace gdi_engine {
using StudioPalette = std::array<std::uint32_t, 8>;

inline std::wstring save_studio_palette(const StudioPalette &colors) {
    std::wostringstream out;
    out.imbue(std::locale::classic());
    out << L"GDI-THEME 1\n" << std::hex << std::setfill(L'0');
    for (auto color : colors)
        out << std::setw(6) << color << L'\n';
    return out.str();
}

inline bool load_studio_palette(const std::wstring &text, StudioPalette &result) {
    if (text.size() > 256)
        return false;
    std::wistringstream in(text);
    in.imbue(std::locale::classic());
    std::wstring magic, token;
    int version = 0;
    if (!(in >> magic >> version) || magic != L"GDI-THEME" || version != 1)
        return false;
    StudioPalette parsed{};
    for (auto &color : parsed) {
        if (!(in >> token) || token.size() != 6)
            return false;
        for (wchar_t ch : token) {
            unsigned v;
            if (ch >= L'0' && ch <= L'9')
                v = ch - L'0';
            else if (ch >= L'a' && ch <= L'f')
                v = ch - L'a' + 10;
            else if (ch >= L'A' && ch <= L'F')
                v = ch - L'A' + 10;
            else
                return false;
            color = (color << 4) | v;
        }
    }
    if (in >> token)
        return false;
    result = parsed;
    return true;
}
}
