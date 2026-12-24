#include "studio.hpp"
#include "GDIStudioComponents.hpp"
#include "GDIDiagnostics.hpp"
#include "GDIResources.hpp"
#include <array>
#include <cwchar>
using namespace gdi_engine;

namespace studio {
namespace {
constexpr int group_base = 400, value_id = 450, measure_id = 451, reset_id = 452, demo_base = 2000;

struct Catalog {
    std::array<HWND, design_group_count> categories{};
    std::array<HWND, design_group_size> demos{};
    HWND value{}, measure{}, reset{};
    GdiOwner<HFONT> font;
    int group = design_group_count - 1, level = 65;
    std::wstring status = L"Prueba los controles reales. Las muestras gráficas usan datos de demostración.";
};

void fonts(HWND h, Catalog &s) {
    GdiOwner<HFONT> f(create_font(window_dpi(h)));
    if (!f)
        return;
    for (auto b : s.categories)
        if (b)
            SendMessageW(b, WM_SETFONT, reinterpret_cast<WPARAM>(f.get()), FALSE);
    for (auto b : s.demos)
        if (b)
            SendMessageW(b, WM_SETFONT, reinterpret_cast<WPARAM>(f.get()), FALSE);
    for (auto b : {s.value, s.measure, s.reset})
        if (b)
            SendMessageW(b, WM_SETFONT, reinterpret_cast<WPARAM>(f.get()), FALSE);
    s.font = std::move(f);
}

RECT tile(HWND h, int index) {
    RECT r{};
    GetClientRect(h, &r);
    auto d = window_dpi(h);
    int margin = scale(12, d), gap = scale(8, d), width = std::max(1, (int(r.right) - 2 * margin - gap) / 2),
        x = margin + (index % 2) * (width + gap), y = scale(208 + index / 2 * 166, d);
    return {x, y, x + width, y + scale(158, d)};
}

void layout(HWND h, Catalog &s) {
    auto d = window_dpi(h);
    auto p = [d](int v) { return scale(v, d); };
    RECT r{};
    GetClientRect(h, &r);
    int col = std::max(1, (int(r.right) - p(32)) / 3);
    LiveLayoutScope live;
    ChildLayoutBatch b(h);
    for (int i = 0; i < design_group_count; ++i)
        b.set(s.categories[i], p(12) + i % 3 * (col + p(4)), p(42 + i / 3 * 30), col, p(27));
    b.set(s.value, p(128), p(168), std::max(p(70), int(r.right) - p(420)), p(30));
    b.set(s.measure, std::max(p(208), int(r.right) - p(280)), p(168), p(154), p(30));
    b.set(s.reset, std::max(p(366), int(r.right) - p(122)), p(168), p(110), p(30));
    for (int i = 0; i < design_group_size; ++i) {
        auto c = s.demos[i];
        if (!c)
            continue;
        auto q = tile(h, i);
        int kind = s.group * design_group_size + i, ht = design_demo_height(kind);
        int available = int(q.bottom - q.top) - p(38);
        int height = std::min(p(ht), available);
        b.set(c, q.left + p(10), q.top + p(30) + std::max(0, (available - height) / 2),
              std::max(1, int(q.right - q.left) - p(20)), std::max(1, height));
    }
    b.commit();
    InvalidateRect(h, nullptr, FALSE);
}

bool show_group(HWND h, Catalog &s, int group) {
    if (group < 0 || group >= design_group_count)
        return false;
    // Create replacements before destroying old HWNDs, so an allocation failure leaves the prior gallery intact.
    if (group == s.group) {
        for (auto &c : s.demos) {
            if (c)
                DestroyWindow(c);
            c = nullptr;
        }
    }
    std::array<HWND, design_group_size> next{};
    for (int i = 0; i < design_group_size; ++i) {
        int k = group * design_group_size + i;
        if (k >= design_kind_count)
            break;
        next[i] = create_design_component(h, demo_base + k, k, design_kinds[k], s.level);
        if (!next[i]) {
            for (auto c : next)
                if (c)
                    DestroyWindow(c);
            return false;
        }
        ShowWindow(next[i], SW_HIDE);
        if (s.font)
            SendMessageW(next[i], WM_SETFONT, reinterpret_cast<WPARAM>(s.font.get()), FALSE);
    }
    for (auto c : s.demos)
        if (c)
            DestroyWindow(c);
    s.demos = next;
    s.group = group;
    for (int i = 0; i < design_group_count; ++i) {
        ActionPresentation a;
        a.show_icon = false;
        a.selected = i == group;
        set_action_presentation(s.categories[i], a);
    }
    layout(h, s);
    for (auto c : s.demos)
        if (c)
            ShowWindow(c, SW_SHOWNA);
    return true;
}

void report(HWND h, Catalog &s, std::wstring text) {
    s.status = std::move(text);
    RECT r{};
    GetClientRect(h, &r);
    r.top = scale(876, window_dpi(h));
    InvalidateRect(h, &r, FALSE);
}

void update_level(HWND h, Catalog &s) {
    s.level = slider_value(s.value);
    for (int i = 0; i < design_group_size; ++i) {
        auto c = s.demos[i];
        if (!c)
            continue;
        int k = s.group * design_group_size + i;
        set_design_demo_value(c, k, s.level);
    }
    RECT r{0, scale(164, window_dpi(h)), scale(125, window_dpi(h)), scale(202, window_dpi(h))};
    InvalidateRect(h, &r, FALSE);
}

LRESULT CALLBACK proc(HWND h, UINT m, WPARAM w, LPARAM l) {
    auto *s = reinterpret_cast<Catalog *>(GetWindowLongPtrW(h, GWLP_USERDATA));
    if (m == WM_NCCREATE) {
        s = static_cast<Catalog *>(reinterpret_cast<CREATESTRUCTW *>(l)->lpCreateParams);
        SetWindowLongPtrW(h, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(s));
    }
    if (!s)
        return DefWindowProcW(h, m, w, l);
    switch (m) {
    case WM_CREATE:
        for (int i = 0; i < design_group_count; ++i) {
            s->categories[i] = create_action_button(h, group_base + i, design_groups[i]);
            if (!s->categories[i])
                return -1;
        }
        s->value = create_slider(h, value_id, 0, 100, s->level);
        s->measure = create_action_button(h, measure_id, L"Medir repintados");
        s->reset = create_action_button(h, reset_id, L"Restablecer");
        if (!s->value || !s->measure || !s->reset)
            return -1;
        fonts(h, *s);
        return show_group(h, *s, s->group) ? 0 : -1;
    case WM_SIZE:
        layout(h, *s);
        return 0;
    case WM_DPICHANGED_AFTERPARENT:
        fonts(h, *s);
        layout(h, *s);
        return 0;
    case WM_HSCROLL:
        if (reinterpret_cast<HWND>(l) == s->value) {
            update_level(h, *s);
            return 0;
        } else if (l) {
            int id = GetDlgCtrlID(reinterpret_cast<HWND>(l));
            if (id >= demo_base && id < demo_base + design_kind_count) {
                report(h, *s, std::wstring(L"Evento: ") + design_kinds[id - demo_base] + L" · WM_HSCROLL");
                return 0;
            }
        }
        break;
    case WM_NOTIFY:
        if (l) {
            auto n = reinterpret_cast<NMHDR *>(l);
            if (n->idFrom >= demo_base && n->idFrom < demo_base + design_kind_count) {
                report(h, *s,
                       std::wstring(L"Evento: ") + design_kinds[n->idFrom - demo_base] + L" · WM_NOTIFY");
                return 0;
            }
        }
        break;
    case WM_COMMAND: {
        const int id = LOWORD(w), code = HIWORD(w);
        if (code == BN_CLICKED && id >= group_base && id < group_base + design_group_count) {
            if (id - group_base != s->group && !show_group(h, *s, id - group_base))
                report(h, *s, L"No se pudo crear la categoría.");
            return 0;
        }
        if (code == BN_CLICKED && id == reset_id) {
            s->level = 65;
            set_slider(s->value, s->level);
            if (!show_group(h, *s, s->group))
                report(h, *s, L"No se pudo restablecer.");
            else
                report(h, *s, L"Muestras restablecidas.");
            return 0;
        }
        if (code == BN_CLICKED && id == measure_id) {
            auto before = resource_snapshot();
            PaintMeasurement timer;
            for (int n = 0; n < 20; ++n)
                for (auto c : s->demos)
                    if (c)
                        RedrawWindow(c, nullptr, nullptr,
                                     RDW_INVALIDATE | RDW_ALLCHILDREN | RDW_UPDATENOW | RDW_NOERASE);
            GdiFlush();
            double ms = timer.elapsed_ms();
            auto after = resource_snapshot();
            wchar_t b[250]{};
            swprintf_s(b, 250, L"20 ciclos del grupo: %.3f ms/ciclo · GDI %lu → %lu · USER %lu → %lu",
                       ms / 20., before.gdi, after.gdi, before.user, after.user);
            report(h, *s, b);
            return 0;
        }
        if (id >= demo_base && id < demo_base + design_kind_count) {
            report(h, *s,
                   std::wstring(L"Evento: ") + design_kinds[id - demo_base] + L" · WM_COMMAND " +
                       std::to_wstring(code));
            return 0;
        }
        break;
    }
    case WM_CTLCOLORSTATIC: {
        auto dc = reinterpret_cast<HDC>(w);
        auto t = theme_for_window(h);
        SetTextColor(dc, t.text);
        SetBkColor(dc, t.surface);
        SetDCBrushColor(dc, t.surface);
        return reinterpret_cast<LRESULT>(GetStockObject(DC_BRUSH));
    }
    case WM_ERASEBKGND:
        return 1;
    case WM_PAINT: {
        PaintScope p(h);
        paint_frame(h, p.dc(), [&](HDC dc) {
            RECT r{};
            GetClientRect(h, &r);
            auto d = window_dpi(h);
            auto t = theme_for_window(h);
            auto q = [d](int v) { return scale(v, d); };
            fill(dc, r, t.background);
            DrawContext c(dc, d, t);
            auto text = [&](int x, int y, int width, const wchar_t *a, COLORREF color) {
                c.text({q(x), q(y), q(x) + width, q(y + 24)}, a, s->font.get(), color);
            };
            text(12, 4, int(r.right) - q(24), L"Catálogo completo · controles reales de GDIEngine", t.text);
            text(12, 22, int(r.right) - q(24),
                 L"70 componentes · 10 categorías · selecciona una categoría para probarla", t.muted);
            auto v = L"Muestra: " + std::to_wstring(s->level) + L" %";
            text(12, 171, q(110), v.c_str(), t.text);
            for (int i = 0; i < design_group_size; ++i) {
                int k = s->group * design_group_size + i;
                if (k >= design_kind_count)
                    break;
                auto b = tile(h, i);
                paint_rounded_frame(dc, b, q(6), t.background, t.surface, t.border);
                c.text({b.left + q(10), b.top + q(3), b.right - q(10), b.top + q(26)}, design_kinds[k],
                       s->font.get(), t.text);
            }
            c.text({q(12), q(876), r.right - q(12), q(912)}, s->status.c_str(), s->font.get(), t.muted,
                   DT_WORDBREAK | DT_NOPREFIX);
        });
        return 0;
    }
    default:
        if (m == gdi_engine_theme_changed()) {
            InvalidateRect(h, nullptr, FALSE);
            return 0;
        }
        break;
    }
    return DefWindowProcW(h, m, w, l);
}
}

PagePtr catalog(HWND parent) {
    return make_page<Catalog>(parent, L"GDI.Studio.Catalog", proc, L"Catálogo completo");
}

bool smoke_catalog(HWND h) {
    for (int group = 0; group < design_group_count; ++group) {
        SendMessageW(h, WM_COMMAND, MAKEWPARAM(group_base + group, BN_CLICKED), 0);
        for (int i = 0; i < design_group_size; ++i) {
            int k = group * design_group_size + i;
            if (k < design_kind_count && !GetDlgItem(h, demo_base + k))
                return false;
        }
        RedrawWindow(h, nullptr, nullptr, RDW_INVALIDATE | RDW_ALLCHILDREN | RDW_UPDATENOW);
    }
    return true;
}
}
