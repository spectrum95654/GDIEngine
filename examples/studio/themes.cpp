#include "studio.hpp"
#include "GDIAction.hpp"
#include "GDIColorPicker.hpp"
#include "GDIControls.hpp"
#include "GDIWidgets.hpp"
#include "GDIStudioThemeModel.hpp"
#include "detail/GDIClipboard.hpp"
#include <commdlg.h>
#include <filesystem>
#include <fstream>
using namespace gdi_engine;

namespace studio {
namespace {
constexpr COLORREF Theme::*members[] = {&Theme::background, &Theme::surface, &Theme::border,
                                        &Theme::text,       &Theme::muted,   &Theme::accent,
                                        &Theme::selected,   &Theme::disabled};
constexpr const wchar_t *names[] = {L"Fondo",  L"Superficie", L"Borde",        L"Texto", L"Texto secundario",
                                    L"Acento", L"Selección",  L"Deshabilitado"};
constexpr const wchar_t *keys[] = {L"background", L"surface", L"border",   L"text",
                                   L"muted",      L"accent",  L"selected", L"disabled"};

struct Editor {
    std::array<HWND, 8> colors{};
    std::array<HWND, 6> actions{};
    HWND slider{}, progress{}, toggle{}, sample{};
    GdiOwner<HFONT> font;
    Theme palette{};
    std::wstring status = L"Selecciona un color. El cambio se aplica a todo Studio.";
};

void refresh(HWND h, Editor &s) {
    for (int i = 0; i < 8; ++i) {
        auto color = s.palette.*members[i];
        wchar_t b[96]{};
        swprintf_s(b, 96, L"%ls · #%02X%02X%02X", names[i], unsigned(GetRValue(color)),
                   unsigned(GetGValue(color)), unsigned(GetBValue(color)));
        SetWindowTextW(s.colors[i], b);
        ActionPresentation a;
        a.show_icon = false;
        a.sample_color = color;
        a.color_style = ColorButtonStyle::Sample;
        set_action_presentation(s.colors[i], a);
    }
    InvalidateRect(h, nullptr, FALSE);
}

void apply(HWND h, Editor &s, Theme t) {
    if (set_window_palette(h, t)) {
        s.palette = t;
        s.status = L"Paleta aplicada a Studio.";
    } else
        s.status = L"No se pudo aplicar la paleta.";
    refresh(h, s);
}

void layout(HWND h, Editor &s) {
    auto d = window_dpi(h);
    auto p = [d](int v) { return scale(v, d); };
    RECT r{};
    GetClientRect(h, &r);
    int w = std::max(p(320), int(r.right) - p(24)), col = (w - p(8)) / 2, small = (w - p(8)) / 3;
    ChildLayoutBatch b(h);
    for (int i = 0; i < 8; ++i)
        b.set(s.colors[i], p(12) + (i % 2) * (col + p(8)), p(38 + i / 2 * 38), col, p(32));
    for (int i = 0; i < 6; ++i)
        b.set(s.actions[i], p(12) + i % 3 * (small + p(4)), p(198 + i / 3 * 36), small, p(30));
    b.set(s.sample, p(22), p(318), col - p(20), p(32));
    b.set(s.toggle, p(22) + col, p(318), col - p(20), p(32));
    b.set(s.slider, p(22), p(358), col - p(20), p(32));
    b.set(s.progress, p(22) + col, p(358), col - p(20), p(32));
    b.commit();
    InvalidateRect(h, nullptr, FALSE);
}

void fonts(HWND h, Editor &s) {
    GdiOwner<HFONT> f(create_font(window_dpi(h)));
    if (!f)
        return;
    for (auto c : s.colors)
        if (c)
            SendMessageW(c, WM_SETFONT, reinterpret_cast<WPARAM>(f.get()), FALSE);
    for (auto c : s.actions)
        if (c)
            SendMessageW(c, WM_SETFONT, reinterpret_cast<WPARAM>(f.get()), FALSE);
    for (auto c : {s.sample, s.slider, s.progress, s.toggle})
        if (c)
            SendMessageW(c, WM_SETFONT, reinterpret_cast<WPARAM>(f.get()), FALSE);
    s.font = std::move(f);
}

StudioPalette extract(const Theme &t) {
    StudioPalette a{};
    for (int i = 0; i < 8; ++i) {
        auto c = t.*members[i];
        a[i] = (unsigned(GetRValue(c)) << 16) | (unsigned(GetGValue(c)) << 8) | unsigned(GetBValue(c));
    }
    return a;
}

std::wstring file(HWND h, bool save) {
    wchar_t path[32768]{};
    OPENFILENAMEW f{};
    f.lStructSize = sizeof(f);
    f.hwndOwner = h;
    f.lpstrFile = path;
    f.nMaxFile = static_cast<DWORD>(std::size(path));
    f.lpstrFilter = L"Paleta GDI (*.gditheme)\0*.gditheme\0\0";
    f.lpstrDefExt = L"gditheme";
    f.Flags =
        OFN_EXPLORER | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR | (save ? OFN_OVERWRITEPROMPT : OFN_FILEMUSTEXIST);
    return (save ? GetSaveFileNameW(&f) : GetOpenFileNameW(&f)) ? path : L"";
}

void file_action(HWND h, Editor &s, bool save) {
    try {
        auto path = file(h, save);
        if (path.empty())
            return;
        if (save) {
            auto text = save_studio_palette(extract(s.palette));
            std::ofstream out(std::filesystem::path(path), std::ios::binary | std::ios::trunc);
            for (auto c : text)
                out.put(char(c));
            out.close();
            s.status = out ? L"Paleta guardada." : L"No se pudo guardar.";
        } else {
            std::ifstream in(std::filesystem::path(path), std::ios::binary | std::ios::ate);
            auto n = in.tellg();
            if (!in || n < 0 || n > 256) {
                s.status = L"Archivo de paleta inválido.";
            } else {
                std::string bytes(static_cast<size_t>(n), '\0');
                in.seekg(0);
                in.read(bytes.data(), static_cast<std::streamsize>(bytes.size()));
                StudioPalette a{};
                if (!in || !load_studio_palette(std::wstring(bytes.begin(), bytes.end()), a))
                    s.status = L"Formato de paleta inválido.";
                else {
                    auto t = s.palette;
                    for (int i = 0; i < 8; ++i)
                        t.*members[i] = RGB((a[i] >> 16) & 255, (a[i] >> 8) & 255, a[i] & 255);
                    apply(h, s, t);
                }
            }
        }
    } catch (...) {
        s.status = L"Error de acceso al archivo.";
    }
    InvalidateRect(h, nullptr, FALSE);
}

LRESULT CALLBACK proc(HWND h, UINT m, WPARAM w, LPARAM l) {
    auto *s = reinterpret_cast<Editor *>(GetWindowLongPtrW(h, GWLP_USERDATA));
    if (m == WM_NCCREATE) {
        s = static_cast<Editor *>(reinterpret_cast<CREATESTRUCTW *>(l)->lpCreateParams);
        SetWindowLongPtrW(h, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(s));
    }
    if (!s)
        return DefWindowProcW(h, m, w, l);
    switch (m) {
    case WM_CREATE: {
        s->palette = theme_for_window(h);
        for (int i = 0; i < 8; ++i) {
            s->colors[i] = create_action_button(h, 300 + i, names[i]);
            if (!s->colors[i])
                return -1;
        }
        const wchar_t *labels[] = {L"Base clara",     L"Base oscura",  L"Quitar paleta",
                                   L"Guardar paleta", L"Abrir paleta", L"Copiar C++"};
        for (int i = 0; i < 6; ++i) {
            s->actions[i] = create_action_button(h, 320 + i, labels[i]);
            if (!s->actions[i])
                return -1;
        }
        s->sample = create_action_button(h, 340, L"Botón de muestra",
                                         {Action::Accept, ActionRole::Primary, true, true});
        s->slider = create_slider(h, 341, 0, 100, 65);
        s->progress = create_progress(h, 342, 0, 100, 65);
        s->toggle = create_toggle(h, 343, L"Activado", true);
        if (!s->sample || !s->slider || !s->progress || !s->toggle)
            return -1;
        fonts(h, *s);
        refresh(h, *s);
        layout(h, *s);
        return 0;
    }
    case WM_SIZE:
        layout(h, *s);
        return 0;
    case WM_DPICHANGED_AFTERPARENT:
        fonts(h, *s);
        layout(h, *s);
        return 0;
    case WM_HSCROLL:
        if (reinterpret_cast<HWND>(l) == s->slider) {
            SendMessageW(s->progress, PBM_SETPOS, slider_value(s->slider), 0);
            return 0;
        }
        break;
    case WM_COMMAND:
        if (HIWORD(w) == BN_CLICKED) {
            int id = LOWORD(w);
            if (id >= 300 && id < 308) {
                auto t = s->palette;
                auto c = t.*members[id - 300];
                auto next = choose_color(h, {GetRValue(c), GetGValue(c), GetBValue(c)});
                if (next) {
                    t.*members[id - 300] = RGB(next->r, next->g, next->b);
                    apply(h, *s, t);
                }
                return 0;
            }
            if (id == 320 || id == 321) {
                set_window_theme(h, id == 321);
                apply(h, *s, window_theme(id == 321));
                return 0;
            }
            if (id == 322) {
                clear_window_palette(h);
                s->palette = theme_for_window(h);
                s->status = L"Paleta predeterminada restaurada.";
                refresh(h, *s);
                return 0;
            }
            if (id == 323 || id == 324) {
                file_action(h, *s, id == 323);
                return 0;
            }
            if (id == 325) {
                std::wstring code = L"auto palette = gdi_engine::window_theme(false);\r\n";
                for (int i = 0; i < 8; ++i) {
                    auto c = s->palette.*members[i];
                    code += L"palette." + std::wstring(keys[i]) + L" = RGB(" + std::to_wstring(GetRValue(c)) +
                            L", " + std::to_wstring(GetGValue(c)) + L", " + std::to_wstring(GetBValue(c)) +
                            L");\r\n";
                }
                code += L"gdi_engine::set_window_palette(hwnd, palette);\r\n";
                s->status =
                    detail::copy_clipboard_text(h, code) ? L"Código C++ copiado." : L"No se pudo copiar.";
                InvalidateRect(h, nullptr, FALSE);
                return 0;
            }
        }
        break;
    case WM_ERASEBKGND:
        return 1;
    case WM_PAINT: {
        PaintScope p(h);
        paint_frame(h, p.dc(), [&](HDC dc) {
            RECT r{};
            GetClientRect(h, &r);
            auto t = theme_for_window(h);
            auto d = window_dpi(h);
            auto q = [d](int n) { return scale(n, d); };
            fill(dc, r, t.background);
            DrawContext c(dc, d, t);
            c.text({q(12), 0, r.right - q(12), q(34)}, L"Editor de temas · ocho colores semánticos",
                   s->font.get(), t.text);
            paint_rounded_frame(dc, {q(12), q(280), r.right - q(12), q(405)}, q(6), t.background, t.surface,
                                t.border);
            c.text({q(22), q(286), r.right - q(22), q(314)}, L"Vista previa real", s->font.get(), t.text);
            c.text({q(12), q(410), r.right - q(12), q(450)}, s->status.c_str(), s->font.get(), t.muted,
                   DT_WORDBREAK | DT_NOPREFIX);
        });
        return 0;
    }
    default:
        if (m == gdi_engine_theme_changed()) {
            s->palette = theme_for_window(h);
            refresh(h, *s);
            return 0;
        }
        break;
    }
    return DefWindowProcW(h, m, w, l);
}
}

PagePtr themes(HWND p) {
    return make_page<Editor>(p, L"GDI.Studio.Themes", proc, L"Editor de temas");
}
}
