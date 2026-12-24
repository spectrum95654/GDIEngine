#pragma once
#include "GDIGrid.hpp"
#include "GDIGridRows.hpp"
#include <cwchar>
#include <commctrl.h>
#include <utility>

namespace gdi_engine {
// Optional single-selection virtual view. Keep this object alive until the grid
// is destroyed; host owns data, callbacks and filter/group configuration.
// Group headings are ordinary read-only rows; selection is exposed as source ID
// (-1 for a heading). Native notifications continue to contain visible indices.
class ProjectedGrid {
    HWND grid_{};
    GridRowView view_;
    GridText text_{};
    GridEdit edit_{};
    void *context_{};

    static LRESULT CALLBACK lifetime(HWND h, UINT m, WPARAM w, LPARAM l, UINT_PTR id, DWORD_PTR ref) {
        if (m == WM_NCDESTROY) {
            auto self = reinterpret_cast<ProjectedGrid *>(ref);
            self->grid_ = nullptr;
            RemoveWindowSubclass(h, lifetime, id);
        }
        return DefSubclassProc(h, m, w, l);
    }

    static void text(void *p, int row, int col, wchar_t *buffer, int capacity) noexcept {
        auto &self = *static_cast<ProjectedGrid *>(p);
        if (!buffer || capacity < 1)
            return;
        buffer[0] = 0;
        auto r = self.view_.at(row);
        if (r.header) {
            if (col == 0)
                swprintf_s(buffer, capacity, L"Grupo %d", r.group);
            return;
        }
        if (r.source >= 0 && self.text_)
            self.text_(self.context_, r.source, col, buffer, capacity);
    }

    static bool edit(void *p, int row, int col, const wchar_t *value) noexcept {
        auto &self = *static_cast<ProjectedGrid *>(p);
        int source = self.view_.source_index(row);
        return source >= 0 && self.edit_ && self.edit_(self.context_, source, col, value);
    }

    static GridEditSpec spec(void *p, int row, int) noexcept {
        auto &self = *static_cast<ProjectedGrid *>(p);
        GridEditSpec s;
        if (!self.edit_ || self.view_.source_index(row) < 0)
            s.kind = GridEditKind::ReadOnly;
        return s;
    }

public:
    ProjectedGrid() = default;
    ProjectedGrid(const ProjectedGrid &) = delete;
    ProjectedGrid &operator=(const ProjectedGrid &) = delete;

    ~ProjectedGrid() {
        destroy();
    }

    HWND hwnd() const noexcept {
        return grid_;
    }

    void destroy() noexcept {
        if (grid_ && IsWindow(grid_))
            DestroyWindow(grid_);
        grid_ = nullptr;
    }

    bool create(HWND parent, int id, const GridColumn *cols, int columns, int count, GridText read,
                void *context, GridEdit commit = nullptr) noexcept {
        if (grid_ || !read || !view_.refresh(count, nullptr))
            return false;
        text_ = read;
        edit_ = commit;
        context_ = context;
        grid_ = create_grid(parent, id, cols, columns, view_.size(), text, this);
        if (!grid_)
            return false;
        if (!SetWindowSubclass(grid_, lifetime, 0x47445047, reinterpret_cast<DWORD_PTR>(this))) {
            destroy();
            return false;
        }
        if (edit_ && (!grid_set_editor(grid_, edit) || !grid_set_edit_spec(grid_, spec))) {
            destroy();
            return false;
        }
        return true;
    }

    // Caller supplies the current source count; model update is transactional.
    // Selection is preserved by source index, not by visible index. Reordering the
    // host data requires the host to maintain a separate stable record identifier.
    bool refresh(int count, GridRowView::Filter filter = nullptr,
                 GridRowView::Group group = nullptr) noexcept {
        if (!grid_ || !IsWindow(grid_) || GetWindowThreadProcessId(grid_, nullptr) != GetCurrentThreadId())
            return false;
        auto selected = selected_source();
        GridRowView next;
        if (!next.refresh(count, context_, filter, group))
            return false;
        (void)grid_end_edit(grid_, false);
        auto old = std::move(view_);
        view_ = std::move(next);
        if (!grid_set_rows(grid_, view_.size())) {
            view_ = std::move(old);
            return false;
        }
        grid_select(grid_, view_.visible_index(selected));
        InvalidateRect(grid_, nullptr, FALSE);
        return true;
    }

    int selected_source() const noexcept {
        return grid_ ? view_.source_index(grid_selection(grid_)) : -1;
    }

    int source_row(int visible) const noexcept {
        return view_.source_index(visible);
    }

    bool select_source(int source) noexcept {
        if (!grid_)
            return false;
        int visible = view_.visible_index(source);
        return source < 0 ? grid_select(grid_, -1) : visible >= 0 && grid_select(grid_, visible);
    }

    const GridRowView &projection() const noexcept {
        return view_;
    }
};
}
