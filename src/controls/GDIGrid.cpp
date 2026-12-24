#include "detail/GDIClipboard.hpp"
#include "detail/GDISelectionPaint.hpp"
#include "detail/GDINoticeIcon.hpp"
#include "GDIGrid.hpp"
#include "GDITsv.hpp"
#include "GDIInput.hpp"
#include "GDIAdvancedModel.hpp"
#include "GDINumericModel.hpp"
#include "GDIScrollBar.hpp"
#include <windowsx.h>
#include <commctrl.h>
#include <cwchar>
#include <new>
#include <memory>
#include <string>

namespace gdi_engine {
namespace {
constexpr UINT_PTR grid_id = 0x5A2;

struct Grid {
    struct Col {
        wchar_t label[128]{};
        int logical = 0;
    };

    struct Group {
        wchar_t label[128]{};
        int first = 0, count = 0;
    };

    std::unique_ptr<Group[]> groups;
    int group_count = 0;
    std::unique_ptr<Col[]> cols;
    std::array<int, 32> widths{};
    std::array<int, 33> offsets{};
    int n = 0, rows = 0, selected = -1, sort = -1, resize = -1, drag_x = 0, drag_width = 0;
    bool asc = true;
    GridStyle style{};
    GridVisual visual = nullptr;
    int hot = -1;
    RowSelection selection;
    bool multiple = false;
    int anchor = -1, column = 0, cell_anchor_row = -1, cell_anchor_col = -1;
    GridPaste paste = nullptr;
    GridEdit commit = nullptr;
    GridSpec spec = nullptr;
    GridChoicePicker picker = nullptr;
    GridEditSpec active_spec{};
    int edit_column = -1, editing_row = -1, editing_col = -1;
    HWND editor = nullptr;
    UINT_PTR edit_epoch = 0;
    GridTreeInfo tree_info = nullptr;
    GridTreeToggle tree_toggle = nullptr;
    GridTreeCheck tree_check = nullptr;
    int frozen_requested = 0, frozen = 0;
    GridText text = nullptr;
    void *context = nullptr;
    GridViewport view{};
    ScrollBar vertical, horizontal;
    HFONT font = nullptr;
};

LRESULT CALLBACK proc(HWND, UINT, WPARAM, LPARAM, UINT_PTR, DWORD_PTR);

Grid *state(HWND h) {
    DWORD_PTR p = 0;
    return h && GetWindowThreadProcessId(h, nullptr) == GetCurrentThreadId() &&
                   GetWindowSubclass(h, proc, grid_id, &p)
               ? reinterpret_cast<Grid *>(p)
               : nullptr;
}

unsigned dpi(HWND h) {
    return std::clamp(window_dpi(h), 48u, 768u);
}

COLORREF selected_ink(const Theme &t) {
    return t.selected_text != CLR_INVALID ? t.selected_text : t.text;
}

void cancel_editor(Grid &s) {
    auto e = s.editor;
    ++s.edit_epoch;
    s.editor = nullptr;
    s.editing_row = s.editing_col = -1;
    if (e && IsWindow(e))
        DestroyWindow(e);
}

void layout(HWND h, Grid &s) {
    cancel_editor(s);
    RECT r{};
    GetClientRect(h, &r);
    auto d = dpi(h);
    int total = 0;
    for (int i = 0; i < s.n; ++i) {
        s.widths[i] = scale(s.cols[i].logical, d);
        total += s.widths[i];
    }
    const int bar = scale(14, d);
    if (s.style.stretch_last && s.n > 0) {
        const int header = scale(s.style.header_height + (s.group_count ? 24 : 0), d),
                  row = scale(s.style.row_height, d);
        const int available = std::max(
            0, static_cast<int>(r.right) -
                   (static_cast<long long>(s.rows) * row > std::max(0L, r.bottom - header) ? bar : 0));
        if (total < available) {
            s.widths[s.n - 1] += available - total;
            total = available;
        }
    }
    s.view = grid_viewport(r.right, r.bottom, total, s.rows,
                           scale(s.style.header_height + (s.group_count ? 24 : 0), d),
                           scale(s.style.row_height, d), bar);
    for (int i = 0; i < s.n; ++i)
        s.offsets[i + 1] = s.offsets[i] + s.widths[i];
    s.frozen = grid_frozen_count(s.widths.data(), s.n, s.frozen_requested, s.view.width, scale(24, d));
    auto t = theme_for_window(h);
    s.vertical.set_theme(t);
    s.horizontal.set_theme(t);
    s.vertical.place(s.view.width, s.view.header, s.view.body, d);
    s.horizontal.place(0, s.view.header + s.view.body, s.view.width, d);
    s.vertical.set_range(s.view.vertical ? s.rows : 0, s.view.vertical ? std::max(1, s.view.rows) : 0);
    s.horizontal.set_range(s.view.horizontal ? total : 0, s.view.horizontal ? s.view.width : 0, scale(24, d));
    InvalidateRect(h, nullptr, FALSE);
}

void invalidate_row(HWND h, const Grid &s, int row) {
    if (s.multiple) {
        RECT head{0, 0, s.view.width, s.view.header};
        InvalidateRect(h, &head, FALSE);
    }
    const int first = s.vertical.position();
    if (row < first || row >= grid_visible_end(first, s.rows, s.view.body, s.view.row))
        return;
    const int y = s.view.header + (row - first) * s.view.row;
    RECT r{0, y, s.view.width, std::min(y + s.view.row, s.view.header + s.view.body)};
    InvalidateRect(h, &r, FALSE);
}

void select(HWND h, Grid &s, int row, bool notify) {
    if (row < -1 || row >= s.rows)
        return;
    const int old = s.selected, first = s.vertical.position();
    const bool changed = row != old;
    if (changed && s.editor)
        cancel_editor(s);
    s.selected = row;
    auto p = grid_visible_first(first, row, s.rows, s.view.rows);
    s.vertical.set_position(p);
    if (first != s.vertical.position())
        InvalidateRect(h, nullptr, FALSE);
    else if (changed) {
        invalidate_row(h, s, old);
        invalidate_row(h, s, row);
    }
    if (notify && changed) {
        GridNotification n{
            {h, static_cast<UINT_PTR>(GetDlgCtrlID(h)), GDI_ENGINE_GRID_SELECTION}, row, -1, s.asc};
        SendMessageW(GetParent(h), WM_NOTIFY, n.hdr.idFrom, reinterpret_cast<LPARAM>(&n));
    }
}

GridCellRange cell_range(const Grid &s) {
    return grid_cell_range(s.cell_anchor_row < 0 ? s.selected : s.cell_anchor_row,
                           s.cell_anchor_col < 0 ? s.column : s.cell_anchor_col, s.selected, s.column, s.rows,
                           s.n);
}

int frozen_width(const Grid &s) {
    return s.offsets[s.frozen];
}

int column_left(const Grid &s, int col) {
    return s.offsets[col] - (col < s.frozen ? 0 : s.horizontal.position());
}

int column_at(const Grid &s, int x) {
    return grid_frozen_column_at(s.widths.data(), s.n, x, s.horizontal.position(), s.frozen);
}

int column_clip(const Grid &s, int col) {
    return col < s.frozen ? 0 : frozen_width(s);
}

void reveal_column(Grid &s) {
    s.horizontal.set_position(
        grid_frozen_reveal(s.widths.data(), s.n, s.column, s.horizontal.position(), s.view.width, s.frozen));
}

void choose_cell(HWND h, Grid &s, int row, int col, bool extend, bool notify) {
    if (!s.style.selectable || row < 0 || row >= s.rows || col < 0 || col >= s.n)
        return;
    if (!extend || s.selected < 0) {
        s.cell_anchor_row = row;
        s.cell_anchor_col = col;
    } else if (s.cell_anchor_row < 0) {
        s.cell_anchor_row = s.selected;
        s.cell_anchor_col = s.column;
    }
    if (s.editor)
        cancel_editor(s);
    s.column = col;
    select(h, s, row, false);
    reveal_column(s);
    InvalidateRect(h, nullptr, FALSE);
    if (notify) {
        GridNotification n{
            {h, static_cast<UINT_PTR>(GetDlgCtrlID(h)), GDI_ENGINE_GRID_SELECTION}, row, col, s.asc};
        SendMessageW(GetParent(h), WM_NOTIFY, n.hdr.idFrom, reinterpret_cast<LPARAM>(&n));
    }
}

void paint(HWND h, HDC dc, Grid &s) {
    if (!dc)
        return;
    DcState guard(dc);
    if (!guard)
        return;
    RECT all{};
    GetClientRect(h, &all);
    auto t = theme_for_window(h);
    const auto ink = selected_ink(t);
    const auto d = dpi(h);
    DrawContext c(dc, d, t);
    c.background(all);
    auto f = s.font ? s.font : static_cast<HFONT>(GetStockObject(DEFAULT_GUI_FONT));
    const auto range = cell_range(s);
    const auto &g = s.view;
    const int pad = scale(7, d), first = s.vertical.position(),
              end = grid_visible_end(first, s.rows, g.body, g.row);
    RECT head{0, 0, g.width, g.header};
    fill(dc, head, s.style.accent_header ? mix_color(t.surface, t.border, 20) : t.surface);
    IntersectClipRect(dc, 0, 0, g.width, g.header + g.body);
    const int group_height = s.group_count ? std::min(g.header, scale(24, d)) : 0;
    for (int i = 0; i < s.group_count; ++i) {
        const auto &group = s.groups[i];
        int end_col = group.first + group.count;
        for (int first_col = group.first; first_col < end_col;) {
            int last = first_col < s.frozen ? std::min(s.frozen, end_col) : end_col;
            int left = column_left(s, first_col), right = column_left(s, last - 1) + s.widths[last - 1];
            RECT a{left, 0, right, group_height};
            DcState clip(dc);
            if (clip) {
                IntersectClipRect(dc, column_clip(s, first_col), 0, g.width, group_height);
                if (RectVisible(dc, &a)) {
                    c.text(a, group.label, f, t.text,
                           DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX | DT_END_ELLIPSIS);
                    fill(dc, {right - 1, 0, right, group_height}, t.border);
                }
            }
            first_col = last;
        }
    }
    if (group_height > 0)
        fill(dc, {0, group_height - 1, g.width, group_height}, t.border);
    for (int col = 0; col < s.n; ++col) {
        int x = column_left(s, col), right = x + s.widths[col];
        RECT cell{x, group_height, right, g.header};
        DcState clip(dc);
        if (clip) {
            IntersectClipRect(dc, std::max(x, column_clip(s, col)), group_height, right, g.header);
            if (RectVisible(dc, &cell)) {
                RECT label{x + pad, group_height, right - pad - (s.sort == col ? scale(12, d) : 0), g.header};
                if (col == 0 && s.multiple && s.style.selectable) {
                    int n = scale(16, d), cy = (group_height + g.header) / 2;
                    auto count = s.selection.count();
                    detail::paint_selection_box(dc, label.left, cy - n / 2, n,
                                                count == 0        ? 0
                                                : count == s.rows ? 1
                                                                  : 2,
                                                t, t.surface, IsWindowEnabled(h) != FALSE,
                                                s.style.circular_checks);
                    label.left += scale(20, d);
                }
                c.text(label, s.cols[col].label, f, t.text,
                       (s.style.center_values && col > 0 ? DT_CENTER : DT_LEFT) | DT_VCENTER | DT_SINGLELINE |
                           DT_NOPREFIX | DT_END_ELLIPSIS);
                if (s.sort == col) {
                    int cx = right - pad - 4, cy = (g.header + group_height) / 2, n = scale(4, d);
                    DcState pen(dc);
                    if (pen) {
                        SelectObject(dc, GetStockObject(DC_PEN));
                        SetDCPenColor(dc, t.text);
                        int sign = s.asc ? -1 : 1;
                        POINT pts[] = {{cx - n, cy - sign * n / 2},
                                       {cx, cy + sign * n / 2},
                                       {cx + n, cy - sign * n / 2}};
                        Polyline(dc, pts, 3);
                    }
                }
                if (s.style.vertical_lines)
                    fill(dc, {right - 1, group_height, right, g.header}, t.border);
            }
        }
    }
    fill(dc, {0, g.header - 1, g.width, g.header}, t.border);
    for (int row = first; row < end; ++row) {
        const int top = g.header + (row - first) * g.row;
        RECT rr{0, top, g.width, std::min(g.header + g.body, top + g.row)};
        if (!RectVisible(dc, &rr))
            continue;
        bool row_active = s.style.selectable && (s.multiple ? s.selection.contains(row) : row == s.selected);
        bool active = row_active && !s.style.cell_selection;
        auto paper = active                          ? t.selected
                     : s.style.hover && row == s.hot ? mix_color(t.surface, t.accent, 8)
                     : s.style.alternate && row % 2  ? mix_color(t.surface, t.border, 15)
                                                     : t.surface;
        fill(dc, rr, paper);
        for (int col = 0; col < s.n; ++col) {
            int x = column_left(s, col), right = x + s.widths[col];
            RECT cell{x, top, right, rr.bottom};
            if (RectVisible(dc, &cell)) {
                DcState clip(dc);
                if (!clip)
                    continue;
                IntersectClipRect(dc, std::max<LONG>(cell.left, column_clip(s, col)), cell.top, cell.right,
                                  cell.bottom);
                if (!RectVisible(dc, &cell))
                    continue;
                wchar_t buffer[512]{};
                s.text(s.context, row, col, buffer, 512);
                buffer[511] = 0;
                RECT label{x + pad, top, right - pad, rr.bottom};
                if (col == 0) {
                    if (s.multiple && s.style.selectable) {
                        int n = scale(16, d), cy = (top + rr.bottom) / 2;
                        detail::paint_selection_box(dc, label.left, cy - n / 2, n, active ? 1 : 0, t, paper,
                                                    true, s.style.circular_checks);
                        label.left += scale(20, d);
                    }
                    if (s.tree_info) {
                        auto node = s.tree_info(s.context, row);
                        label.left += scale(14, d) * std::clamp(node.depth, 0, 64);
                        if (node.branch) {
                            RECT b = label;
                            b.right = b.left + scale(14, d);
                            c.text(b, node.expanded ? L"−" : L"+", f, active ? ink : t.text,
                                   DT_CENTER | DT_SINGLELINE | DT_VCENTER);
                        }
                        label.left += scale(16, d);
                        if (node.check >= 0) {
                            int n = scale(16, d), cy = (top + rr.bottom) / 2;
                            detail::paint_selection_box(dc, label.left, cy - n / 2, n,
                                                        std::clamp(node.check, 0, 2), t, paper,
                                                        s.tree_check && IsWindowEnabled(h), false);
                            label.left += scale(20, d);
                        }
                    }
                }
                bool cell_active = s.style.cell_selection && s.style.selectable && range.contains(row, col);
                if (cell_active)
                    fill(dc, cell, t.selected);
                auto visual = s.visual ? s.visual(s.context, row, col) : GridCellVisual{};
                auto color = !IsWindowEnabled(h)           ? t.muted
                             : (active || cell_active)     ? ink
                             : visual.semantic_color       ? notice_ink(t, visual.icon)
                             : visual.color == CLR_INVALID ? t.text
                                                           : visual.color;
                if (visual.show_icon || visual.painter) {
                    int n = scale(16, d), y = (top + rr.bottom - n) / 2;
                    RECT ir{label.left, y, label.left + n, y + n};
                    if (visual.painter)
                        visual.painter(dc, ir, color, cell_active ? t.selected : paper);
                    else
                        detail::notice_icon(dc, ir, visual.icon, color, cell_active ? t.selected : paper);
                    label.left += scale(20, d);
                }
                c.text(label, buffer, f, color,
                       (s.style.center_values && col > 0 && !visual.show_icon && !visual.painter ? DT_CENTER
                                                                                                 : DT_LEFT) |
                           DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX | DT_END_ELLIPSIS);
                if (cell_active && row == s.selected && col == s.column) {
                    fill(dc, {cell.left, cell.top, cell.right, cell.top + 1}, t.accent);
                    fill(dc, {cell.left, cell.bottom - 1, cell.right, cell.bottom}, t.accent);
                    fill(dc, {cell.left, cell.top, cell.left + 1, cell.bottom}, t.accent);
                    fill(dc, {cell.right - 1, cell.top, cell.right, cell.bottom}, t.accent);
                }
                if (s.style.vertical_lines)
                    fill(dc, {right - 1, top, right, rr.bottom}, t.border);
            }
        }
        if (s.style.horizontal_lines)
            fill(dc, {0, rr.bottom - 1, g.width, rr.bottom}, mix_color(t.surface, t.border, 45));
        if (!s.style.cell_selection && s.style.selectable && row == s.selected && GetFocus() == h) {
            fill(dc, {0, rr.top, std::min(2, g.width), rr.bottom}, t.accent);
        }
    }
    if (s.style.rounded_border && g.width > 1 && g.header + g.body > 1) {
        DcState outline(dc);
        if (outline) {
            SelectObject(dc, GetStockObject(NULL_BRUSH));
            SelectObject(dc, GetStockObject(DC_PEN));
            SetDCPenColor(dc, t.border);
            RoundRect(dc, 0, 0, g.width, g.header + g.body, scale(16, d), scale(16, d));
        }
    }
}

int boundary(HWND h, Grid &s, int x) {
    int tol = scale(4, dpi(h));
    for (int i = 0; i < s.n; ++i) {
        int p = column_left(s, i) + s.widths[i];
        if (p > column_clip(s, i) && p <= s.view.width && x >= p - tol && x <= p + tol)
            return i;
    }
    return -1;
}

bool finish_edit(HWND h, Grid &s, bool save) {
    if (!s.editor)
        return false;
    if (save) {
        wchar_t value[512]{};
        GetWindowTextW(s.editor, value, 512);
        if (s.active_spec.kind == GridEditKind::Fixed) {
            int units = 0;
            if (!parse_fixed(value, s.active_spec.digits, units) || units < s.active_spec.minimum ||
                units > s.active_spec.maximum)
                return false;
        }
        if (!s.commit || !s.commit(s.context, s.editing_row, s.editing_col, value))
            return false;
    }
    int row = s.editing_row;
    cancel_editor(s);
    invalidate_row(h, s, row);
    return true;
}

LRESULT CALLBACK edit_proc(HWND e, UINT m, WPARAM w, LPARAM l, UINT_PTR id, DWORD_PTR) {
    auto h = GetParent(e);
    auto s = state(h);
    if (m == WM_NCDESTROY) {
        RemoveWindowSubclass(e, edit_proc, id);
        return DefSubclassProc(e, m, w, l);
    }
    if (s && s->editor == e) {
        if (m == WM_GETDLGCODE && l) {
            auto msg = reinterpret_cast<MSG *>(l);
            if (msg->wParam == VK_RETURN || msg->wParam == VK_ESCAPE)
                return DLGC_WANTMESSAGE;
        }
        if (m == WM_KEYDOWN && (w == VK_RETURN || w == VK_ESCAPE)) {
            if (finish_edit(h, *s, w == VK_RETURN) && IsWindow(h))
                SetFocus(h);
            return 0;
        }
        if (m == WM_KILLFOCUS) {
            PostMessageW(h, WM_APP + 0x71, reinterpret_cast<WPARAM>(e), static_cast<LPARAM>(s->edit_epoch));
        }
    }
    return DefSubclassProc(e, m, w, l);
}

bool begin_edit(HWND h, Grid &s, int row, int col) {
    if (!s.commit || row < 0 || row >= s.rows || col < 0 || col >= s.n ||
        (s.edit_column >= 0 && col != s.edit_column))
        return false;
    cancel_editor(s);
    s.column = col;
    s.cell_anchor_row = row;
    s.cell_anchor_col = col;
    select(h, s, row, false);
    reveal_column(s);
    InvalidateRect(h, nullptr, FALSE);
    int x = column_left(s, col);
    int y = s.view.header + (row - s.vertical.position()) * s.view.row;
    RECT r{std::max(column_clip(s, col), x), y, std::min(s.view.width, x + s.widths[col]),
           std::min(s.view.header + s.view.body, y + s.view.row)};
    if (r.right - r.left < 8 || r.bottom - r.top < 8)
        return false;
    auto spec = s.spec ? s.spec(s.context, row, col) : GridEditSpec{};
    if (spec.kind == GridEditKind::ReadOnly)
        return false;
    if (spec.kind == GridEditKind::Boolean) {
        if (!s.commit(s.context, row, col, spec.checked ? L"0" : L"1"))
            return false;
        invalidate_row(h, s, row);
        return true;
    }
    if (spec.kind == GridEditKind::Choice) {
        if (!s.picker || !spec.choices || spec.choice_count < 1 || spec.choice_count > 4096)
            return false;
        POINT pt{r.left, r.bottom};
        ClientToScreen(h, &pt);
        int i = s.picker(h, pt, spec.choices, spec.choice_count, spec.selected);
        if (state(h) != &s || i < 0 || i >= spec.choice_count || row >= s.rows || !s.commit)
            return false;
        auto current = s.spec ? s.spec(s.context, row, col) : GridEditSpec{};
        if (current.kind != GridEditKind::Choice || !current.choices || i >= current.choice_count ||
            !current.choices[i])
            return false;
        if (!s.commit(s.context, row, col, current.choices[i]))
            return false;
        invalidate_row(h, s, row);
        return true;
    }
    if (spec.kind == GridEditKind::Fixed && (spec.digits > 6 || spec.minimum > spec.maximum))
        return false;
    s.active_spec = spec;
    wchar_t value[512]{};
    s.text(s.context, row, col, value, 512);
    value[511] = 0;
    auto e = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", value, WS_CHILD | WS_TABSTOP | ES_AUTOHSCROLL, r.left,
                             r.top, r.right - r.left, r.bottom - r.top, h, reinterpret_cast<HMENU>(3),
                             GetModuleHandleW(nullptr), nullptr);
    if (!e)
        return false;
    if (!style_input(e) || !SetWindowSubclass(e, edit_proc, 1, 0)) {
        DestroyWindow(e);
        return false;
    }
    s.editor = e;
    s.editing_row = row;
    s.editing_col = col;
    SendMessageW(e, EM_SETLIMITTEXT, 511, 0);
    SendMessageW(
        e, WM_SETFONT,
        reinterpret_cast<WPARAM>(s.font ? static_cast<HGDIOBJ>(s.font) : GetStockObject(DEFAULT_GUI_FONT)),
        FALSE);
    ShowWindow(e, SW_SHOW);
    SetFocus(e);
    SendMessageW(e, EM_SETSEL, 0, -1);
    return true;
}

void choose(HWND h, Grid &s, int row, bool ctrl, bool shift, bool check) {
    if (!s.style.selectable)
        return;
    if (!s.multiple) {
        select(h, s, row, true);
        return;
    }
    bool ok;
    if (shift && s.anchor >= 0)
        ok = s.selection.replace(std::min(s.anchor, row), std::max(s.anchor, row) + 1);
    else if (ctrl || check) {
        ok = s.selection.set(row, row + 1, !s.selection.contains(row));
        s.anchor = row;
    } else {
        ok = s.selection.replace(row, row + 1);
        s.anchor = row;
    }
    if (!ok)
        return;
    select(h, s, row, false);
    if ((ctrl || check) && !shift)
        invalidate_row(h, s, row);
    else
        InvalidateRect(h, nullptr, FALSE);
    GridNotification n{
        {h, static_cast<UINT_PTR>(GetDlgCtrlID(h)), GDI_ENGINE_GRID_SELECTION}, row, -1, s.asc};
    SendMessageW(GetParent(h), WM_NOTIFY, n.hdr.idFrom, reinterpret_cast<LPARAM>(&n));
}

bool toggle_tree(HWND h, Grid &s, int row) {
    if (!s.tree_info || !s.tree_toggle || row < 0 || row >= s.rows || !s.tree_info(s.context, row).branch)
        return false;
    int n = s.tree_toggle(s.context, row);
    if (n < 0)
        return false;
    s.rows = n;
    s.selection.clear();
    s.anchor = -1;
    s.selected = row < n ? row : -1;
    layout(h, s);
    return true;
}

LRESULT CALLBACK proc(HWND h, UINT m, WPARAM w, LPARAM l, UINT_PTR id, DWORD_PTR ref) {
    auto s = reinterpret_cast<Grid *>(ref);
    if (m == WM_NCDESTROY) {
        RemoveWindowSubclass(h, proc, id);
        delete s;
        return DefSubclassProc(h, m, w, l);
    }
    if (m == gdi_engine_theme_changed() || m == WM_DPICHANGED_AFTERPARENT || m == WM_SETTINGCHANGE ||
        m == WM_SYSCOLORCHANGE || m == WM_THEMECHANGED) {
        layout(h, *s);
        return 0;
    }
    switch (m) {
    case WM_ERASEBKGND:
        return 1;
    case WM_PAINT: {
        PaintScope p(h);
        paint_frame(h, p.dc(), [&](HDC dc) { paint(h, dc, *s); });
        return 0;
    }
    case WM_PRINTCLIENT:
        paint_frame(h, reinterpret_cast<HDC>(w), [&](HDC dc) { paint(h, dc, *s); });
        return 0;
    case WM_APP + 0x71:
        if (s->editor == reinterpret_cast<HWND>(w) && s->edit_epoch == static_cast<UINT_PTR>(l) &&
            GetFocus() != s->editor)
            finish_edit(h, *s, false);
        return 0;
    case WM_CTLCOLOREDIT:
        if (reinterpret_cast<HWND>(l) == s->editor) {
            auto dc = reinterpret_cast<HDC>(w);
            auto t = theme_for_window(h);
            SetTextColor(dc, t.text);
            SetBkColor(dc, t.surface);
            SetDCBrushColor(dc, t.surface);
            return reinterpret_cast<LRESULT>(GetStockObject(DC_BRUSH));
        }
        break;
    case WM_NCHITTEST:
        return HTCLIENT;
    case WM_SIZE:
        layout(h, *s);
        return 0;
    case WM_GETFONT:
        return reinterpret_cast<LRESULT>(s->font);
    case WM_SETFONT:
        s->font = reinterpret_cast<HFONT>(w);
        if (l)
            InvalidateRect(h, nullptr, FALSE);
        return 0;
    case WM_GETDLGCODE:
        if (l) {
            auto msg = reinterpret_cast<const MSG *>(l);
            if (msg->message == WM_KEYDOWN &&
                (msg->wParam == VK_F2 || msg->wParam == VK_RETURN || msg->wParam == VK_SPACE ||
                 msg->wParam == VK_HOME || msg->wParam == VK_END || msg->wParam == VK_PRIOR ||
                 msg->wParam == VK_NEXT))
                return DLGC_WANTMESSAGE;
        }
        return DLGC_WANTARROWS;
    case WM_ENABLE:
    case WM_SETFOCUS:
    case WM_KILLFOCUS:
        InvalidateRect(h, nullptr, FALSE);
        return 0;
    case WM_NOTIFY:
        if (l) {
            auto n = reinterpret_cast<NMHDR *>(l);
            if (n->code == GDI_ENGINE_SCROLL_CHANGED &&
                (n->hwndFrom == s->vertical.hwnd() || n->hwndFrom == s->horizontal.hwnd())) {
                cancel_editor(*s);
                InvalidateRect(h, nullptr, FALSE);
                return 0;
            }
        }
        break;
    case WM_MOUSEWHEEL:
        if (s->vertical.wheel(GET_WHEEL_DELTA_WPARAM(w)))
            return 0;
        break;
    case WM_MOUSEHWHEEL:
        if (s->horizontal.wheel(GET_WHEEL_DELTA_WPARAM(w), true))
            return 0;
        break;
    case WM_SETCURSOR:
        if (LOWORD(l) == HTCLIENT) {
            POINT p{};
            GetCursorPos(&p);
            ScreenToClient(h, &p);
            SetCursor(LoadCursorW(
                nullptr, s->resize >= 0 || (p.y < s->view.header && boundary(h, *s, p.x) >= 0) ? IDC_SIZEWE
                                                                                               : IDC_ARROW));
            return TRUE;
        }
        break;
    case WM_LBUTTONDBLCLK: {
        if (!IsWindowEnabled(h))
            return 0;
        int row = grid_row_at(s->view, GET_Y_LPARAM(l), s->vertical.position(), s->rows);
        int col = column_at(*s, GET_X_LPARAM(l));
        begin_edit(h, *s, row, col);
        return 0;
    }
    case WM_LBUTTONDOWN: {
        if (!IsWindowEnabled(h))
            return 0;
        SetFocus(h);
        s = state(h);
        if (!s)
            return 0;
        const int x = GET_X_LPARAM(l), y = GET_Y_LPARAM(l);
        if (x < 0 || x >= s->view.width)
            return 0;
        if (y >= 0 && y < s->view.header) {
            if (s->group_count && y < scale(24, dpi(h)))
                return 0;
            if (s->multiple && s->style.selectable && column_at(*s, x) == 0 &&
                x - column_left(*s, 0) >= scale(7, dpi(h)) && x - column_left(*s, 0) < scale(27, dpi(h))) {
                bool all = s->selection.count() == s->rows;
                if (all)
                    s->selection.clear();
                if (all || s->selection.replace(0, s->rows)) {
                    InvalidateRect(h, nullptr, FALSE);
                    GridNotification n{{h, static_cast<UINT_PTR>(GetDlgCtrlID(h)), GDI_ENGINE_GRID_SELECTION},
                                       s->selected,
                                       -1,
                                       s->asc};
                    SendMessageW(GetParent(h), WM_NOTIFY, n.hdr.idFrom, reinterpret_cast<LPARAM>(&n));
                }
                return 0;
            }
            int b = boundary(h, *s, x);
            if (b >= 0) {
                SetCapture(h);
                if (GetCapture() == h) {
                    s->resize = b;
                    s->drag_x = x;
                    s->drag_width = s->cols[b].logical;
                }
                return 0;
            }
            int col = column_at(*s, x);
            if (col >= 0) {
                bool asc = col != s->sort || !s->asc;
                GridNotification n{
                    {h, static_cast<UINT_PTR>(GetDlgCtrlID(h)), GDI_ENGINE_GRID_SORT}, s->selected, col, asc};
                SendMessageW(GetParent(h), WM_NOTIFY, n.hdr.idFrom, reinterpret_cast<LPARAM>(&n));
            }
            return 0;
        }
        int row = grid_row_at(s->view, y, s->vertical.position(), s->rows);
        if (row >= 0) {
            if (s->style.cell_selection) {
                int col = column_at(*s, x);
                choose_cell(h, *s, row, col, (w & MK_SHIFT) != 0, true);
                return 0;
            }
            s->column = std::max(0, column_at(*s, x));
            int rel = x - column_left(*s, 0);
            if (s->tree_info && s->column == 0) {
                auto node = s->tree_info(s->context, row);
                int start = scale(7, dpi(h)) + (s->multiple ? scale(20, dpi(h)) : 0) +
                            scale(14, dpi(h)) * std::clamp(node.depth, 0, 64);
                if (rel >= start && rel < start + scale(16, dpi(h)) && toggle_tree(h, *s, row))
                    return 0;
                start += scale(16, dpi(h));
                if (node.check >= 0 && rel >= start && rel < start + scale(20, dpi(h))) {
                    if (s->tree_check && s->tree_check(s->context, row, node.check != 1))
                        invalidate_row(h, *s, row);
                    return 0;
                }
            }
            choose(h, *s, row, (w & MK_CONTROL) != 0, (w & MK_SHIFT) != 0,
                   s->column == 0 && rel < scale(27, dpi(h)));
        }
        return 0;
    }
    case WM_MOUSEMOVE:
        if (s->resize >= 0 && GetCapture() == h) {
            const auto delta = MulDiv(GET_X_LPARAM(l) - s->drag_x, 96, dpi(h));
            int width = std::clamp(s->drag_width + delta, 24, 8192);
            if (width != s->cols[s->resize].logical) {
                s->cols[s->resize].logical = width;
                layout(h, *s);
            }
            return 0;
        } else if (s->style.hover) {
            int row = grid_row_at(s->view, GET_Y_LPARAM(l), s->vertical.position(), s->rows);
            if (row != s->hot) {
                int old = s->hot;
                s->hot = row;
                invalidate_row(h, *s, old);
                invalidate_row(h, *s, row);
                TRACKMOUSEEVENT tr{sizeof(tr), TME_LEAVE, h, 0};
                TrackMouseEvent(&tr);
            }
            return 0;
        }
        break;
    case WM_MOUSELEAVE: {
        int old = s->hot;
        s->hot = -1;
        invalidate_row(h, *s, old);
        return 0;
    }
    case WM_LBUTTONUP:
    case WM_CANCELMODE:
    case WM_CAPTURECHANGED:
        s->resize = -1;
        if (GetCapture() == h)
            ReleaseCapture();
        return 0;
    case WM_KEYDOWN:
        if (w == 'V' && (GetKeyState(VK_CONTROL) & 0x8000) && s->paste) {
            grid_paste_selection(h);
            return 0;
        }
        if (w == 'C' && (GetKeyState(VK_CONTROL) & 0x8000)) {
            grid_copy_selection(h);
            return 0;
        }
        if (s->rows && s->style.selectable && IsWindowEnabled(h)) {
            if ((w == VK_LEFT || w == VK_RIGHT) && !s->tree_info) {
                int col = std::clamp(s->column + (w == VK_LEFT ? -1 : 1), 0, s->n - 1);
                if (s->style.cell_selection)
                    choose_cell(h, *s, std::max(0, s->selected), col, (GetKeyState(VK_SHIFT) & 0x8000) != 0,
                                true);
                else
                    s->column = col;
                return 0;
            }
            if (w == VK_F2 || w == VK_RETURN) {
                begin_edit(h, *s, s->selected, s->edit_column >= 0 ? s->edit_column : s->column);
                return 0;
            }
            if (w == VK_SPACE && s->tree_info && s->tree_check && s->selected >= 0) {
                auto node = s->tree_info(s->context, s->selected);
                if (node.check >= 0) {
                    if (s->tree_check(s->context, s->selected, node.check != 1))
                        invalidate_row(h, *s, s->selected);
                    return 0;
                }
            }
            if (w == VK_SPACE && s->multiple && s->selected >= 0) {
                choose(h, *s, s->selected, true, false, false);
                return 0;
            }
            if (w == 'A' && s->multiple && (GetKeyState(VK_CONTROL) & 0x8000)) {
                if (s->selection.replace(0, s->rows)) {
                    InvalidateRect(h, nullptr, FALSE);
                    GridNotification n{{h, static_cast<UINT_PTR>(GetDlgCtrlID(h)), GDI_ENGINE_GRID_SELECTION},
                                       s->selected,
                                       -1,
                                       s->asc};
                    SendMessageW(GetParent(h), WM_NOTIFY, n.hdr.idFrom, reinterpret_cast<LPARAM>(&n));
                }
                return 0;
            }
            if ((w == VK_LEFT || w == VK_RIGHT) && s->tree_info && s->selected >= 0) {
                auto node = s->tree_info(s->context, s->selected);
                if (node.branch && node.expanded == (w == VK_LEFT))
                    toggle_tree(h, *s, s->selected);
                return 0;
            }
            std::int64_t row = s->selected < 0 ? 0 : s->selected;
            switch (w) {
            case VK_UP:
                --row;
                break;
            case VK_DOWN:
                if (s->selected >= 0)
                    ++row;
                break;
            case VK_PRIOR:
                row -= std::max(1, s->view.rows);
                break;
            case VK_NEXT:
                row += std::max(1, s->view.rows);
                break;
            case VK_HOME:
                row = 0;
                break;
            case VK_END:
                row = s->rows - 1;
                break;
            default:
                return DefSubclassProc(h, m, w, l);
            }
            if (s->style.cell_selection)
                choose_cell(h, *s, static_cast<int>(std::clamp<std::int64_t>(row, 0, s->rows - 1)), s->column,
                            (GetKeyState(VK_SHIFT) & 0x8000) != 0, true);
            else
                choose(h, *s, static_cast<int>(std::clamp<std::int64_t>(row, 0, s->rows - 1)), false,
                       (GetKeyState(VK_SHIFT) & 0x8000) != 0, false);
            return 0;
        }
        break;
    }
    return DefSubclassProc(h, m, w, l);
}
}

HWND create_grid(HWND parent, int id, const GridColumn *cols, int count, int rows, GridText text,
                 void *context) noexcept {
    if (!parent || id <= 0 || id > 65535 || GetDlgItem(parent, id) ||
        GetWindowThreadProcessId(parent, nullptr) != GetCurrentThreadId() || !cols || count < 1 ||
        count > 32 || rows < 0 || !text)
        return nullptr;
    auto s = new (std::nothrow) Grid;
    if (!s)
        return nullptr;
    s->cols.reset(new (std::nothrow) Grid::Col[count]);
    if (!s->cols) {
        delete s;
        return nullptr;
    }
    s->n = count;
    s->rows = rows;
    s->text = text;
    s->context = context;
    for (int i = 0; i < count; ++i) {
        if (cols[i].width < 24 || cols[i].width > 8192) {
            delete s;
            return nullptr;
        }
        s->cols[i].logical = cols[i].width;
        lstrcpynW(s->cols[i].label, cols[i].title ? cols[i].title : L"", 128);
    }
    auto h = CreateWindowExW(
        0, L"STATIC", L"Tabla de datos", WS_CHILD | WS_TABSTOP | WS_CLIPCHILDREN | SS_NOTIFY, 0, 0, 1, 1,
        parent, reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)), GetModuleHandleW(nullptr), nullptr);
    if (!h) {
        delete s;
        return nullptr;
    }
    auto t = theme_for_window(parent);
    if (!s->vertical.create(h, 1, Axis::Vertical, t, false, false) ||
        !s->horizontal.create(h, 2, Axis::Horizontal, t, false, false) ||
        !SetWindowSubclass(h, proc, grid_id, reinterpret_cast<DWORD_PTR>(s))) {
        delete s;
        DestroyWindow(h);
        return nullptr;
    }
    s->font = reinterpret_cast<HFONT>(SendMessageW(parent, WM_GETFONT, 0, 0));
    layout(h, *s);
    ShowWindow(h, SW_SHOWNA);
    return h;
}

bool grid_set_rows(HWND h, int rows) noexcept {
    auto s = state(h);
    if (!s || rows < 0 || GetWindowThreadProcessId(h, nullptr) != GetCurrentThreadId())
        return false;
    s->rows = rows;
    s->selection.trim(rows);
    if (s->cell_anchor_row >= rows)
        s->cell_anchor_row = s->cell_anchor_col = -1;
    if (s->anchor >= rows)
        s->anchor = -1;
    if (s->selected >= rows)
        s->selected = -1;
    layout(h, *s);
    return true;
}

int grid_selection(HWND h) noexcept {
    auto s = state(h);
    return s ? s->selected : -1;
}

bool grid_select(HWND h, int row) noexcept {
    auto s = state(h);
    if (!s || (row >= 0 && !s->style.selectable) || row < -1 || row >= s->rows ||
        GetWindowThreadProcessId(h, nullptr) != GetCurrentThreadId())
        return false;
    if (s->multiple) {
        if (row < 0)
            s->selection.clear();
        else if (!s->selection.replace(row, row + 1))
            return false;
        s->anchor = row;
        InvalidateRect(h, nullptr, FALSE);
    }
    s->cell_anchor_row = row;
    s->cell_anchor_col = s->column;
    select(h, *s, row, false);
    if (s->style.cell_selection)
        InvalidateRect(h, nullptr, FALSE);
    return true;
}

bool grid_set_sort(HWND h, int col, bool asc) noexcept {
    auto s = state(h);
    if (!s || col < -1 || col >= s->n || GetWindowThreadProcessId(h, nullptr) != GetCurrentThreadId())
        return false;
    s->sort = col;
    s->asc = asc;
    InvalidateRect(h, nullptr, FALSE);
    return true;
}

bool grid_set_multiple(HWND h, bool multiple) noexcept {
    auto s = state(h);
    if (!s || (multiple && s->style.cell_selection))
        return false;
    if (s->multiple == multiple)
        return true;
    if (multiple && s->selected >= 0 && !s->selection.replace(s->selected, s->selected + 1))
        return false;
    if (!multiple)
        s->selection.clear();
    s->multiple = multiple;
    s->anchor = s->selected;
    InvalidateRect(h, nullptr, FALSE);
    return true;
}

bool grid_row_selected(HWND h, int row) noexcept {
    auto s = state(h);
    return s && row >= 0 && row < s->rows && (s->multiple ? s->selection.contains(row) : row == s->selected);
}

std::int64_t grid_selected_count(HWND h) noexcept {
    auto s = state(h);
    return s ? (s->multiple ? s->selection.count() : s->selected >= 0 ? 1 : 0) : 0;
}

bool grid_select_range(HWND h, int first, int last, bool on) noexcept {
    auto s = state(h);
    if (!s || !s->multiple || first < 0 || last > s->rows || !s->selection.set(first, last, on))
        return false;
    InvalidateRect(h, nullptr, FALSE);
    return true;
}

bool grid_set_editor(HWND h, GridEdit commit, int col) noexcept {
    auto s = state(h);
    if (!s || col < -1 || col >= s->n)
        return false;
    cancel_editor(*s);
    s->commit = commit;
    s->edit_column = col;
    return true;
}

bool grid_set_edit_spec(HWND h, GridSpec spec, GridChoicePicker picker) noexcept {
    auto s = state(h);
    if (!s)
        return false;
    cancel_editor(*s);
    s->spec = spec;
    s->picker = picker;
    return true;
}

bool grid_begin_edit(HWND h, int row, int col) noexcept {
    auto s = state(h);
    return s && begin_edit(h, *s, row, col);
}

bool grid_end_edit(HWND h, bool commit) noexcept {
    auto s = state(h);
    return s && finish_edit(h, *s, commit);
}

bool grid_set_tree(HWND h, GridTreeInfo info, GridTreeToggle toggle) noexcept {
    auto s = state(h);
    if (!s || (info && s->style.cell_selection) || (info == nullptr) != (toggle == nullptr))
        return false;
    s->tree_info = info;
    s->tree_toggle = toggle;
    if (!info)
        s->tree_check = nullptr;
    InvalidateRect(h, nullptr, FALSE);
    return true;
}

bool grid_set_tree_check(HWND h, GridTreeCheck check) noexcept {
    auto s = state(h);
    if (!s || (check && !s->tree_info))
        return false;
    s->tree_check = check;
    InvalidateRect(h, nullptr, FALSE);
    return true;
}

bool grid_set_frozen_columns(HWND h, int count) noexcept {
    auto s = state(h);
    if (!s || count < 0 || count >= s->n)
        return false;
    s->frozen_requested = count;
    layout(h, *s);
    return true;
}

int grid_frozen_columns(HWND h) noexcept {
    auto s = state(h);
    return s ? s->frozen : 0;
}

HWND create_property_grid(HWND p, int id, int rows, GridText text, GridEdit commit, void *context) noexcept {
    if (!commit)
        return nullptr;
    const GridColumn cols[] = {{L"Propiedad", 180}, {L"Valor", 180}};
    auto h = create_grid(p, id, cols, 2, rows, text, context);
    if (h && !grid_set_editor(h, commit, 1)) {
        DestroyWindow(h);
        return nullptr;
    }
    return h;
}

bool grid_scroll_to(HWND h, int row) noexcept {
    auto s = state(h);
    if (!s || row < 0 || row >= s->rows)
        return false;
    int first = s->vertical.position();
    s->vertical.set_position(grid_visible_first(first, row, s->rows, s->view.rows));
    if (first != s->vertical.position())
        InvalidateRect(h, nullptr, FALSE);
    return true;
}

bool grid_visit_selection(HWND h, GridSelectionVisit visitor, void *context) noexcept {
    auto s = state(h);
    if (!s || !visitor)
        return false;
    if (!s->multiple)
        return s->selected < 0 || visitor(context, s->selected, s->selected + 1);
    return s->selection.visit([&](int a, int b) noexcept { return visitor(context, a, b); });
}

}

namespace gdi_engine {
bool grid_set_header_groups(HWND h, const GridHeaderGroup *groups, int count) noexcept {
    auto s = state(h);
    if (!s || count < 0 || count > s->n || (count && !groups))
        return false;
    std::unique_ptr<Grid::Group[]> next;
    if (count) {
        next.reset(new (std::nothrow) Grid::Group[count]);
        if (!next)
            return false;
        int last = 0;
        for (int i = 0; i < count; ++i) {
            auto g = groups[i];
            if (g.first < last || g.first >= s->n || g.count < 1 || g.count > s->n - g.first)
                return false;
            last = g.first + g.count;
            next[i].first = g.first;
            next[i].count = g.count;
            lstrcpynW(next[i].label, g.label ? g.label : L"", 128);
        }
    }
    s->groups = std::move(next);
    s->group_count = count;
    layout(h, *s);
    return true;
}

HWND create_matrix_grid(HWND parent, int id, const GridColumn *columns, int count, int rows, GridText text,
                        GridEdit commit, void *context, const GridHeaderGroup *groups,
                        int group_count) noexcept {
    if (!commit)
        return nullptr;
    auto h = create_grid(parent, id, columns, count, rows, text, context);
    GridStyle matrix_style;
    matrix_style.cell_selection = true;
    matrix_style.center_values = true;
    matrix_style.accent_header = true;
    matrix_style.vertical_lines = true;
    matrix_style.alternate = true;
    matrix_style.stretch_last = true;
    if (h && (!grid_set_editor(h, commit) || !grid_set_header_groups(h, groups, group_count) ||
              !grid_set_style(h, matrix_style))) {
        DestroyWindow(h);
        return nullptr;
    }
    return h;
}

bool grid_set_style(HWND h, const GridStyle &style) noexcept {
    auto s = state(h);
    if (!s || style.row_height < 16 || style.row_height > 128 || style.header_height < 16 ||
        style.header_height > 128)
        return false;
    if (style.cell_selection && (s->multiple || s->tree_info))
        return false;
    if (style.cell_selection != s->style.cell_selection)
        s->cell_anchor_row = s->cell_anchor_col = -1;
    s->style = style;
    if (!style.selectable) {
        s->selection.clear();
        s->selected = s->anchor = s->cell_anchor_row = s->cell_anchor_col = -1;
    }
    layout(h, *s);
    return true;
}

bool grid_set_visual(HWND h, GridVisual visual) noexcept {
    auto s = state(h);
    if (!s)
        return false;
    s->visual = visual;
    InvalidateRect(h, nullptr, FALSE);
    return true;
}

bool grid_fit_columns(HWND h) noexcept {
    auto s = state(h);
    if (!s || s->view.width <= 0)
        return false;
    int available = MulDiv(s->view.width, 96, dpi(h));
    if (available < s->n * 24)
        return false;
    int sum = 0;
    for (int i = 0; i < s->n; ++i)
        sum += s->cols[i].logical;
    int remaining = available;
    for (int i = 0; i < s->n; ++i) {
        int n = i == s->n - 1 ? remaining
                              : std::clamp(MulDiv(available, s->cols[i].logical, std::max(1, sum)), 24,
                                           remaining - (s->n - i - 1) * 24);
        s->cols[i].logical = std::clamp(n, 24, 8192);
        remaining -= s->cols[i].logical;
    }
    layout(h, *s);
    return true;
}

GridCellRange grid_cell_selection(HWND h) noexcept {
    auto s = state(h);
    return s && s->style.cell_selection && s->style.selectable ? cell_range(*s) : GridCellRange{};
}

bool grid_select_cells(HWND h, int ar, int ac, int row, int col) noexcept {
    auto s = state(h);
    if (!s || !s->style.cell_selection || !s->style.selectable ||
        !grid_cell_range(ar, ac, row, col, s->rows, s->n).valid())
        return false;
    s->cell_anchor_row = ar;
    s->cell_anchor_col = ac;
    if (s->editor)
        cancel_editor(*s);
    s->column = col;
    select(h, *s, row, false);
    reveal_column(*s);
    InvalidateRect(h, nullptr, FALSE);
    return true;
}

bool grid_copy_selection(HWND h) noexcept {
    auto s = state(h);
    if (!s || !s->style.selectable || !grid_selected_count(h))
        return false;
    try {
        std::wstring output;
        auto range = cell_range(*s);
        if (s->style.cell_selection && !range.valid())
            return false;
        int left = s->style.cell_selection ? range.left : 0,
            right = s->style.cell_selection ? range.right : s->n - 1;
        auto append = [&](int a, int b) noexcept {
            try {
                for (int row = a; row < b; ++row) {
                    for (int col = left; col <= right; ++col) {
                        wchar_t value[512]{};
                        s->text(s->context, row, col, value, 512);
                        value[511] = 0;
                        if (output.size() + wcslen(value) + 3 > detail::clipboard_text_limit)
                            return false;
                        if (col != left)
                            output += L'\t';
                        grid_append_tsv_cell(output, value);
                        if (output.size() > detail::clipboard_text_limit)
                            return false;
                    }
                    output += L"\r\n";
                }
                return true;
            } catch (...) {
                return false;
            }
        };
        bool ok = s->style.cell_selection ? append(range.top, range.bottom + 1)
                  : s->multiple           ? s->selection.visit(append)
                                          : append(s->selected, s->selected + 1);
        if (!ok || output.empty())
            return false;
        return detail::copy_clipboard_text(h, output);
    } catch (...) {
        return false;
    }
}

bool grid_set_paste(HWND h, GridPaste paste) noexcept {
    auto s = state(h);
    if (!s)
        return false;
    s->paste = paste;
    return true;
}

bool grid_paste_text(HWND h, const wchar_t *text, size_t length) noexcept {
    auto s = state(h);
    if (!s || !s->paste || !s->style.cell_selection || !s->style.selectable || !IsWindowEnabled(h) ||
        s->editor || !text || s->selected < 0)
        return false;
    GridTsv data;
    if (!grid_parse_tsv(std::wstring_view(text, length), data))
        return false;
    const int row = s->selected, col = s->column;
    if (row >= s->rows || col < 0 || col >= s->n || data.rows > s->rows - row || data.columns > s->n - col)
        return false;
    try {
        std::vector<const wchar_t *> values;
        values.reserve(data.cells.size());
        for (int r = 0; r < data.rows; ++r)
            for (int c = 0; c < data.columns; ++c) {
                if (s->edit_column >= 0 && col + c != s->edit_column)
                    return false;
                auto spec = s->spec ? s->spec(s->context, row + r, col + c) : GridEditSpec{};
                auto &value = data.cells[static_cast<size_t>(r) * data.columns + c];
                if (spec.kind == GridEditKind::ReadOnly)
                    return false;
                if (spec.kind == GridEditKind::Fixed) {
                    int units = 0;
                    if (spec.digits > 6 || spec.minimum > spec.maximum ||
                        !parse_fixed(value.c_str(), spec.digits, units) || units < spec.minimum ||
                        units > spec.maximum)
                        return false;
                }
                if (spec.kind == GridEditKind::Boolean && value != L"0" && value != L"1")
                    return false;
                if (spec.kind == GridEditKind::Choice) {
                    bool match = false;
                    if (!spec.choices || spec.choice_count < 1 || spec.choice_count > 4096)
                        return false;
                    for (int i = 0; i < spec.choice_count; ++i)
                        if (spec.choices[i] && value == spec.choices[i]) {
                            match = true;
                            break;
                        }
                    if (!match)
                        return false;
                }
                values.push_back(value.c_str());
            }
        if (!s->paste(s->context, row, col, data.rows, data.columns, values.data()))
            return false;
        grid_select_cells(h, row, col, row + data.rows - 1, col + data.columns - 1);
        return true;
    } catch (...) {
        return false;
    }
}

bool grid_paste_selection(HWND h) noexcept {
    if (!state(h))
        return false;
    std::wstring value;
    return detail::read_clipboard_text(h, value) && grid_paste_text(h, value.data(), value.size());
}

}
