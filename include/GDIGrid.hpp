#pragma once
#include "GDITheme.hpp"
#include "GDIGridModel.hpp"

namespace gdi_engine {
// Optional custom GDI grid. Copies up to 32 column names; does not store any rows.
// The host supplies text into a bounded buffer for visible cells only; callback
// must not mutate/destroy the grid, pump messages or throw. UI thread only.
struct GridColumn {
    const wchar_t *title;
    int width;
};

struct GridStyle {
    int row_height = 28, header_height = 30;
    bool alternate = false, horizontal_lines = true, vertical_lines = false;
    bool circular_checks = false;
    bool hover = true, rounded_border = true, selectable = true;
    bool cell_selection = false, center_values = false, accent_header = false, stretch_last = false;
};

using GridIconPainter = void (*)(HDC, RECT, COLORREF, COLORREF) noexcept;

struct GridCellVisual {
    COLORREF color = CLR_INVALID;
    bool show_icon = false;
    NoticeKind icon = NoticeKind::Info;
    GridIconPainter painter = nullptr;
    bool semantic_color = false;
};

using GridVisual = GridCellVisual (*)(void *, int, int) noexcept;
bool grid_set_style(HWND, const GridStyle &) noexcept;
// Freeze leading columns; the last column always remains scrollable. Narrow
// viewports may temporarily reduce the active count without losing preference.
bool grid_set_frozen_columns(HWND, int count) noexcept;
int grid_frozen_columns(HWND) noexcept;
bool grid_set_visual(HWND, GridVisual) noexcept;
bool grid_fit_columns(HWND) noexcept;
bool grid_copy_selection(HWND) noexcept;
// Atomic host transaction: validate ALL cells before mutating any model data.
// Values are row-major, borrowed for the duration of the callback only.
using GridPaste = bool (*)(void *, int row, int column, int rows, int columns,
                           const wchar_t *const *values) noexcept;
bool grid_set_paste(HWND, GridPaste) noexcept;
bool grid_paste_text(HWND, const wchar_t *, size_t length) noexcept;
bool grid_paste_selection(HWND) noexcept;
// Cell mode only: rectangular range, independent of row multi-selection.
GridCellRange grid_cell_selection(HWND) noexcept;
bool grid_select_cells(HWND, int anchor_row, int anchor_column, int row, int column) noexcept;
using GridText = void (*)(void *context, int row, int column, wchar_t *buffer, int capacity) noexcept;
inline constexpr UINT GDI_ENGINE_GRID_SELECTION = static_cast<UINT>(-1810),
                      GDI_ENGINE_GRID_SORT = static_cast<UINT>(-1811);

struct GridNotification {
    NMHDR hdr;
    int row, column;
    bool ascending;
};

HWND create_grid(HWND parent, int id, const GridColumn *columns, int count, int rows, GridText text,
                 void *context) noexcept;
bool grid_set_rows(HWND grid, int rows) noexcept;
int grid_selection(HWND grid) noexcept;
bool grid_select(HWND grid, int row) noexcept;                      // silent, -1 clears selection
bool grid_set_sort(HWND grid, int column, bool ascending) noexcept; // visual indicator only; host sorts
// Optional selection mode. Row indices refer to the current host ordering.
bool grid_set_multiple(HWND grid, bool multiple) noexcept;
bool grid_row_selected(HWND grid, int row) noexcept;
std::int64_t grid_selected_count(HWND grid) noexcept;
bool grid_select_range(HWND grid, int first, int last_exclusive, bool selected) noexcept;
// One temporary EDIT. Host validates and stores on Enter; false retains editor.
// Callbacks must not reenter the grid, pump messages or destroy windows.
using GridEdit = bool (*)(void *context, int row, int column, const wchar_t *value) noexcept;
bool grid_set_editor(HWND grid, GridEdit commit, int column = -1) noexcept;
// Optional per-cell metadata. Choice labels must remain valid through the picker.
enum class GridEditKind { Text, Fixed, Boolean, Choice, ReadOnly };

struct GridEditSpec {
    GridEditKind kind = GridEditKind::Text;
    unsigned digits = 0;
    int minimum = INT32_MIN, maximum = INT32_MAX;
    bool checked = false;
    const wchar_t *const *choices = nullptr;
    int choice_count = 0, selected = -1;
};

using GridSpec = GridEditSpec (*)(void *context, int row, int column) noexcept;
// Optional picker injected by host (e.g. popup_choose_option from popup module).
// Returns selected index, or -1 on cancel. No dependency of grid on popup.
using GridChoicePicker = int (*)(HWND anchor, POINT screen, const wchar_t *const *labels, int count,
                                 int selected) noexcept;
bool grid_set_edit_spec(HWND grid, GridSpec spec, GridChoicePicker picker = nullptr) noexcept;
bool grid_begin_edit(HWND grid, int row, int column) noexcept;
bool grid_end_edit(HWND grid, bool commit) noexcept;

// Tree adapter: host supplies an indexed view of visible nodes, no HWND per node.
struct GridTreeNode {
    int depth = 0;
    bool branch = false, expanded = false;
    int check = -1;
};

using GridTreeInfo = GridTreeNode (*)(void *context, int row) noexcept;
// Toggle returns new visible node count, or -1 to refuse. Host updates its model.
using GridTreeToggle = int (*)(void *context, int row) noexcept;
bool grid_set_tree(HWND grid, GridTreeInfo info, GridTreeToggle toggle) noexcept;
// check: -1 hidden, 0 unchecked, 1 checked, 2 mixed. Independent of row selection.
// The host owns the value; return true after accepting the requested state.
using GridTreeCheck = bool (*)(void *context, int row, bool checked) noexcept;
bool grid_set_tree_check(HWND grid, GridTreeCheck check) noexcept;
// Convenience property editor: two columns, only value column is editable.
HWND create_property_grid(HWND parent, int id, int rows, GridText text, GridEdit commit,
                          void *context) noexcept;
}

namespace gdi_engine {
// Scroll without changing selection (also used by log follow-tail).
bool grid_scroll_to(HWND grid, int row) noexcept;
// Enumerate selected half-open intervals; visitor returns false to stop.
// Visitor must not mutate the grid, pump messages or destroy windows.
using GridSelectionVisit = bool (*)(void *context, int first, int last) noexcept;
bool grid_visit_selection(HWND grid, GridSelectionVisit visit, void *context) noexcept;
enum class LogSeverity : unsigned { Info, Success, Warning, Error, Debug };

struct LogRecord {
    LogSeverity severity = LogSeverity::Info;
    wchar_t time[32]{};
    wchar_t message[512]{};
};

using LogRead = bool (*)(void *context, int row, LogRecord &record) noexcept;
// Source stays in the host. Filter refresh is explicit, copies only matching
// row indices, never log text. Unfiltered view needs no index array.
// Callback may not reenter the view, pump messages or destroy windows.
HWND create_log_view(HWND parent, int id, int rows, LogRead read, void *context) noexcept;
bool log_view_refresh(HWND view, int rows) noexcept;
bool log_view_filter(HWND view, unsigned severity_mask, const wchar_t *search) noexcept;
bool log_view_follow_tail(HWND view, bool enabled) noexcept;
int log_view_source_row(HWND view, int visible_row) noexcept;
// Copies selected rows as TSV, capped at 1 Mi wchar_t; false if empty/too large.
bool log_view_copy(HWND view) noexcept;
inline constexpr unsigned log_all_severities = 31;
}

namespace gdi_engine {
struct GridHeaderGroup {
    const wchar_t *label;
    int first, count;
};

// Non-overlapping spans, copied by the grid; group row is not sortable.
bool grid_set_header_groups(HWND, const GridHeaderGroup *, int count) noexcept;
HWND create_matrix_grid(HWND parent, int id, const GridColumn *columns, int count, int rows, GridText text,
                        GridEdit commit, void *context, const GridHeaderGroup *groups,
                        int group_count) noexcept;
}
