#include "studio.hpp"
#include "GDIStudioModel.hpp"
#include "GDIComponentCatalog.hpp"
#include "GDIDialog.hpp"
#include <utility>
#include "GDIStudioEditing.hpp"
#include "GDIStudioMultiWindow.hpp"
#include "GDIStudioComponents.hpp"
#include "GDIControls.hpp"
#include "GDIWidgets.hpp"
#include "GDIAction.hpp"
#include "GDIInput.hpp"
#include "GDIDiagnostics.hpp"
#include "GDIScrollBar.hpp"
#include "detail/GDIClipboard.hpp"
#include <windowsx.h>
#include <commdlg.h>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <array>
using namespace gdi_engine;

namespace studio {
namespace {
constexpr int add_base = 200, category_id = 53, select_id = 40, apply_id = 41, delete_id = 42, undo_id = 43,
              redo_id = 44, save_id = 45, open_id = 46, export_id = 47, preview_id = 48, copy_id = 49,
              inspector_id = 50, reset_dock_id = 51, field_base = 60;

struct Designer {
    DesignDocument doc;
    DesignHistory history;
    DesignWorkspace workspace;
    std::array<DesignHistory, DesignWorkspace::max_windows> window_histories;
    DesignSelection selection;
    DockLayoutModel dock;
    unsigned selected = 0, zoom = 100;
    HWND page{}, viewport{}, canvas{}, selector{}, preview{}, inspector{}, category{};
    int group = 0;
    std::array<HWND, design_group_size> palette{};
    std::array<HWND, 6> fields{};
    std::array<HWND, 10> actions{};
    std::array<HWND, 6> tools{};
    ScrollBar horizontal, vertical;
    std::vector<HWND> controls;
    std::vector<unsigned> selector_ids;
    GdiOwner<HFONT> font, preview_font;
    std::wstring status = L"Añade un control; arrastra su cuerpo o esquina inferior derecha.";
    bool editing = true, overlay = true, drag = false, resize = false, recorded = false, palette_drag = false;
    POINT start{};
    Box original{};
    int dock_drag = -1;
    Box dock_bounds{};
    int guide_x = -1, guide_y = -1;

    Designer() {
        doc.width = 480;
        doc.height = 340;
        dock.left = 180;
        dock.right = 230;
        dock.bottom = 140;
        doc.add(5, {16, 16, 240, 24}, L"Mi interfaz");
        doc.add(1, {16, 60, 200, 32}, L"Activar función");
        doc.add(2, {16, 108, 220, 32}, L"Nivel");
        doc.add(0, {324, 284, 132, 36}, L"Aplicar");
        selected = 100;
        selection.set(selected);
        workspace.add(L"Ventana 1", doc);
    }
};

RECT box_rect(Box b) {
    return {b.x, b.y, b.x + b.width, b.y + b.height};
}

int dip(int p, unsigned d) {
    return MulDiv(p, 96, d ? d : 96);
}

Box pixel_box(const DesignNode &n, unsigned d) {
    return {scale(n.bounds.x, d), scale(n.bounds.y, d), scale(n.bounds.width, d), scale(n.bounds.height, d)};
}

std::wstring window_text(HWND h) {
    int n = GetWindowTextLengthW(h);
    if (n < 0 || n > 4096)
        return {};
    std::wstring s(static_cast<std::size_t>(n) + 1, L'\0');
    int got = GetWindowTextW(h, s.data(), n + 1);
    s.resize(std::max(0, got));
    return s;
}

void status(Designer &s, std::wstring text) {
    s.status = std::move(text);
    InvalidateRect(s.page, nullptr, FALSE);
}

void sync_fields(Designer &s) {
    auto n = s.doc.find(s.selected);
    for (auto h : s.fields)
        EnableWindow(h, n && s.editing);
    if (n) {
        SetWindowTextW(s.fields[0], n->text.c_str());
        set_numeric_input(s.fields[1], n->bounds.x);
        set_numeric_input(s.fields[2], n->bounds.y);
        set_numeric_input(s.fields[3], n->bounds.width);
        set_numeric_input(s.fields[4], n->bounds.height);
        set_numeric_input(s.fields[5], n->value);
    } else
        for (auto h : s.fields)
            SetWindowTextW(h, L"");
}

void sync_selector(Designer &s) {
    std::vector<std::wstring> labels;
    std::vector<const wchar_t *> ptr;
    int selected = -1;
    s.selector_ids.clear();
    for (auto node : s.doc.ordered()) {
        auto &n = *node;
        if (n.id == s.selected)
            selected = static_cast<int>(labels.size());
        s.selector_ids.push_back(n.id);
        labels.push_back(
            std::wstring(s.doc.depth(n.id) * 2, L' ') + std::to_wstring(n.id) + L" · " +
            design_kinds[n.kind] +
            (n.parent ? L" [" + std::to_wstring(n.parent) + L":" + std::to_wstring(n.slot + 1) + L"]" : L""));
    }
    if (labels.empty())
        labels.push_back(L"Sin componentes");
    for (auto &l : labels)
        ptr.push_back(l.c_str());
    if (s.selector) {
        if (!replace_dropdown_items(s.selector, ptr.data(), int(ptr.size()), std::max(0, selected))) {
            DestroyWindow(s.selector);
            s.selector = nullptr;
        }
    }
    if (!s.selector)
        s.selector = create_dropdown(s.page, select_id, ptr.data(), int(ptr.size()), std::max(0, selected));
    if (s.selector) {
        SendMessageW(s.selector, WM_SETFONT, reinterpret_cast<WPARAM>(s.font.get()), FALSE);
        EnableWindow(s.selector, s.editing && !s.doc.nodes.empty());
    }
    sync_fields(s);
}

HWND preview_handle(const Designer &s, unsigned id) {
    for (std::size_t i = 0; i < s.doc.nodes.size() && i < s.controls.size(); ++i)
        if (s.doc.nodes[i].id == id)
            return s.controls[i];
    return nullptr;
}

HWND preview_parent(const Designer &s, const DesignNode &n) {
    return n.parent ? studio_container_content(preview_handle(s, n.parent), n.slot) : s.canvas;
}

Box preview_box(const Designer &s, const DesignNode &n) {
    auto h = preview_handle(s, n.id);
    if (h && n.parent) {
        RECT r{};
        if (GetWindowRect(h, &r)) {
            MapWindowPoints(nullptr, s.canvas, reinterpret_cast<POINT *>(&r), 2);
            return {int(r.left), int(r.top), int(r.right - r.left), int(r.bottom - r.top)};
        }
    }
    return pixel_box(n, window_dpi(s.canvas));
}

unsigned preview_id_at(const Designer &s, HWND h) {
    for (auto p = h; p && p != s.canvas; p = GetParent(p))
        for (std::size_t i = 0; i < s.controls.size() && i < s.doc.nodes.size(); ++i)
            if (s.controls[i] == p)
                return s.doc.nodes[i].id;
    return 0;
}

void place_preview(Designer &s) {
    LiveLayoutScope live(true);
    auto d = window_dpi(s.canvas);
    if (std::none_of(s.doc.nodes.begin(), s.doc.nodes.end(), [](auto &n) { return n.parent != 0; })) {
        ChildLayoutBatch batch(s.canvas);
        for (std::size_t i = 0; i < s.controls.size() && i < s.doc.nodes.size(); ++i) {
            auto b = pixel_box(s.doc.nodes[i], d);
            if (s.controls[i])
                batch.set(s.controls[i], b.x, b.y, b.width, b.height);
        }
        batch.commit();
    } else
        for (auto node : s.doc.ordered()) {
            auto b = pixel_box(*node, d);
            if (auto h = preview_handle(s, node->id))
                place(h, b.x, b.y, b.width, b.height);
        }
    InvalidateRect(s.canvas, nullptr, FALSE);
}

void select_node(Designer &s, unsigned id, bool extend = false) {
    if (extend) {
        bool remove = s.selection.contains(id);
        auto n = s.doc.find(id);
        if (n && n->group) {
            for (auto &member : s.doc.nodes)
                if (member.group == n->group && s.selection.contains(member.id) == remove)
                    s.selection.toggle(member.id);
        } else
            s.selection.toggle(id);
    } else {
        s.selection.set(id);
        design_expand_groups(s.doc, s.selection);
    }
    s.selected = s.selection.contains(id) ? id : s.selection.primary();
    id = s.selected;
    for (std::size_t i = 0; i < s.selector_ids.size(); ++i)
        if (s.selector_ids[i] == id && s.selector) {
            set_dropdown(s.selector, int(i));
            break;
        }
    sync_fields(s);
    InvalidateRect(s.canvas, nullptr, FALSE);
}

void begin_drag(Designer &s, unsigned id, POINT p) {
    if (!s.editing)
        return;
    auto n = s.doc.find(id);
    if (!n)
        return;
    if (GetKeyState(VK_CONTROL) < 0) {
        select_node(s, id, true);
        SetFocus(s.canvas);
        return;
    }
    if (!s.selection.contains(id))
        select_node(s, id);
    else {
        s.selected = id;
        sync_fields(s);
    }
    auto b = preview_box(s, *n);
    s.resize = s.selection.ids().size() == 1 && p.x >= b.x + b.width - scale(12, window_dpi(s.canvas)) &&
               p.y >= b.y + b.height - scale(12, window_dpi(s.canvas));
    s.drag = true;
    s.recorded = false;
    s.start = p;
    s.original = n->bounds;
    SetFocus(s.canvas);
    SetCapture(s.canvas);
    if (GetCapture() != s.canvas)
        s.drag = false;
}

LRESULT CALLBACK preview_proc(HWND h, UINT m, WPARAM w, LPARAM l, UINT_PTR id, DWORD_PTR ref) {
    auto &s = *reinterpret_cast<Designer *>(ref);
    if (m == WM_NCDESTROY) {
        RemoveWindowSubclass(h, preview_proc, id);
        return DefSubclassProc(h, m, w, l);
    }
    if (s.editing) {
        if (m == WM_LBUTTONDOWN || m == WM_LBUTTONDBLCLK) {
            POINT p{GET_X_LPARAM(l), GET_Y_LPARAM(l)};
            MapWindowPoints(h, s.canvas, &p, 1);
            begin_drag(s, preview_id_at(s, h), p);
            return 0;
        }
        if (m == WM_LBUTTONUP || m == WM_MOUSEMOVE || m == WM_RBUTTONDOWN || m == WM_RBUTTONUP)
            return 0;
        if (m == WM_KEYDOWN && (w == VK_SPACE || w == VK_RETURN)) {
            select_node(s, preview_id_at(s, h));
            SetFocus(s.canvas);
            return 0;
        }
        if (m == WM_SETCURSOR && LOWORD(l) == HTCLIENT) {
            RECT r{};
            GetClientRect(h, &r);
            POINT p{};
            GetCursorPos(&p);
            ScreenToClient(h, &p);
            SetCursor(LoadCursorW(nullptr, p.x >= r.right - scale(12, window_dpi(h)) &&
                                                   p.y >= r.bottom - scale(12, window_dpi(h))
                                               ? IDC_SIZENWSE
                                               : IDC_SIZEALL));
            return TRUE;
        }
    }
    return DefSubclassProc(h, m, w, l);
}

HWND make_preview(Designer &s, const DesignNode &n) {
    HWND h = nullptr;
    auto p = preview_parent(s, n);
    if (!p)
        return nullptr;
    int id = static_cast<int>(n.id);
    h = design_container_kind(n.kind)
            ? create_studio_container(p, id, static_cast<StudioContainer>(n.kind - 64), n.text.c_str())
            : create_design_component(p, id, n.kind, n.text.c_str(), n.value);
    if (h) {
        if (n.kind == 0 && n.glyph >= 0 && n.glyph < int(Glyph::Count)) {
            ActionPresentation presentation;
            presentation.custom_glyph = static_cast<Glyph>(n.glyph);
            set_action_presentation(h, presentation);
        }
        SendMessageW(h, WM_SETFONT,
                     reinterpret_cast<WPARAM>(s.preview_font ? s.preview_font.get() : s.font.get()), FALSE);
        SetWindowSubclass(h, preview_proc, 0x590F, reinterpret_cast<DWORD_PTR>(&s));
        EnumChildWindows(
            h,
            [](HWND child, LPARAM ref) -> BOOL {
                SetWindowSubclass(child, preview_proc, 0x590F, static_cast<DWORD_PTR>(ref));
                return TRUE;
            },
            reinterpret_cast<LPARAM>(&s));
    }
    return h;
}

void rebuild(Designer &s) {
    for (auto h : s.controls)
        if (h && IsWindow(h))
            DestroyWindow(h);
    s.controls.assign(s.doc.nodes.size(), nullptr);
    for (auto n : s.doc.ordered()) {
        auto index = static_cast<std::size_t>(n - s.doc.nodes.data());
        auto h = make_preview(s, *n);
        s.controls[index] = h;
        if (h) {
            auto b = pixel_box(*n, window_dpi(s.canvas));
            place(h, b.x, b.y, b.width, b.height);
            SetWindowPos(h, HWND_TOP, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
        }
    }
    place_preview(s);
    if (!s.editing)
        for (auto n : s.doc.ordered())
            if (n->parent)
                if (auto h = preview_handle(s, n->id))
                    studio_container_anchor(preview_handle(s, n->parent), n->slot, h, n->bounds,
                                            s.doc.extent(n->parent, n->slot), n->anchors);
}

void layout(Designer &s) {
    if (!s.canvas)
        return;
    LiveLayoutScope live(true);
    ChildLayoutBatch batch(s.page);
    auto d = window_dpi(s.page);
    auto p = [d](int v) { return scale(v, d); };
    RECT r{};
    GetClientRect(s.page, &r);
    int w = r.right, ht = r.bottom;
    const int margin = p(10), head = p(78), gap = p(5);
    s.dock_bounds = {margin, head, std::max(0, w - margin * 2), std::max(0, ht - head - margin)};
    auto l = s.dock.role_panel(s.dock_bounds, 0), c = s.dock.panel(s.dock_bounds, 1),
         right = s.dock.role_panel(s.dock_bounds, 2);
    auto put = [&](HWND h, int x, int y, int width, int height, bool visible = true) {
        if (h)
            batch.set(h, x, y, std::max(1, width), std::max(1, height), visible);
    };
    put(s.category, l.x + gap, l.y + p(27), l.width - 2 * gap, p(28), l.width > 0);
    for (int i = 0; i < design_group_size; ++i) {
        put(s.palette[i], l.x + gap, l.y + p(60 + 30 * i), l.width - 2 * gap, p(27),
            l.width > 0 && s.group * design_group_size + i < design_kind_count);
    }
    put(s.selector, right.x + gap, right.y + p(28), right.width - 2 * gap, p(30), right.width > 0);
    for (int i = 0; i < 6; ++i) {
        put(s.fields[i], right.x + gap, right.y + p(78 + i * 52), right.width - 2 * gap, p(28),
            right.width > 0);
    }
    put(s.actions[0], right.x + gap, right.y + p(395), right.width - 2 * gap, p(30), right.width > 0);
    put(s.actions[1], right.x + gap, right.y + p(430), right.width - 2 * gap, p(30), right.width > 0);
    const int widths[] = {72, 72, 76, 76, 86, 74, 82, 82};
    int x = margin;
    for (int i = 0; i < 8; ++i) {
        put(s.actions[i + 2], x, p(5), p(widths[i]), p(30));
        x += p(widths[i] + 5);
    }
    put(s.preview, x, p(5), p(118), p(30));
    put(s.inspector, x + p(125), p(5), p(100), p(30));
    const int tw[] = {112, 112, 112, 112, 112, 168};
    x = margin;
    for (int i = 0; i < 6; ++i) {
        put(s.tools[i], x, p(41), p(tw[i]), p(30));
        x += p(tw[i] + 5);
    }
    auto cd = window_dpi(s.canvas);
    int cw = scale(s.doc.width, cd), ch = scale(s.doc.height, cd), aw = std::max(1, c.width - 2 * gap),
        ah = std::max(1, c.height - p(38)), bar = p(14);
    bool v = ch > ah, h = cw > aw;
    if (v)
        h = cw > std::max(1, aw - bar);
    if (h)
        v = ch > std::max(1, ah - bar);
    int vw = std::max(1, aw - (v ? bar : 0)), vh = std::max(1, ah - (h ? bar : 0));
    int vx = c.x + gap, vy = c.y + p(32);
    put(s.viewport, vx, vy, vw, vh);
    batch.commit();
    s.horizontal.place(vx, vy + vh, vw, d);
    s.vertical.place(vx + vw, vy, vh, d);
    s.horizontal.set_range(cw, vw, p(32));
    s.vertical.set_range(ch, vh, p(32));
    place(s.canvas, std::max(0, (vw - cw) / 2) - s.horizontal.position(),
          std::max(0, (vh - ch) / 2) - s.vertical.position(), cw, ch);
    place_preview(s);
    InvalidateRect(s.page, nullptr, FALSE);
}

void refresh_document(Designer &s) {
    s.selection.prune(s.doc);
    if (!s.doc.find(s.selected))
        s.selected = s.selection.primary() ? s.selection.primary()
                     : s.doc.nodes.empty() ? 0
                                           : s.doc.nodes.front().id;
    if (!s.selection.contains(s.selected))
        s.selection.set(s.selected);
    sync_selector(s);
    rebuild(s);
    layout(s);
}

void add_node(Designer &s, int kind, POINT *at = nullptr) {
    if (!s.editing || kind < 0 || kind >= design_kind_count)
        return;
    static constexpr int widths[] = {120, 200, 220, 200, 200, 160, 240, 180, 180, 220, 160, 200, 180, 200};
    const int shift = int(s.doc.nodes.size() % 5) * 16;
    Box b{16 + shift, 24 + shift, kind < 14 ? widths[kind] : 220,
          kind == 10                 ? 96
          : kind == 15 || kind == 20 ? 72
                                     : design_demo_height(kind)};
    if (at) {
        auto d = window_dpi(s.canvas);
        b.x = dip(at->x, d);
        b.y = dip(at->y, d);
    }
    s.history.record(s.doc);
    auto id = s.doc.add(kind, s.doc.fit(b), design_kinds[kind]);
    if (id) {
        s.selected = id;
        s.selection.set(id);
        refresh_document(s);
        status(s, L"Componente añadido.");
    } else
        status(s, L"No se puede añadir otro componente.");
}

LRESULT CALLBACK palette_proc(HWND h, UINT m, WPARAM w, LPARAM l, UINT_PTR id, DWORD_PTR ref) {
    auto &s = *reinterpret_cast<Designer *>(ref);
    if (m == WM_NCDESTROY) {
        RemoveWindowSubclass(h, palette_proc, id);
        return DefSubclassProc(h, m, w, l);
    }
    if (s.editing && (m == WM_LBUTTONDOWN || m == WM_LBUTTONDBLCLK)) {
        SetFocus(h);
        SetCapture(h);
        s.palette_drag = GetCapture() == h;
        if (s.palette_drag)
            SendMessageW(h, BM_SETSTATE, TRUE, 0);
        return 0;
    }
    if (s.palette_drag && GetCapture() == h && m == WM_MOUSEMOVE) {
        POINT p{};
        GetCursorPos(&p);
        ScreenToClient(s.canvas, &p);
        RECT r{};
        GetClientRect(s.canvas, &r);
        SetCursor(LoadCursorW(nullptr, PtInRect(&r, p) ? IDC_CROSS : IDC_ARROW));
        return 0;
    }
    if (s.palette_drag && GetCapture() == h && m == WM_LBUTTONUP) {
        s.palette_drag = false;
        SendMessageW(h, BM_SETSTATE, FALSE, 0);
        ReleaseCapture();
        POINT p{};
        GetCursorPos(&p);
        ScreenToClient(s.canvas, &p);
        RECT canvas{};
        GetClientRect(s.canvas, &canvas);
        int kind = s.group * design_group_size + GetDlgCtrlID(h) - add_base;
        POINT screen = p;
        ClientToScreen(s.canvas, &screen);
        RECT visible{};
        GetWindowRect(s.viewport, &visible);
        if (PtInRect(&canvas, p) && PtInRect(&visible, screen))
            add_node(s, kind, &p);
        else {
            POINT local{GET_X_LPARAM(l), GET_Y_LPARAM(l)};
            RECT r{};
            GetClientRect(h, &r);
            if (PtInRect(&r, local))
                add_node(s, kind);
        }
        return 0;
    }
    if (m == WM_CAPTURECHANGED || m == WM_CANCELMODE) {
        if (s.palette_drag) {
            s.palette_drag = false;
            SendMessageW(h, BM_SETSTATE, FALSE, 0);
        }
    }
    return DefSubclassProc(h, m, w, l);
}

void guides(Designer &s, int x, int y) {
    if (x == s.guide_x && y == s.guide_y)
        return;
    RECT r{};
    GetClientRect(s.canvas, &r);
    auto dpi = window_dpi(s.canvas);
    for (int v : {s.guide_x, x})
        if (v >= 0) {
            int p = scale(v, dpi);
            RECT line{p - 1, 0, p + 2, r.bottom};
            InvalidateRect(s.canvas, &line, FALSE);
        }
    for (int v : {s.guide_y, y})
        if (v >= 0) {
            int p = scale(v, dpi);
            RECT line{0, p - 1, r.right, p + 2};
            InvalidateRect(s.canvas, &line, FALSE);
        }
    s.guide_x = x;
    s.guide_y = y;
}

void finish_drag(Designer &s) {
    if (!s.drag)
        return;
    s.drag = false;
    guides(s, -1, -1);
    if (GetCapture() == s.canvas)
        ReleaseCapture();
    sync_fields(s);
}

LRESULT CALLBACK canvas_proc(HWND h, UINT m, WPARAM w, LPARAM l) {
    auto s = reinterpret_cast<Designer *>(GetWindowLongPtrW(h, GWLP_USERDATA));
    if (m == WM_NCCREATE) {
        s = static_cast<Designer *>(reinterpret_cast<CREATESTRUCTW *>(l)->lpCreateParams);
        SetWindowLongPtrW(h, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(s));
    }
    if (!s)
        return DefWindowProcW(h, m, w, l);
    switch (m) {
    case WM_NCDESTROY:
        detail::clear_preview_dpi(h);
        break;
    case WM_ERASEBKGND:
        return 1;
    case WM_PAINT: {
        PaintScope p(h);
        paint_frame(h, p.dc(), [&](HDC dc) {
            RECT r{};
            GetClientRect(h, &r);
            auto d = window_dpi(h);
            auto t = theme_for_window(h);
            fill(dc, r, t.surface);
            if (s->editing) {
                int step = std::max(4, scale(8, d));
                auto dirty = p.dirty();
                int y0 = std::max(step, int((dirty.top + step - 1) / step) * step),
                    x0 = std::max(step, int((dirty.left + step - 1) / step) * step);
                for (int y = y0; y < std::min(r.bottom, dirty.bottom); y += step)
                    for (int x = x0; x < std::min(r.right, dirty.right); x += step)
                        SetPixelV(dc, x, y, t.border);
                if (s->overlay) {
                    std::array<RECT, 256> bounds{};
                    std::size_t count = 0;
                    for (auto &n : s->doc.nodes) {
                        auto a = box_rect(preview_box(*s, n));
                        InflateRect(&a, 2, 2);
                        if (count < bounds.size())
                            bounds[count++] = a;
                    }
                    if (count)
                        paint_inspector(dc, r, d, t, s->font.get(), bounds.data(), count,
                                        {true, false, false});
                }
                for (auto &node : s->doc.nodes)
                    if (s->selection.contains(node.id)) {
                        auto a = box_rect(preview_box(*s, node));
                        InflateRect(&a, 3, 3);
                        GdiOwner<HPEN> pen(CreatePen(PS_SOLID, 1, t.accent));
                        DcState guard(dc);
                        if (guard && pen) {
                            SelectObject(dc, pen.get());
                            SelectObject(dc, GetStockObject(NULL_BRUSH));
                            Rectangle(dc, a.left, a.top, a.right, a.bottom);
                        }
                    }
                if (s->guide_x >= 0) {
                    int x = scale(s->guide_x, d);
                    fill(dc, {x, 0, x + 1, r.bottom}, t.accent);
                }
                if (s->guide_y >= 0) {
                    int y = scale(s->guide_y, d);
                    fill(dc, {0, y, r.right, y + 1}, t.accent);
                }
            }
        });
        return 0;
    }
    case WM_LBUTTONDOWN:
        if (s->editing) {
            POINT p{GET_X_LPARAM(l), GET_Y_LPARAM(l)};
            for (auto it = s->doc.nodes.rbegin(); it != s->doc.nodes.rend(); ++it) {
                auto b = box_rect(preview_box(*s, *it));
                InflateRect(&b, 4, 4);
                if (PtInRect(&b, p)) {
                    begin_drag(*s, it->id, p);
                    return 0;
                }
            }
            SetFocus(h);
            select_node(*s, 0);
        }
        return 0;
    case WM_MOUSEMOVE:
        if (s->drag && GetCapture() == h) {
            auto n = s->doc.find(s->selected);
            if (!n)
                return 0;
            auto d = window_dpi(h);
            auto b = s->original;
            int dx = dip(GET_X_LPARAM(l) - s->start.x, d), dy = dip(GET_Y_LPARAM(l) - s->start.y, d);
            if (s->resize) {
                b.width += dx;
                b.height += dy;
            } else {
                b.x += dx;
                b.y += dy;
            }
            if (!s->resize && s->selection.ids().size() == 1) {
                auto snap = design_snap(s->doc, s->selection, b);
                b = snap.bounds;
                if (!n->parent)
                    guides(*s, snap.vertical, snap.horizontal);
                else
                    guides(*s, -1, -1);
            } else {
                b = s->doc.fit(b, 4, n->parent, n->slot);
                guides(*s, -1, -1);
            }
            if (!s->resize && s->selection.ids().size() > 1) {
                auto next = s->doc;
                if (design_move(next, s->selection, b.x - n->bounds.x, b.y - n->bounds.y)) {
                    if (!s->recorded) {
                        s->history.record(s->doc);
                        s->recorded = true;
                    }
                    s->doc = std::move(next);
                    place_preview(*s);
                }
                return 0;
            }
            if (!(b == n->bounds)) {
                auto candidate = *n;
                candidate.bounds = b;
                if (!s->doc.valid(candidate))
                    return 0;
                if (s->resize && design_container_kind(n->kind)) {
                    auto doc = s->doc;
                    doc.find(n->id)->bounds = b;
                    if (!doc.valid_all())
                        return 0;
                }
                if (!s->recorded) {
                    s->history.record(s->doc);
                    s->recorded = true;
                }
                auto old = box_rect(preview_box(*s, *n));
                n->bounds = b;
                auto local = pixel_box(*n, d);
                if (auto child = preview_handle(*s, n->id)) {
                    LiveLayoutScope live(true);
                    place(child, local.x, local.y, local.width, local.height);
                }
                auto next = box_rect(preview_box(*s, *n));
                InflateRect(&old, 4, 4);
                InflateRect(&next, 4, 4);
                InvalidateRect(h, &old, FALSE);
                InvalidateRect(h, &next, FALSE);
            }
            return 0;
        }
        break;
    case WM_LBUTTONUP:
    case WM_CAPTURECHANGED:
    case WM_CANCELMODE:
        finish_drag(*s);
        return 0;
    case WM_MOUSEWHEEL:
    case WM_MOUSEHWHEEL:
        return SendMessageW(s->page, m, w, l);
    case WM_GETDLGCODE:
        return DLGC_WANTARROWS;
    case WM_KEYDOWN:
        if (s->editing) {
            if (GetKeyState(VK_CONTROL) < 0 && (w == 'A' || w == 'C' || w == 'V' || w == 'D')) {
                SendMessageW(s->page, WM_COMMAND,
                             MAKEWPARAM(w == 'A'   ? 80
                                        : w == 'C' ? 81
                                        : w == 'V' ? 82
                                                   : 83,
                                        BN_CLICKED),
                             0);
                return 0;
            }
            if (w == VK_DELETE) {
                SendMessageW(s->page, WM_COMMAND, MAKEWPARAM(delete_id, BN_CLICKED), 0);
                return 0;
            }
            if (GetKeyState(VK_CONTROL) < 0 && (w == 'Z' || w == 'Y')) {
                SendMessageW(s->page, WM_COMMAND, MAKEWPARAM(w == 'Z' ? undo_id : redo_id, BN_CLICKED), 0);
                return 0;
            }
            auto n = s->doc.find(s->selected);
            if (n && (w == VK_LEFT || w == VK_RIGHT || w == VK_UP || w == VK_DOWN)) {
                auto next = s->doc;
                if (design_move(next, s->selection,
                                w == VK_LEFT    ? -4
                                : w == VK_RIGHT ? 4
                                                : 0,
                                w == VK_UP     ? -4
                                : w == VK_DOWN ? 4
                                               : 0)) {
                    s->history.record(s->doc);
                    s->doc = std::move(next);
                    place_preview(*s);
                    sync_fields(*s);
                }
                return 0;
            }
        }
        break;
    case WM_CTLCOLORSTATIC: {
        auto dc = reinterpret_cast<HDC>(w);
        auto t = theme_for_window(h);
        SetTextColor(dc, t.text);
        SetBkColor(dc, t.surface);
        SetDCBrushColor(dc, t.surface);
        return reinterpret_cast<LRESULT>(GetStockObject(DC_BRUSH));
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

std::wstring choose_file(HWND owner, bool save, bool cpp, bool project = false) {
    wchar_t path[32768]{};
    OPENFILENAMEW of{};
    of.lStructSize = sizeof(of);
    of.hwndOwner = owner;
    of.lpstrFile = path;
    of.nMaxFile = static_cast<DWORD>(std::size(path));
    of.lpstrFilter = project ? L"Nombre del proyecto (*.gdip)\0*.gdip\0Todos\0*.*\0"
                     : cpp   ? L"Código C++ (*.cpp)\0*.cpp\0Todos\0*.*\0"
                             : L"Diseño GDI (*.gdid)\0*.gdid\0Todos\0*.*\0";
    of.lpstrDefExt = project ? L"gdip" : cpp ? L"cpp" : L"gdid";
    of.Flags =
        OFN_EXPLORER | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR | (save ? OFN_OVERWRITEPROMPT : OFN_FILEMUSTEXIST);
    return (save ? GetSaveFileNameW(&of) : GetOpenFileNameW(&of)) ? path : L"";
}

std::string utf8(const std::wstring &s) {
    if (s.empty())
        return {};
    int n = WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, s.data(), int(s.size()), nullptr, 0, nullptr,
                                nullptr);
    if (n <= 0)
        return {};
    std::string r(n, '\0');
    if (!WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, s.data(), int(s.size()), r.data(), n, nullptr,
                             nullptr))
        return {};
    return r;
}

std::wstring from_utf8(const std::string &s) {
    if (s.empty())
        return {};
    int n = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, s.data(), int(s.size()), nullptr, 0);
    if (n <= 0)
        return {};
    std::wstring r(n, L'\0');
    if (!MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, s.data(), int(s.size()), r.data(), n))
        return {};
    return r;
}

void file_action(Designer &s, int id) {
    try {
        bool save = id != open_id, cpp = id == export_id;
        auto path = choose_file(s.page, save, cpp);
        if (path.empty())
            return;
        if (save) {
            s.workspace.windows[s.workspace.active].document = s.doc;
            auto content = cpp                              ? export_design_cpp(s.doc)
                           : s.workspace.windows.size() > 1 ? save_design_workspace(s.workspace)
                                                            : save_design(s.doc);
            if (content.empty()) {
                status(s, L"El documento no es válido.");
                return;
            }
            if (!cpp)
                content += L"\n" + save_dock(s.dock);
            auto bytes = utf8(content);
            std::ofstream out(std::filesystem::path(path), std::ios::binary | std::ios::trunc);
            out.write(bytes.data(), static_cast<std::streamsize>(bytes.size()));
            out.close();
            status(s, out && !bytes.empty() ? L"Archivo guardado." : L"No se pudo escribir el archivo.");
        } else {
            std::ifstream in(std::filesystem::path(path), std::ios::binary | std::ios::ate);
            auto len = in.tellg();
            if (!in || len < 0 || len > 16000000) {
                status(s, L"Archivo inválido o demasiado grande.");
                return;
            }
            std::string bytes(static_cast<std::size_t>(len), '\0');
            in.seekg(0);
            in.read(bytes.data(), static_cast<std::streamsize>(bytes.size()));
            if (!in) {
                status(s, L"No se pudo leer el archivo.");
                return;
            }
            auto content = from_utf8(bytes);
            auto pos = content.rfind(L"\nGDI-DOCK ");
            DockLayoutModel dock = s.dock;
            if (pos != std::wstring::npos) {
                if (!load_dock(content.substr(pos + 1), dock)) {
                    status(s, L"Distribución inválida.");
                    return;
                }
                content.resize(pos);
            }
            DesignWorkspace next;
            if (!load_design_workspace(content, next)) {
                DesignDocument doc;
                if (!load_design(content, doc) || !next.add(L"Ventana 1", std::move(doc))) {
                    status(s, L"Formato de diseño inválido.");
                    return;
                }
            }
            s.workspace = std::move(next);
            s.doc = s.workspace.windows[s.workspace.active].document;
            s.history = DesignHistory{};
            s.window_histories = {};
            s.selection.clear();
            s.dock = dock;
            s.selected = 0;
            refresh_document(s);
            status(s, L"Proyecto cargado: " + std::to_wstring(s.workspace.windows.size()) + L" ventana(s).");
        }
    } catch (...) {
        status(s, L"Error de acceso al archivo.");
    }
}

void project_action(Designer &s) {
    try {
        auto path = choose_file(s.page, true, true, true);
        if (path.empty())
            return;
        auto dir = std::filesystem::path(path);
        dir.replace_extension(L"");
        dir += L"-project";
        s.workspace.windows[s.workspace.active].document = s.doc;
        auto files = export_multiwindow_project(s.workspace, std::filesystem::path(path).stem().wstring());
        if (files.empty()) {
            status(s, L"No se pudo generar el proyecto.");
            return;
        }
        if (!std::filesystem::create_directory(dir)) {
            status(s, L"La carpeta del proyecto ya existe; elige otro nombre.");
            return;
        }
        for (auto &file : files) {
            auto dest = dir / std::filesystem::path(file.path);
            std::filesystem::create_directories(dest.parent_path());
            auto bytes = utf8(file.content);
            std::ofstream out(dest, std::ios::binary | std::ios::trunc);
            out.write(bytes.data(), static_cast<std::streamsize>(bytes.size()));
            out.close();
            if (!out || bytes.empty()) {
                status(s, L"Exportación incompleta en " + dir.wstring());
                return;
            }
        }
        status(s, L"Proyecto exportado: " + dir.wstring());
    } catch (...) {
        status(s, L"Error de exportación. La carpeta nueva puede contener archivos parciales.");
    }
}

void edit_action(Designer &s, int id) {
    if (!s.editing)
        return;
    try {
        if (id == 80) {
            s.selection.all(s.doc);
            s.selected = s.selection.primary();
            sync_selector(s);
            InvalidateRect(s.canvas, nullptr, FALSE);
            status(s, L"Selección completa.");
            return;
        }
        if (id == 81) {
            DesignDocument copy = s.doc;
            copy.nodes = design_copy(s.doc, s.selection);
            status(s, !copy.nodes.empty() && detail::copy_clipboard_text(s.page, save_design(copy))
                          ? L"Componentes copiados."
                          : L"No hay componentes para copiar.");
            return;
        }
        auto next = s.doc;
        auto sel = s.selection;
        bool ok = false;
        if (id == 82) {
            std::wstring text;
            DesignDocument copy;
            if (detail::read_clipboard_text(s.page, text) && load_design(text, copy))
                ok = design_paste(next, sel, copy.nodes);
        } else if (id == 83)
            ok = design_paste(next, sel, design_copy(s.doc, s.selection));
        else if (id == 84 || id == 85)
            ok = design_order(next, sel, id == 84);
        else if (id >= 86 && id <= 93)
            ok = design_align(next, sel, static_cast<DesignAlign>(id - 86));
        else if (id == 94 || id == 95)
            ok = design_group(next, sel, id == 94);
        else if (id >= 96 && id <= 99)
            ok = design_anchors(next, sel,
                                id == 96   ? AnchorLeft | AnchorTop
                                : id == 97 ? AnchorRight | AnchorBottom
                                : id == 98 ? AnchorLeft | AnchorTop | AnchorRight | AnchorBottom
                                           : 0);
        else if (id == delete_id) {
            ok = design_delete(next, sel);
            sel.clear();
        }
        if (ok) {
            s.history.record(s.doc);
            s.doc = std::move(next);
            s.selection = std::move(sel);
            s.selected = s.selection.primary();
            refresh_document(s);
            status(s, L"Edición aplicada.");
        } else
            status(s, L"Operación no aplicable a esta selección.");
    } catch (...) {
        status(s, L"No se pudo completar la edición.");
    }
}

void parent_action(Designer &s) {
    if (!s.editing)
        return;
    auto n = s.doc.find(s.selected);
    if (!n || s.selection.ids().size() != 1) {
        status(s, L"Selecciona un componente para cambiar su contenedor.");
        return;
    }
    try {
        struct Choice {
            unsigned parent;
            int slot;
            std::wstring label;
        };

        std::vector<Choice> choices{{0, 0, L"Raíz del lienzo"}};
        for (auto &candidate : s.doc.nodes) {
            if (candidate.id == n->id || !design_container_kind(candidate.kind) ||
                s.doc.descendant(candidate.id, n->id))
                continue;
            for (int slot = 0; slot < 2; ++slot) {
                auto area = s.doc.extent(candidate.id, slot);
                if (area.width < n->bounds.width || area.height < n->bounds.height)
                    continue;
                choices.push_back({candidate.id, slot,
                                   std::to_wstring(candidate.id) + L" · " + design_kinds[candidate.kind] +
                                       L" / panel " + std::to_wstring(slot + 1)});
            }
        }
        std::vector<PopupItem> items;
        for (std::size_t i = 0; i < choices.size(); ++i) {
            auto &c = choices[i];
            items.push_back(
                {unsigned(1000 + i), c.label.c_str(), true, c.parent == n->parent && c.slot == n->slot});
        }
        auto id = popup_menu(s.actions[8], items.data(), int(items.size()));
        if (id < 1000 || id - 1000 >= choices.size())
            return;
        auto &c = choices[id - 1000];
        if (c.parent == n->parent && c.slot == n->slot)
            return;
        auto next = s.doc;
        if (!next.reparent(s.selected, c.parent, c.slot)) {
            status(s, L"No cabe en el contenedor.");
            return;
        }
        s.history.record(s.doc);
        s.doc = std::move(next);
        refresh_document(s);
        status(s, L"Jerarquía actualizada; coordenadas relativas al panel.");
    } catch (...) {
        status(s, L"No se pudo cambiar el contenedor.");
    }
}

static_assert(component_catalog_count == design_kind_count);

template <std::size_t I> void picker_glyph(HDC dc, RECT b, COLORREF ink, COLORREF paper) {
    draw_ui_glyph(dc, (b.left + b.right) / 2, (b.top + b.bottom) / 2,
                  std::min(b.right - b.left, b.bottom - b.top), static_cast<Glyph>(I), ink, paper);
}

template <std::size_t... I> constexpr auto picker_glyphs(std::index_sequence<I...>) {
    return std::array<PopupIconPainter, sizeof...(I)>{&picker_glyph<I>...};
}

inline constexpr auto glyph_painters =
    picker_glyphs(std::make_index_sequence<static_cast<std::size_t>(Glyph::Count)>{});

void component_reference(Designer &s) {
    auto n = s.doc.find(s.selected);
    if (!n)
        return;
    auto &e = component_catalog[n->kind];
    std::wstring text = L"Cabecera: " + std::wstring(e.headers) + L"\nAPI: " + e.api + L"\n\nDimensiones: " +
                        e.dimensions + L"\n\nEventos: " + e.events + L"\n\nPropiedades: " + e.properties;
    DialogConfig cfg;
    cfg.title = L"Referencia del componente";
    cfg.subtitle = e.name;
    cfg.message = text.c_str();
    show_dialog(GetAncestor(s.page, GA_ROOT), cfg);
}

void icon_action(Designer &s) {
    if (!s.editing)
        return;
    auto n = s.doc.find(s.selected);
    if (!n || n->kind != 0) {
        status(s, L"Selecciona un botón para asignarle un icono.");
        return;
    }
    try {
        std::vector<PopupItem> icons;
        icons.push_back({1000, L"Sin icono", true, n->glyph < 0});
        for (int i = 0; i < int(Glyph::Count); ++i)
            icons.push_back({unsigned(1001 + i), glyph_name(static_cast<Glyph>(i)), true, n->glyph == i,
                             glyph_painters[i]});
        auto id = popup_menu(s.tools[4], icons.data(), int(icons.size()));
        if (!id)
            return;
        int glyph = id == 1000 ? -1 : int(id) - 1001;
        if (glyph == n->glyph)
            return;
        s.history.record(s.doc);
        n->glyph = glyph;
        refresh_document(s);
        status(s, L"Icono actualizado.");
    } catch (...) {
        status(s, L"No se pudo abrir el catálogo de iconos.");
    }
}

void fonts(Designer &s) {
    auto f = GdiOwner<HFONT>(create_font(window_dpi(s.page)));
    if (!f)
        return;
    for (auto h : s.palette)
        if (h)
            SendMessageW(h, WM_SETFONT, reinterpret_cast<WPARAM>(f.get()), FALSE);
    for (auto h : s.actions)
        if (h)
            SendMessageW(h, WM_SETFONT, reinterpret_cast<WPARAM>(f.get()), FALSE);
    for (auto h : s.tools)
        if (h)
            SendMessageW(h, WM_SETFONT, reinterpret_cast<WPARAM>(f.get()), FALSE);
    for (auto h : s.fields)
        if (h)
            SendMessageW(h, WM_SETFONT, reinterpret_cast<WPARAM>(f.get()), FALSE);
    auto pf = GdiOwner<HFONT>(create_font(window_dpi(s.canvas)));
    if (pf) {
        for (auto h : s.controls)
            if (h)
                SendMessageW(h, WM_SETFONT, reinterpret_cast<WPARAM>(pf.get()), FALSE);
        s.preview_font = std::move(pf);
    }
    for (auto h : {s.selector, s.preview, s.inspector, s.category})
        if (h)
            SendMessageW(h, WM_SETFONT, reinterpret_cast<WPARAM>(f.get()), FALSE);
    s.font = std::move(f);
}

void switch_window(Designer &s, std::size_t index) {
    if (index >= s.workspace.windows.size() || index == s.workspace.active)
        return;
    finish_drag(s);
    auto old = s.workspace.active;
    s.workspace.windows[old].document = s.doc;
    s.window_histories[old] = std::move(s.history);
    s.workspace.active = index;
    s.doc = s.workspace.windows[index].document;
    s.history = std::move(s.window_histories[index]);
    s.selection.clear();
    s.selected = 0;
    refresh_document(s);
    status(s, L"Ventana activa: " + s.workspace.windows[index].title);
}

void window_action(Designer &s) {
    if (!s.editing)
        return;
    try {
        std::vector<PopupItem> items;
        items.reserve(s.workspace.windows.size() + 3);
        for (std::size_t i = 0; i < s.workspace.windows.size(); ++i)
            items.push_back(
                {unsigned(2000 + i), s.workspace.windows[i].title.c_str(), true, i == s.workspace.active});
        items.push_back({0, nullptr});
        items.push_back({2100, L"Añadir ventana", s.workspace.windows.size() < DesignWorkspace::max_windows});
        items.push_back({2101, L"Eliminar ventana activa", s.workspace.windows.size() > 1});
        auto choice = popup_menu(s.actions[8], items.data(), int(items.size()));
        if (choice >= 2000 && choice < 2000 + s.workspace.windows.size()) {
            switch_window(s, choice - 2000);
            return;
        }
        if (choice == 2100) {
            finish_drag(s);
            auto old = s.workspace.active;
            s.workspace.windows[old].document = s.doc;
            DesignDocument next;
            next.width = 480;
            next.height = 340;
            unsigned serial = 1;
            std::wstring title;
            do {
                title = L"Ventana " + std::to_wstring(serial++);
            } while (std::any_of(s.workspace.windows.begin(), s.workspace.windows.end(),
                                 [&](auto &w) { return w.title == title; }));
            if (s.workspace.add(title, std::move(next))) {
                s.window_histories[old] = std::move(s.history);
                s.history = DesignHistory{};
                s.doc = s.workspace.windows[s.workspace.active].document;
                s.selection.clear();
                s.selected = 0;
                refresh_document(s);
                status(s, L"Ventana añadida: " + title);
            }
        } else if (choice == 2101) {
            DialogConfig cfg;
            cfg.title = L"Eliminar ventana";
            cfg.message = L"Se eliminarán los componentes de la ventana activa.";
            cfg.kind = DialogKind::Confirmation;
            if (show_dialog(s.page, cfg) != DialogResult::Accepted)
                return;
            auto index = s.workspace.active;
            if (s.workspace.erase(index)) {
                for (std::size_t i = index; i + 1 < s.window_histories.size(); ++i)
                    s.window_histories[i] = std::move(s.window_histories[i + 1]);
                s.window_histories.back() = DesignHistory{};
                s.history = std::move(s.window_histories[s.workspace.active]);
                s.doc = s.workspace.windows[s.workspace.active].document;
                s.selection.clear();
                s.selected = 0;
                refresh_document(s);
                status(s, L"Ventana eliminada.");
            }
        }
    } catch (...) {
        status(s, L"No se pudo modificar el proyecto.");
    }
}

void set_zoom(Designer &s, unsigned zoom) {
    if (!s.canvas || zoom == s.zoom)
        return;
    finish_drag(s);
    s.zoom = zoom;
    if (zoom == 100)
        detail::clear_preview_dpi(s.canvas);
    else
        detail::set_preview_dpi(s.canvas, design_zoom_dpi(window_dpi(s.page), zoom));
    fonts(s);
    rebuild(s);
    s.horizontal.set_position(0);
    s.vertical.set_position(0);
    layout(s);
    status(s, L"Zoom del lienzo: " + std::to_wstring(zoom) + L" % · coordenadas DIP conservadas.");
}

LRESULT CALLBACK design_viewport_proc(HWND h, UINT m, WPARAM w, LPARAM l) {
    if (m == WM_ERASEBKGND)
        return 1;
    if (m == WM_PAINT) {
        PaintScope p(h);
        if (p.dc())
            fill(p.dc(), p.dirty(), theme_for_window(h).background);
        return 0;
    }
    if (m == WM_MOUSEWHEEL || m == WM_MOUSEHWHEEL)
        return SendMessageW(GetParent(h), m, w, l);
    if (m == gdi_engine_theme_changed()) {
        InvalidateRect(h, nullptr, FALSE);
        return 0;
    }
    return DefWindowProcW(h, m, w, l);
}

LRESULT CALLBACK designer_proc(HWND h, UINT m, WPARAM w, LPARAM l) {
    auto s = reinterpret_cast<Designer *>(GetWindowLongPtrW(h, GWLP_USERDATA));
    if (m == WM_NCCREATE) {
        s = static_cast<Designer *>(reinterpret_cast<CREATESTRUCTW *>(l)->lpCreateParams);
        SetWindowLongPtrW(h, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(s));
        s->page = h;
    }
    if (!s)
        return DefWindowProcW(h, m, w, l);
    switch (m) {
    case WM_CREATE: {
        WNDCLASSW wc{};
        wc.lpfnWndProc = canvas_proc;
        wc.hInstance = GetModuleHandleW(nullptr);
        wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
        wc.lpszClassName = L"GDI.Studio.Designer.Canvas";
        if (!RegisterClassW(&wc) && GetLastError() != ERROR_CLASS_ALREADY_EXISTS)
            return -1;
        WNDCLASSW view{};
        view.lpfnWndProc = design_viewport_proc;
        view.hInstance = wc.hInstance;
        view.lpszClassName = L"GDI.Studio.Designer.Viewport";
        if (!RegisterClassW(&view) && GetLastError() != ERROR_CLASS_ALREADY_EXISTS)
            return -1;
        s->viewport = CreateWindowExW(WS_EX_CONTROLPARENT, view.lpszClassName, L"Área visible",
                                      WS_CHILD | WS_VISIBLE | WS_CLIPCHILDREN | WS_CLIPSIBLINGS, 0, 0, 1, 1,
                                      h, nullptr, wc.hInstance, nullptr);
        if (!s->viewport || !s->horizontal.create(h, 110, Axis::Horizontal) ||
            !s->vertical.create(h, 111, Axis::Vertical))
            return -1;
        s->canvas = CreateWindowExW(WS_EX_CONTROLPARENT, wc.lpszClassName, L"Vista previa del diseño",
                                    WS_CHILD | WS_VISIBLE | WS_CLIPCHILDREN | WS_TABSTOP, 0, 0, 1, 1,
                                    s->viewport, nullptr, wc.hInstance, s);
        if (!s->canvas)
            return -1;
        set_container_background(s->canvas, theme_for_window(h).surface);
        s->category = create_dropdown(h, category_id, design_groups, design_group_count, 0);
        if (!s->category)
            return -1;
        for (int i = 0; i < design_group_size; ++i) {
            s->palette[i] = create_action_button(h, add_base + i, design_kinds[i]);
            if (s->palette[i])
                SetWindowSubclass(s->palette[i], palette_proc, 0x5910, reinterpret_cast<DWORD_PTR>(s));
        }
        s->actions[0] = create_action_button(h, apply_id, L"Aplicar propiedades");
        s->actions[1] = create_action_button(h, delete_id, L"Eliminar");
        const int ids[] = {undo_id, redo_id, save_id, open_id, export_id, copy_id, reset_dock_id, 52};
        const wchar_t *names[] = {L"Deshacer",    L"Rehacer",    L"Guardar",      L"Abrir",
                                  L"C++ archivo", L"Copiar C++", L"Herramientas", L"Nuevo"};
        for (int i = 0; i < 8; ++i)
            s->actions[i + 2] = create_action_button(h, ids[i], names[i]);
        for (int i = 0; i < 6; ++i)
            s->fields[i] = create_input(h, field_base + i, L"", i > 0);
        s->preview = create_toggle(h, preview_id, L"Vista real", false);
        s->inspector = create_toggle(h, inspector_id, L"Límites", true);
        const wchar_t *tool_names[] = {L"Selección",  L"Alinear", L"Anclajes",
                                       L"Plantillas", L"Icono",   L"Exportar proyecto C++"};
        for (int i = 0; i < 6; ++i) {
            s->tools[i] = create_action_button(h, 120 + i, tool_names[i]);
            if (!s->tools[i])
                return -1;
        }
        if (!s->preview || !s->inspector)
            return -1;
        for (auto a : s->palette)
            if (!a)
                return -1;
        for (auto a : s->actions)
            if (!a)
                return -1;
        for (auto a : s->fields)
            if (!a)
                return -1;
        fonts(*s);
        refresh_document(*s);
        return s->selector ? 0 : -1;
    }
    case WM_NOTIFY: {
        auto n = reinterpret_cast<NMHDR *>(l);
        if (n && n->code == GDI_ENGINE_SCROLL_CHANGED &&
            (n->hwndFrom == s->horizontal.hwnd() || n->hwndFrom == s->vertical.hwnd())) {
            RECT view{};
            GetClientRect(s->viewport, &view);
            auto d = window_dpi(s->canvas);
            int cw = scale(s->doc.width, d), ch = scale(s->doc.height, d);
            place(s->canvas, std::max(0, int(view.right) - cw) / 2 - s->horizontal.position(),
                  std::max(0, int(view.bottom) - ch) / 2 - s->vertical.position(), cw, ch);
            return 0;
        }
        break;
    }
    case WM_MOUSEWHEEL:
    case WM_MOUSEHWHEEL: {
        if (m == WM_MOUSEWHEEL && (GET_KEYSTATE_WPARAM(w) & MK_CONTROL)) {
            int i = 0;
            while (i < 5 && design_zoom_levels[i] < s->zoom)
                ++i;
            set_zoom(*s, design_zoom_levels[std::clamp(i + (GET_WHEEL_DELTA_WPARAM(w) > 0 ? 1 : -1), 0, 5)]);
            return 0;
        }
        auto &bar =
            (m == WM_MOUSEHWHEEL || (GET_KEYSTATE_WPARAM(w) & MK_SHIFT)) ? s->horizontal : s->vertical;
        if (bar.wheel(GET_WHEEL_DELTA_WPARAM(w), m == WM_MOUSEHWHEEL))
            return 0;
        break;
    }
    case WM_SIZE:
        layout(*s);
        return 0;
    case WM_DPICHANGED_AFTERPARENT:
        if (s->zoom != 100)
            detail::set_preview_dpi(s->canvas, design_zoom_dpi(window_dpi(h), s->zoom));
        fonts(*s);
        rebuild(*s);
        layout(*s);
        return 0;
    case WM_ERASEBKGND:
        return 1;
    case WM_PAINT: {
        PaintScope p(h);
        paint_frame(h, p.dc(), [&](HDC dc) {
            RECT r{};
            GetClientRect(h, &r);
            auto d = window_dpi(h);
            auto t = theme_for_window(h);
            fill(dc, r, t.background);
            auto left = s->dock.role_panel(s->dock_bounds, 0), center = s->dock.panel(s->dock_bounds, 1),
                 right = s->dock.role_panel(s->dock_bounds, 2), bottom = s->dock.panel(s->dock_bounds, 3);
            DrawContext c(dc, d, t);
            for (auto b : {left, center, right, bottom}) {
                auto a = box_rect(b);
                if (a.right > a.left && a.bottom > a.top)
                    paint_rounded_frame(dc, a, scale(4, d), t.background, t.background, t.border);
            }
            auto title = [&](Box b, const wchar_t *text) {
                if (b.width <= 0 || b.height <= 0)
                    return;
                c.text({b.x + scale(6, d), b.y, b.x + b.width - scale(6, d), b.y + scale(26, d)}, text,
                       s->font.get(), t.text);
            };
            title(left, L"Componentes · 70 tipos");
            auto canvas_title =
                s->workspace.windows[s->workspace.active].title + L" · " + std::to_wstring(s->zoom) + L" %";
            title(center, canvas_title.c_str());
            title(right, L"Propiedades");
            title(bottom, L"Estado / diagnóstico");
            const wchar_t *labels[] = {L"Texto",       L"X (DIP)",    L"Y (DIP)",
                                       L"Ancho (DIP)", L"Alto (DIP)", L"Valor 0–100"};
            if (right.width > 0)
                for (int i = 0; i < 6; ++i)
                    c.text({right.x + scale(6, d), right.y + scale(60 + i * 52, d),
                            right.x + right.width - scale(5, d), right.y + scale(78 + i * 52, d)},
                           labels[i], s->font.get(), t.muted);
            if (bottom.height > 0)
                c.text({bottom.x + scale(8, d), bottom.y + scale(28, d),
                        bottom.x + bottom.width - scale(8, d), bottom.y + bottom.height},
                       s->status.c_str(), s->font.get(), t.muted, DT_WORDBREAK | DT_NOPREFIX);
        });
        return 0;
    }
    case WM_LBUTTONDOWN: {
        POINT p{GET_X_LPARAM(l), GET_Y_LPARAM(l)};
        auto left = s->dock.panel(s->dock_bounds, 0), right = s->dock.panel(s->dock_bounds, 2),
             bottom = s->dock.panel(s->dock_bounds, 3);
        int n = scale(6, window_dpi(h));
        if (std::abs(p.x - (left.x + left.width)) <= n)
            s->dock_drag = 0;
        else if (std::abs(p.x - right.x) <= n)
            s->dock_drag = 2;
        else if (std::abs(p.y - bottom.y) <= n)
            s->dock_drag = 3;
        if (s->dock_drag >= 0)
            SetCapture(h);
        return 0;
    }
    case WM_MOUSEMOVE:
        if (s->dock_drag >= 0 && GetCapture() == h) {
            auto b = s->dock_bounds;
            const auto old = s->dock;
            int x = GET_X_LPARAM(l), y = GET_Y_LPARAM(l);
            if (s->dock_drag == 0)
                s->dock.left = std::clamp((x - b.x) * 1000 / std::max(1, b.width), 120, 300);
            if (s->dock_drag == 2)
                s->dock.right = std::clamp((b.x + b.width - x) * 1000 / std::max(1, b.width), 180, 350);
            if (s->dock_drag == 3)
                s->dock.bottom = std::clamp((b.y + b.height - y) * 1000 / std::max(1, b.height), 80, 300);
            if (old.left != s->dock.left || old.right != s->dock.right || old.bottom != s->dock.bottom)
                layout(*s);
            return 0;
        }
        break;
    case WM_LBUTTONUP:
    case WM_CAPTURECHANGED:
    case WM_CANCELMODE:
        s->dock_drag = -1;
        if (GetCapture() == h)
            ReleaseCapture();
        return 0;
    case WM_COMMAND: {
        int id = LOWORD(w), code = HIWORD(w);
        if (id == category_id && code == CBN_SELCHANGE) {
            s->group = std::clamp(dropdown_value(s->category), 0, design_group_count - 1);
            for (int i = 0; i < design_group_size; ++i)
                SetWindowTextW(s->palette[i], s->group * design_group_size + i < design_kind_count
                                                  ? design_kinds[s->group * design_group_size + i]
                                                  : L"");
            layout(*s);
            return 0;
        }
        if (id == select_id && code == CBN_SELCHANGE) {
            int i = dropdown_value(s->selector);
            if (i >= 0 && i < int(s->selector_ids.size()))
                select_node(*s, s->selector_ids[i]);
            return 0;
        }
        if (code != BN_CLICKED)
            return 0;
        if (id >= add_base && id < add_base + design_group_size) {
            add_node(*s, s->group * design_group_size + id - add_base);
            return 0;
        }
        if (id == preview_id) {
            s->editing = !toggle_value(s->preview);
            for (auto a : s->palette)
                EnableWindow(a, s->editing);
            EnableWindow(s->selector, s->editing && !s->doc.nodes.empty());
            sync_fields(*s);
            rebuild(*s);
            status(*s, s->editing
                           ? L"Modo edición."
                           : L"Vista interactiva: prueba los controles reales; no cambia el documento.");
            return 0;
        }
        if (id == inspector_id) {
            s->overlay = toggle_value(s->inspector);
            InvalidateRect(s->canvas, nullptr, FALSE);
            return 0;
        }
        if (id == save_id || id == open_id || id == export_id) {
            file_action(*s, id);
            return 0;
        }
        if (id == copy_id) {
            status(*s, detail::copy_clipboard_text(h, export_design_cpp(s->doc)) ? L"Código C++ copiado."
                                                                                 : L"No se pudo copiar.");
            return 0;
        }
        if (id >= 80 && id <= 99) {
            edit_action(*s, id);
            return 0;
        }
        if (id >= 120 && id <= 125) {
            if (id == 124) {
                icon_action(*s);
                return 0;
            }
            if (id == 125) {
                project_action(*s);
                return 0;
            }
            PopupItem selection[] = {
                {80, L"Seleccionar todo"}, {81, L"Copiar"},          {82, L"Pegar"},   {83, L"Duplicar"},
                {84, L"Traer al frente"},  {85, L"Enviar al fondo"}, {94, L"Agrupar"}, {95, L"Desagrupar"}};
            PopupItem alignment[] = {{86, L"Izquierda"},
                                     {87, L"Derecha"},
                                     {88, L"Arriba"},
                                     {89, L"Abajo"},
                                     {90, L"Centrar horizontal"},
                                     {91, L"Centrar vertical"},
                                     {92, L"Distribuir horizontal"},
                                     {93, L"Distribuir vertical"}};
            PopupItem anchors[] = {
                {96, L"Arriba e izquierda"}, {97, L"Abajo y derecha"}, {98, L"Estirar"}, {99, L"Centrar"}};
            PopupItem templates[] = {{75, L"Configuración"}, {76, L"Telemetría"}, {77, L"Inventario"}};
            auto action = id == 120   ? popup_menu(s->tools[0], selection, int(std::size(selection)))
                          : id == 121 ? popup_menu(s->tools[1], alignment, int(std::size(alignment)))
                          : id == 122 ? popup_menu(s->tools[2], anchors, int(std::size(anchors)))
                                      : popup_menu(s->tools[3], templates, int(std::size(templates)));
            if (action >= 75 && action <= 77 && s->editing) {
                s->history.record(s->doc);
                s->doc = design_template(static_cast<DesignTemplate>(action - 75));
                s->selection.clear();
                s->selected = 0;
                refresh_document(*s);
                status(*s, L"Plantilla cargada; puedes deshacer.");
            } else if (action >= 80 && action <= 99)
                edit_action(*s, int(action));
            return 0;
        }
        if (id == reset_dock_id) {
            PopupItem templates[] = {{75, L"Configuración"}, {76, L"Telemetría"}, {77, L"Inventario"}};
            PopupItem editing[] = {{80, L"Seleccionar todo (Ctrl+A)"},
                                   {81, L"Copiar (Ctrl+C)"},
                                   {82, L"Pegar (Ctrl+V)"},
                                   {83, L"Duplicar (Ctrl+D)"},
                                   {84, L"Traer al frente"},
                                   {85, L"Enviar al fondo"},
                                   {86, L"Alinear izquierda"},
                                   {87, L"Alinear derecha"},
                                   {88, L"Alinear arriba"},
                                   {89, L"Alinear abajo"},
                                   {90, L"Centrar horizontal"},
                                   {91, L"Centrar vertical"},
                                   {92, L"Distribuir horizontal"},
                                   {93, L"Distribuir vertical"},
                                   {0, nullptr},
                                   {94, L"Agrupar"},
                                   {95, L"Desagrupar"},
                                   {0, nullptr},
                                   {96, L"Anclar arriba e izquierda"},
                                   {97, L"Anclar abajo y derecha"},
                                   {98, L"Estirar con ventana"},
                                   {99, L"Centrar con ventana"}};
            PopupItem zooms[] = {
                {130, L"50 %", true, s->zoom == 50},   {131, L"75 %", true, s->zoom == 75},
                {132, L"100 %", true, s->zoom == 100}, {133, L"125 %", true, s->zoom == 125},
                {134, L"150 %", true, s->zoom == 150}, {135, L"200 %", true, s->zoom == 200}};
            PopupItem items[] = {
                {0, L"Zoom del lienzo", true, false, nullptr, zooms, int(std::size(zooms))},
                {1, L"Restaurar paneles"},
                {2, L"Intercambiar laterales"},
                {3, L"Panel izquierdo", true, s->dock.show_left},
                {4, L"Panel derecho", true, s->dock.show_right},
                {5, L"Panel inferior", true, s->dock.show_bottom},
                {0, nullptr},
                {6, L"Lienzo 480 × 340"},
                {7, L"Lienzo 640 × 480"},
                {8, L"Lienzo 800 × 600"},
                {9, L"Lienzo 1024 × 768"},
                {10, L"Lienzo al área disponible"},
                {0, nullptr},
                {0, L"Editar selección", true, false, nullptr, editing, int(std::size(editing))},
                {0, L"Plantillas", true, false, nullptr, templates, int(std::size(templates))},
                {78, L"Icono del botón"},
                {79, L"Exportar proyecto C++"},
                {11, L"Mover a contenedor..."},
                {12, L"Referencia del componente"},
                {13, L"Ventanas del proyecto..."}};
            auto selected = popup_menu(s->actions[8], items, int(std::size(items)));
            if (selected >= 75 && selected <= 77 && s->editing) {
                s->history.record(s->doc);
                s->doc = design_template(static_cast<DesignTemplate>(selected - 75));
                s->selection.clear();
                s->selected = 0;
                refresh_document(*s);
                status(*s, L"Plantilla cargada; puedes deshacer.");
                return 0;
            }
            if (selected >= 130 && selected <= 135) {
                set_zoom(*s, design_zoom_levels[selected - 130]);
                return 0;
            }
            if (selected == 11) {
                parent_action(*s);
                return 0;
            }
            if (selected == 12) {
                component_reference(*s);
                return 0;
            }
            if (selected == 13) {
                window_action(*s);
                return 0;
            }
            if (selected == 78) {
                icon_action(*s);
                return 0;
            }
            if (selected == 79) {
                project_action(*s);
                return 0;
            }
            if (selected >= 80 && selected <= 99) {
                edit_action(*s, int(selected));
                return 0;
            }
            if (selected == 1)
                s->dock = {180, 230, 140, true, true, true, false};
            if (selected == 2)
                s->dock.swap_sides = !s->dock.swap_sides;
            if (selected == 3)
                s->dock.show_left = !s->dock.show_left;
            if (selected == 4)
                s->dock.show_right = !s->dock.show_right;
            if (selected == 5)
                s->dock.show_bottom = !s->dock.show_bottom;
            if (selected >= 6 && selected <= 10 && s->editing) {
                int width = 480, height = 340;
                if (selected == 7) {
                    width = 640;
                    height = 480;
                }
                if (selected == 8) {
                    width = 800;
                    height = 600;
                }
                if (selected == 9) {
                    width = 1024;
                    height = 768;
                }
                if (selected == 10) {
                    auto c = s->dock.panel(s->dock_bounds, 1);
                    auto d = window_dpi(h);
                    width = std::clamp(dip(c.width, d) - 12, 32, 4096);
                    height = std::clamp(dip(c.height, d) - 38, 32, 4096);
                }
                for (const auto &n : s->doc.nodes)
                    if (!n.parent) {
                        width = std::max(width, n.bounds.x + n.bounds.width);
                        height = std::max(height, n.bounds.y + n.bounds.height);
                    }
                if (width != s->doc.width || height != s->doc.height) {
                    s->history.record(s->doc);
                    s->doc.width = width;
                    s->doc.height = height;
                    status(*s,
                           L"Lienzo: " + std::to_wstring(width) + L" × " + std::to_wstring(height) + L" DIP");
                }
            }
            layout(*s);
            return 0;
        }
        if (!s->editing)
            return 0;
        if (id == 52) {
            s->history.record(s->doc);
            s->doc = DesignDocument{};
            s->selection.clear();
            s->doc.width = 480;
            s->doc.height = 340;
            s->selected = 0;
            refresh_document(*s);
            status(*s, L"Documento nuevo.");
            return 0;
        }
        if (id == undo_id || id == redo_id) {
            if (id == undo_id ? s->history.undo(s->doc) : s->history.redo(s->doc)) {
                refresh_document(*s);
                status(*s, L"Historial aplicado.");
            }
            return 0;
        }
        if (id == delete_id) {
            edit_action(*s, id);
            return 0;
        }
        if (id == apply_id) {
            auto n = s->doc.find(s->selected);
            if (!n)
                return 0;
            DesignNode next = *n;
            next.text = window_text(s->fields[0]);
            int vals[5]{};
            for (int i = 0; i < 5; ++i)
                if (!read_numeric_input(s->fields[i + 1], 0, i == 4 ? 100 : 4096, vals[i])) {
                    status(*s, L"Introduce valores numéricos válidos.");
                    return 0;
                }
            next.bounds = {vals[0], vals[1], vals[2], vals[3]};
            next.value = vals[4];
            auto candidate = s->doc;
            *candidate.find(n->id) = std::move(next);
            if (!candidate.valid_all()) {
                status(*s, L"El control y sus hijos deben caber en el contenedor (mínimo 16 DIP).");
                return 0;
            }
            s->history.record(s->doc);
            s->doc = std::move(candidate);
            refresh_document(*s);
            status(*s, L"Propiedades aplicadas.");
            return 0;
        }
        return 0;
    }
    default:
        if (m == gdi_engine_theme_changed()) {
            set_container_background(s->canvas, theme_for_window(h).surface);
            InvalidateRect(h, nullptr, FALSE);
            return 0;
        }
        break;
    }
    return DefWindowProcW(h, m, w, l);
}
}

PagePtr designer(HWND p) {
    return make_page<Designer>(p, L"GDI.Studio.Designer", designer_proc, L"Diseñador visual");
}

bool smoke_designer(HWND h) {
    auto s = reinterpret_cast<Designer *>(GetWindowLongPtrW(h, GWLP_USERDATA));
    if (!s || !s->canvas)
        return false;
    auto old = s->doc;
    s->doc.width = 2048;
    s->doc.height = 2048;
    layout(*s);
    RECT r{};
    GetClientRect(s->canvas, &r);
    auto d = window_dpi(h);
    bool ok = r.right == scale(2048, d) && r.bottom == scale(2048, d) && s->horizontal.maximum() > 0 &&
              s->vertical.maximum() > 0;
    s->horizontal.set_position(scale(64, d));
    s->vertical.set_position(scale(48, d));
    ScrollNotification n{
        {s->horizontal.hwnd(), 110, GDI_ENGINE_SCROLL_CHANGED}, s->horizontal.position(), Axis::Horizontal};
    SendMessageW(h, WM_NOTIFY, 110, reinterpret_cast<LPARAM>(&n));
    RECT pos{};
    GetWindowRect(s->canvas, &pos);
    MapWindowPoints(nullptr, s->viewport, reinterpret_cast<POINT *>(&pos), 2);
    ok = ok && pos.left == -s->horizontal.position() && pos.top == -s->vertical.position();
    s->doc = std::move(old);
    s->horizontal.set_position(0);
    s->vertical.set_position(0);
    layout(*s);
    auto model_width = s->doc.width;
    set_zoom(*s, 150);
    RECT zoomed{};
    GetClientRect(s->canvas, &zoomed);
    ok = ok && zoomed.right == scale(model_width, design_zoom_dpi(window_dpi(h), 150)) &&
         s->doc.width == model_width;
    set_zoom(*s, 100);
    return ok;
}
}
