#include "GDIComposite.hpp"
#include "GDIList.hpp"
#include <windowsx.h>
#include <new>
#include <memory>

namespace gdi_engine {
namespace {
constexpr wchar_t tag_class[] = L"GDIEngine.TagInput.090";

struct TagState {
    TagModel model;
    HWND edit{}, add{}, remove{}, list{};
    HFONT font{};
};

TagState *tag_state(HWND h) {
    if (!h || GetWindowThreadProcessId(h, nullptr) != GetCurrentThreadId())
        return nullptr;
    wchar_t cls[64]{};
    GetClassNameW(h, cls, 64);
    return lstrcmpW(cls, tag_class) == 0 ? reinterpret_cast<TagState *>(GetWindowLongPtrW(h, GWLP_USERDATA))
                                         : nullptr;
}

std::wstring text(HWND h) {
    int n = GetWindowTextLengthW(h);
    if (n <= 0 || n > 4096)
        return {};
    std::wstring r(n + 1, L'\0');
    r.resize(std::max(0, GetWindowTextW(h, r.data(), n + 1)));
    return r;
}

void tag_layout(HWND h, TagState &s) {
    LiveLayoutScope live(true);
    ChildLayoutBatch batch(h);
    RECT r{};
    GetClientRect(h, &r);
    auto d = window_dpi(h);
    int row = std::max(1, std::min<int>(scale(28, d), r.bottom / 2));
    int button = std::min<int>(scale(72, d), r.right / 3), gap = scale(4, d);
    batch.set(s.edit, 0, 0, std::max(1, int(r.right) - button - gap), row);
    batch.set(s.add, r.right - button, 0, button, row);
    if (s.list)
        batch.set(s.list, 0, row + gap, std::max(1, int(r.right) - button - gap), row);
    batch.set(s.remove, r.right - button, row + gap, button, row);
}

// Build the next model before changing the existing dropdown.
bool tag_list(HWND h, TagState &s, const TagModel &model) {
    std::vector<const wchar_t *> labels;
    for (auto &t : model.tags())
        labels.push_back(t.c_str());
    if (labels.empty())
        labels.push_back(L"Sin etiquetas");
    if (s.list) {
        if (!replace_dropdown_items(s.list, labels.data(), int(labels.size()), 0))
            return false;
    } else {
        s.list = create_dropdown(h, 3, labels.data(), int(labels.size()), 0);
        if (!s.list)
            return false;
        SendMessageW(s.list, WM_SETFONT, reinterpret_cast<WPARAM>(s.font), FALSE);
        tag_layout(h, s);
    }
    const bool enabled = !model.tags().empty();
    if ((IsWindowEnabled(s.list) != FALSE) != enabled)
        EnableWindow(s.list, enabled);
    if ((IsWindowEnabled(s.remove) != FALSE) != enabled)
        EnableWindow(s.remove, enabled);
    return true;
}

void tag_notify(HWND h) {
    auto p = GetParent(h);
    if (p)
        SendMessageW(p, WM_COMMAND, MAKEWPARAM(GetDlgCtrlID(h), GDI_ENGINE_TAGS_CHANGED),
                     reinterpret_cast<LPARAM>(h));
}

LRESULT CALLBACK tag_proc(HWND h, UINT m, WPARAM w, LPARAM l) {
    auto s = reinterpret_cast<TagState *>(GetWindowLongPtrW(h, GWLP_USERDATA));
    if (m == WM_NCCREATE) {
        auto p = new (std::nothrow) TagState;
        if (!p)
            return FALSE;
        SetWindowLongPtrW(h, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(p));
        s = p;
    }
    if (!s)
        return DefWindowProcW(h, m, w, l);
    switch (m) {
    case WM_CREATE:
        s->edit = create_input(h, 1, L"");
        s->add = create_action_button(h, 2, L"Añadir");
        s->remove = create_action_button(h, 4, L"Quitar");
        if (!s->edit || !s->add || !s->remove)
            return -1;
        try {
            if (!tag_list(h, *s, s->model))
                return -1;
        } catch (...) {
            return -1;
        }
        return s->list ? 0 : -1;
    case WM_SIZE:
        tag_layout(h, *s);
        return 0;
    case WM_SETFONT:
        s->font = reinterpret_cast<HFONT>(w);
        for (auto a : {s->edit, s->add, s->list, s->remove})
            if (a)
                SendMessageW(a, m, w, l);
        return 0;
    case WM_GETFONT:
        return reinterpret_cast<LRESULT>(s->font);
    case WM_COMMAND:
        if (HIWORD(w) == BN_CLICKED) {
            try {
                if (LOWORD(w) == 2) {
                    auto v = text(s->edit);
                    if (tag_input_add(h, v.c_str())) {
                        SetWindowTextW(s->edit, L"");
                        tag_notify(h);
                    }
                } else if (LOWORD(w) == 4) {
                    int i = dropdown_value(s->list);
                    if (i >= 0 && tag_input_remove(h, std::size_t(i)))
                        tag_notify(h);
                }
            } catch (...) {}
            return 0;
        }
        break;
    case WM_ERASEBKGND:
        return 1;
    case WM_PAINT: {
        PaintScope p(h);
        fill(p.dc(), p.dirty(), control_theme_for_window(h).background);
        return 0;
    }
    case WM_NCDESTROY:
        SetWindowLongPtrW(h, GWLP_USERDATA, 0);
        delete s;
        return DefWindowProcW(h, m, w, l);
    default:
        if (m == gdi_engine_theme_changed())
            InvalidateRect(h, nullptr, FALSE);
        break;
    }
    return DefWindowProcW(h, m, w, l);
}

void eye_on(HDC dc, RECT r, COLORREF ink, COLORREF paper) noexcept {
    draw_list_glyph(dc, ListGlyph::Eye, r, ink, paper);
}

void eye_off(HDC dc, RECT r, COLORREF ink, COLORREF paper) noexcept {
    draw_list_glyph(dc, ListGlyph::EyeOff, r, ink, paper);
}

ActionPresentation eye(bool visible) {
    ActionPresentation p;
    p.show_icon = true;
    p.show_text = false;
    p.painter = visible ? eye_off : eye_on;
    return p;
}

struct Palette {
    const CommandEntry *entries;
    int count;
    unsigned result = 0;
    HWND root{}, edit{}, list{}, accept{};
    RECT bounds{};
    unsigned dpi = 96;
    std::vector<std::size_t> matches;
    std::vector<std::wstring> labels;
};

void palette_refresh(Palette &s) {
    auto matches = filter_commands(s.labels, text(s.edit));
    if (s.list && matches == s.matches)
        return;
    std::vector<const wchar_t *> choices;
    for (auto i : matches)
        choices.push_back(s.labels[i].c_str());
    if (choices.empty())
        choices.push_back(L"Sin resultados");
    if (s.list) {
        if (!replace_dropdown_items(s.list, choices.data(), int(choices.size()), 0))
            return;
    } else {
        s.list = create_dropdown(s.root, 2, choices.data(), int(choices.size()), 0);
        if (!s.list)
            return;
        auto b = s.bounds;
        place(s.list, b.left, b.top + scale(40, s.dpi), b.right - b.left, scale(32, s.dpi));
    }
    s.matches.swap(matches);
    const bool enabled = !s.matches.empty();
    if ((IsWindowEnabled(s.list) != FALSE) != enabled)
        EnableWindow(s.list, enabled);
    if ((IsWindowEnabled(s.accept) != FALSE) != enabled)
        EnableWindow(s.accept, enabled);
}

bool palette_init(HWND h, RECT b, unsigned dpi, void *context) noexcept {
    auto &s = *static_cast<Palette *>(context);
    try {
        s.root = h;
        s.bounds = b;
        s.dpi = dpi;
        s.edit = create_search_input(h, 1);
        s.accept = create_action_button(h, 3, L"Ejecutar");
        if (!s.edit || !s.accept)
            return false;
        place(s.edit, b.left, b.top, b.right - b.left, scale(32, dpi));
        place(s.accept, b.left, b.top + scale(80, dpi), b.right - b.left, scale(32, dpi));
        palette_refresh(s);
        SetFocus(s.edit);
        return s.list != nullptr;
    } catch (...) {
        return false;
    }
}

bool palette_message(HWND h, UINT m, WPARAM w, LPARAM, LRESULT &result, void *context) noexcept {
    auto &s = *static_cast<Palette *>(context);
    if (m != WM_COMMAND)
        return false;
    try {
        if (LOWORD(w) == 1 && HIWORD(w) == EN_CHANGE && s.accept) {
            palette_refresh(s);
            result = 0;
            return true;
        }
        if (LOWORD(w) == 3 && HIWORD(w) == BN_CLICKED) {
            auto i = dropdown_value(s.list);
            if (i >= 0 && std::size_t(i) < s.matches.size()) {
                s.result = s.entries[s.matches[i]].id;
                PostMessageW(h, WM_CLOSE, 0, 0);
            }
            result = 0;
            return true;
        }
    } catch (...) {
        result = 0;
        return true;
    }
    return false;
}
}

HWND create_tag_input(HWND parent, int id) noexcept {
    if (!parent || id < 1 || id > 65535 || GetDlgItem(parent, id) ||
        GetWindowThreadProcessId(parent, nullptr) != GetCurrentThreadId())
        return nullptr;
    WNDCLASSW wc{};
    wc.lpfnWndProc = tag_proc;
    wc.hInstance = GetModuleHandleW(nullptr);
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.lpszClassName = tag_class;
    if (!RegisterClassW(&wc) && GetLastError() != ERROR_CLASS_ALREADY_EXISTS)
        return nullptr;
    return CreateWindowExW(WS_EX_CONTROLPARENT, tag_class, L"Etiquetas",
                           WS_CHILD | WS_VISIBLE | WS_CLIPCHILDREN, 0, 0, 1, 1, parent,
                           reinterpret_cast<HMENU>(INT_PTR(id)), wc.hInstance, nullptr);
}

bool tag_input_add(HWND h, const wchar_t *v) noexcept {
    auto s = tag_state(h);
    if (!s || !v)
        return false;
    try {
        auto model = s->model;
        if (!model.add(v) || !tag_list(h, *s, model))
            return false;
        s->model = std::move(model);
        return true;
    } catch (...) {
        return false;
    }
}

bool tag_input_remove(HWND h, std::size_t i) noexcept {
    auto s = tag_state(h);
    if (!s)
        return false;
    try {
        auto model = s->model;
        if (!model.erase(i) || !tag_list(h, *s, model))
            return false;
        s->model = std::move(model);
        return true;
    } catch (...) {
        return false;
    }
}

bool tag_input_values(HWND h, std::vector<std::wstring> &out) noexcept {
    auto s = tag_state(h);
    if (!s)
        return false;
    try {
        out = s->model.tags();
        return true;
    } catch (...) {
        return false;
    }
}

PasswordField create_password_field(HWND p, int edit_id, int button_id, const wchar_t *v) noexcept {
    PasswordField f;
    f.edit = create_password_input(p, edit_id, v);
    if (f.edit)
        f.button = create_action_button(p, button_id, L"Mostrar contraseña", eye(false));
    if (!f.button && f.edit) {
        DestroyWindow(f.edit);
        f.edit = nullptr;
    }
    return f;
}

bool toggle_password_field(PasswordField f) noexcept {
    if (!f.edit || !f.button)
        return false;
    bool v = !password_visible(f.edit);
    if (!set_password_visible(f.edit, v))
        return false;
    SetWindowTextW(f.button, v ? L"Ocultar contraseña" : L"Mostrar contraseña");
    set_action_presentation(f.button, eye(v));
    return true;
}

void place_password_field(PasswordField f, RECT r) noexcept {
    LiveLayoutScope live(true);
    if (!f.edit || !f.button || r.right <= r.left || r.bottom <= r.top)
        return;
    int w = std::min<int>(r.right - r.left, scale(34, window_dpi(f.edit))),
        gap = scale(4, window_dpi(f.edit));
    place(f.edit, r.left, r.top, std::max(1, int(r.right - r.left) - w - gap), r.bottom - r.top);
    place(f.button, r.right - w, r.top, w, r.bottom - r.top);
}

unsigned show_command_palette(HWND anchor, const CommandEntry *a, int count) noexcept {
    if (!anchor || !a || count < 1 || count > 4096)
        return 0;
    try {
        Palette s{a, count};
        for (int i = 0; i < count; ++i) {
            if (!a[i].id || !a[i].text)
                return 0;
            s.labels.emplace_back(a[i].text);
        }
        PopupPanelConfig c;
        c.title = L"Buscar acción";
        c.width = 340;
        c.height = 170;
        c.context = &s;
        c.initialize = palette_init;
        c.message = palette_message;
        return show_popup_panel(anchor, c) ? s.result : 0;
    } catch (...) {
        return 0;
    }
}
}

namespace gdi_engine {
SliderRowControls create_slider_row(HWND parent, int id, int low, int high, int value, int action_id,
                                    const wchar_t *text, ActionPresentation ap) noexcept {
    if (!parent || GetWindowThreadProcessId(parent, nullptr) != GetCurrentThreadId() || id <= 0 ||
        id > 65535 || high < low || GetDlgItem(parent, id) || action_id < 0 || action_id > 65535 ||
        (action_id && (action_id == id || GetDlgItem(parent, action_id))))
        return {};
    SliderRowControls row{};
    try {
        row.slider = create_slider(parent, id, low, high, value);
        if (!row.slider)
            return {};
        if (action_id) {
            row.action = create_action_button(parent, action_id, text ? text : L"", ap);
            if (!row.action) {
                DestroyWindow(row.slider);
                return {};
            }
        }
        return row;
    } catch (...) {
        if (row.action)
            DestroyWindow(row.action);
        if (row.slider)
            DestroyWindow(row.slider);
        return {};
    }
}

bool layout_slider_row(HWND parent, SliderRowControls row, const SliderRowLayout &l) noexcept {
    if (!parent || GetWindowThreadProcessId(parent, nullptr) != GetCurrentThreadId() || !l.valid ||
        !row.slider || GetParent(row.slider) != parent ||
        (row.action && (GetParent(row.action) != parent || l.action.width <= 0)) ||
        (!row.action && l.action.width > 0))
        return false;
    HWND controls[] = {row.slider, row.action};
    Box boxes[] = {l.slider, l.action};
    apply_layout(parent, controls, boxes, row.action ? 2 : 1);
    return true;
}

void paint_slider_row(HDC dc, const SliderRowLayout &l, unsigned dpi, const Theme &t, HFONT font,
                      const wchar_t *label, const wchar_t *value, HICON icon, Glyph fallback,
                      bool muted) noexcept {
    if (!dc || !l.valid)
        return;
    auto rect = [](Box b) { return RECT{b.x, b.y, b.x + b.width, b.y + b.height}; };
    DrawContext c(dc, dpi, t);
    const auto ink = muted ? t.muted : t.text;
    if (l.icon.width > 0) {
        const auto b = rect(l.icon);
        if (!paint_native_icon(dc, b, icon) && fallback != Glyph::Count)
            draw_ui_glyph(dc, l.icon.x + l.icon.width / 2, l.icon.y + l.icon.height / 2, l.icon.width,
                          fallback, ink, t.background);
    }
    constexpr UINT flags = DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS | DT_NOPREFIX;
    c.text(rect(l.label), label ? label : L"", font, ink, flags | DT_LEFT);
    c.text(rect(l.value), value ? value : L"—", font, ink, flags | DT_CENTER);
}

namespace {
struct AboutState {
    const AboutConfig &config;
    GdiOwner<HFONT> fonts[3];
};

bool about_init(HWND h, RECT r, unsigned dpi, void *context) noexcept {
    auto &s = *static_cast<AboutState *>(context);
    s.fonts[0].reset(create_font(dpi, 11));
    s.fonts[1].reset(create_font(dpi, 12));
    s.fonts[2].reset(create_font(dpi, 14));
    if (!s.fonts[0] || !s.fonts[1] || !s.fonts[2])
        return false;
    ActionPresentation ap;
    ap.glyph = Action::Close;
    ap.show_text = false;
    auto close = create_action_button(h, 1, L"Cerrar", ap);
    if (!close)
        return false;
    const int n = scale(24, dpi);
    if (r.right - r.left < n || r.bottom - r.top < n)
        return false;
    place(close, r.right - n, r.top, n, n);
    return true;
}

void about_paint(HDC dc, RECT r, unsigned dpi, const Theme &t, void *context) noexcept {
    auto &s = *static_cast<AboutState *>(context);
    auto px = [dpi](int n) { return scale(n, dpi); };
    DrawContext c(dc, dpi, t);
    constexpr UINT flags = DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX | DT_END_ELLIPSIS;
    c.text({r.left + px(6), r.top, r.right - px(30), r.top + px(22)}, s.config.title, s.fonts[1].get(),
           t.text, flags | DT_LEFT);
    RECT body{r.left + px(4), r.top + px(25), r.right - px(4), r.bottom - px(4)};
    if (body.bottom <= body.top || body.right <= body.left)
        return;
    if (s.config.icon || s.config.emblem) {
        const int n = std::min({px(64), int(body.bottom - body.top), int((body.right - body.left) / 3)});
        if (n > 0) {
            const int y = body.top + (body.bottom - body.top - n) / 2;
            RECT ir{body.left, y, body.left + n, y + n};
            if (s.config.emblem)
                s.config.emblem(dc, ir, t.text, t.background);
            else
                paint_native_icon(dc, ir, s.config.icon);
            body.left += n + px(8);
        }
    }
    const int height = body.bottom - body.top;
    for (int i = 0; i < s.config.count; ++i) {
        const auto &line = s.config.lines[i];
        const auto ink = t.selected_text != CLR_INVALID         ? t.text
                         : line.tone == AboutLine::Tone::Accent ? t.accent
                         : line.tone == AboutLine::Tone::Muted  ? t.muted
                                                                : t.text;
        const auto f = s.fonts[line.size <= 11 ? 0 : line.size >= 14 ? 2 : 1].get();
        c.text({body.left, body.top + MulDiv(height, i, s.config.count), body.right,
                body.top + MulDiv(height, i + 1, s.config.count)},
               line.text ? line.text : L"", f, ink, flags | DT_CENTER);
    }
}

bool about_message(HWND h, UINT m, WPARAM w, LPARAM, LRESULT &result, void *) noexcept {
    if (m == WM_COMMAND && LOWORD(w) == 1 && HIWORD(w) == BN_CLICKED) {
        PostMessageW(h, WM_CLOSE, 0, 0);
        result = 0;
        return true;
    }
    return false;
}
}

bool show_about_popup(HWND anchor, const AboutConfig &c) noexcept {
    if (!anchor || !c.title || !c.lines || c.count < 1 || c.count > 12 || c.width < 220 || c.width > 1000)
        return false;
    AboutState state{c, {}};
    PopupPanelConfig p;
    p.title = c.title;
    p.width = c.width;
    p.height = std::max(100, 36 + c.count * 16);
    p.context = &state;
    p.initialize = about_init;
    p.paint = about_paint;
    p.message = about_message;
    return show_popup_panel(anchor, p);
}
}
