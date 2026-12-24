#include "studio.hpp"
#include "GDIWidgets.hpp"
#include "GDIControls.hpp"
#include "GDIAction.hpp"
#include <array>
using namespace gdi_engine;

namespace {
constexpr int slider_id = 1, neutral_id = 2, mode_id = 3, status_id = 4, enabled_id = 5, loading_id = 6,
              loading_first = 200, first = 100;
constexpr const wchar_t *labels[] = {
    L"Ultrafina",           L"Compacta",           L"Estándar",        L"Gruesa",
    L"Porcentaje interno",  L"Porcentaje externo", L"Segmentada",      L"Vertical",
    L"Circular fina",       L"Circular estándar",  L"Circular gruesa", L"Sin porcentaje",
    L"Circular segmentada", L"Semicircular"};
constexpr int count = sizeof(labels) / sizeof(labels[0]);

struct State {
    GdiOwner<HFONT> font;
    bool indeterminate = false, loading = false;
    int status = 0, last_progress = 65;
};

unsigned dpi(HWND h) {
    auto d = GetDpiForWindow(h);
    return d ? d : 96;
}

RECT box(HWND h, int x, int y, int w, int ht) {
    auto d = dpi(h);
    return {scale(x, d), scale(y, d), scale(x + w, d), scale(y + ht, d)};
}

void at(HWND h, int id, int x, int y, int w, int ht) {
    auto r = box(h, x, y, w, ht);
    place(GetDlgItem(h, id), r.left, r.top, r.right - r.left, r.bottom - r.top);
}

ProgressOptions options(int i, const State &s) {
    ProgressOptions o;
    o.mode = s.indeterminate ? ProgressMode::Indeterminate : ProgressMode::Determinate;
    const ProgressStatus kinds[] = {ProgressStatus::Normal, ProgressStatus::Success, ProgressStatus::Warning,
                                    ProgressStatus::Error, ProgressStatus::Paused};
    o.status = kinds[s.status];
    o.label = ProgressLabel::Hidden;
    if (i < 7) {
        const int th[] = {3, 6, 10, 17, 23, 10, 10};
        o.thickness = th[i];
        if (i == 4)
            o.label = ProgressLabel::Inside;
        if (i == 5)
            o.label = ProgressLabel::Outside;
        if (i == 6)
            o.segments = 20;
    } else if (i == 7) {
        o.shape = ProgressShape::Vertical;
        o.thickness = 16;
        o.label = ProgressLabel::Outside;
    } else {
        o.shape = i == 13 ? ProgressShape::Semicircle : ProgressShape::Ring;
        o.thickness = i == 8 ? 3 : i == 10 ? 10 : 6;
        if (i != 11)
            o.label = ProgressLabel::Inside;
        if (i == 12)
            o.segments = 24;
    }
    return o;
}

const wchar_t *loading_labels[] = {L"Circular",   L"Arco",       L"Puntos",
                                   L"Segmentado", L"Doble arco", L"Pulsación"};

ActionPresentation loading_presentation(int i, bool active) {
    ActionPresentation a;
    a.custom_glyph = Glyph::Refresh;
    a.show_icon = true;
    a.show_text = true;
    a.layout.icon_size = 20;
    a.loading = active;
    a.loading_style.shape = static_cast<LoadingShape>(i);
    return a;
}

void layout(HWND h) {
    at(h, loading_id, 12, 642, 210, 32);
    for (int i = 0; i < 6; ++i)
        at(h, loading_first + i, 12 + (i % 3) * 220, 684 + (i / 3) * 42, 210, 34);
    at(h, slider_id, 12, 8, 350, 32);
    at(h, neutral_id, 374, 8, 180, 32);
    at(h, mode_id, 12, 50, 210, 32);
    at(h, status_id, 230, 50, 240, 32);
    at(h, enabled_id, 478, 50, 180, 32);
    for (int i = 0; i < 7; ++i)
        at(h, first + i, 170, 92 + 38 * i, 392, 30);
    at(h, first + 7, 575, 92, 85, 258);
    for (int i = 8; i < count; ++i)
        at(h, first + i, 16 + (i - 8) % 3 * 220, 380 + (i - 8) / 3 * 128, 200, 98);
}

void fonts(HWND h, State &s) {
    GdiOwner<HFONT> f(create_font(dpi(h), standard_visual_metrics.text_size, default_font_face));
    if (!f)
        return;
    EnumChildWindows(
        h,
        [](HWND w, LPARAM f) -> BOOL {
            SendMessageW(w, WM_SETFONT, f, FALSE);
            return TRUE;
        },
        reinterpret_cast<LPARAM>(f.get()));
    s.font = std::move(f);
}

void apply(HWND h, State &s) {
    const bool enabled = toggle_value(GetDlgItem(h, enabled_id));
    for (int i = 0; i < count; ++i) {
        auto w = GetDlgItem(h, first + i);
        set_progress_options(w, options(i, s));
        if ((IsWindowEnabled(w) != FALSE) != enabled)
            EnableWindow(w, enabled);
    }
}

LRESULT CALLBACK proc(HWND h, UINT m, WPARAM w, LPARAM l) {
    auto s = reinterpret_cast<State *>(GetWindowLongPtrW(h, GWLP_USERDATA));
    if (m == WM_NCCREATE) {
        s = static_cast<State *>(reinterpret_cast<CREATESTRUCTW *>(l)->lpCreateParams);
        SetWindowLongPtrW(h, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(s));
    }
    if (!s)
        return DefWindowProcW(h, m, w, l);
    if (m == gdi_engine_theme_changed() && m) {
        InvalidateRect(h, nullptr, FALSE);
        return 0;
    }
    switch (m) {
    case WM_CREATE: {
        if (!create_action_button(h, loading_id, L"Activar carga"))
            return -1;
        for (int i = 0; i < 6; ++i)
            if (!create_action_button(h, loading_first + i, loading_labels[i],
                                      loading_presentation(i, false)))
                return -1;
        if (!create_slider(h, slider_id, 0, 100, 65) ||
            !create_toggle(h, neutral_id, L"Barra neutra", false) ||
            !create_action_button(h, mode_id, L"Modo determinado") ||
            !create_action_button(h, status_id, L"Estado normal") ||
            !create_toggle(h, enabled_id, L"Habilitado", true))
            return -1;
        for (int i = 0; i < count; ++i)
            if (!create_progress(h, first + i, 0, 100, 65, options(i, *s)))
                return -1;
        fonts(h, *s);
        layout(h);
        return 0;
    }
    case WM_SIZE:
        layout(h);
        InvalidateRect(h, nullptr, FALSE);
        return 0;
    case WM_DPICHANGED_AFTERPARENT:
        fonts(h, *s);
        layout(h);
        return 0;
    case WM_HSCROLL:
        if (reinterpret_cast<HWND>(l) == GetDlgItem(h, slider_id) && LOWORD(w) != TB_ENDTRACK) {
            const int v = slider_value(GetDlgItem(h, slider_id));
            if (v != s->last_progress) {
                s->last_progress = v;
                for (int i = 0; i < count; ++i)
                    SendMessageW(GetDlgItem(h, first + i), PBM_SETPOS, v, 0);
            }
        }
        return 0;
    case WM_COMMAND:
        if (HIWORD(w) == BN_CLICKED) {
            switch (LOWORD(w)) {
            case loading_id:
                s->loading = !s->loading;
                SetWindowTextW(GetDlgItem(h, loading_id), s->loading ? L"Detener carga" : L"Activar carga");
                for (int i = 0; i < 6; ++i)
                    set_action_presentation(GetDlgItem(h, loading_first + i),
                                            loading_presentation(i, s->loading));
                break;
            case neutral_id:
                set_slider_style(GetDlgItem(h, slider_id), {!toggle_value(GetDlgItem(h, neutral_id))});
                break;
            case mode_id:
                s->indeterminate = !s->indeterminate;
                SetWindowTextW(GetDlgItem(h, mode_id),
                               s->indeterminate ? L"Modo indeterminado" : L"Modo determinado");
                apply(h, *s);
                break;
            case status_id: {
                s->status = (s->status + 1) % 5;
                const wchar_t *states[] = {L"Estado normal", L"Estado éxito", L"Estado advertencia",
                                           L"Estado error", L"Estado pausa"};
                SetWindowTextW(GetDlgItem(h, status_id), states[s->status]);
                apply(h, *s);
                break;
            }
            case enabled_id:
                apply(h, *s);
                break;
            }
        }
        return 0;
    case WM_PAINT: {
        PaintScope paint(h);
        paint_frame(h, paint.dc(), [&](HDC dc) {
            auto t = effective_window_theme(inherited_dark(h).value_or(false));
            DrawContext c(dc, dpi(h), t);
            c.background(paint.dirty());
            for (int i = 0; i < 7; ++i)
                c.text(box(h, 12, 92 + 38 * i, 150, 30), labels[i], s->font.get(), t.text);
            c.text(box(h, 575, 352, 85, 22), labels[7], s->font.get(), t.text,
                   DT_CENTER | DT_VCENTER | DT_SINGLELINE);
            for (int i = 8; i < count; ++i)
                c.text(box(h, 16 + (i - 8) % 3 * 220, 478 + (i - 8) / 3 * 128, 200, 24), labels[i],
                       s->font.get(), t.text, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        });
        return 0;
    }
    case WM_ERASEBKGND:
        return 1;
    }
    return DefWindowProcW(h, m, w, l);
}
}

studio::PagePtr studio::progress(HWND h) {
    return make_page<State>(h, L"GDI.Studio.Progress", proc, L"Progreso");
}
