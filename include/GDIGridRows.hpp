#pragma once
#include <algorithm>
#include <cstdint>
#include <vector>

namespace gdi_engine {
// Optional host-side view for virtual Grid. No text copies. In the unfiltered,
// ungrouped case even a billion rows need no index allocation. Group IDs are
// host-defined, nonnegative. Groups appear in numeric ID order, rows stable.
struct GridViewRow {
    int source = -1, group = -1;
    bool header = false;
};

class GridRowView {
    int source_count_ = 0;
    bool identity_ = true, grouped_ = false;
    std::vector<GridViewRow> rows_;
    std::vector<int> reverse_;

public:
    using Filter = bool (*)(void *, int) noexcept;
    using Group = int (*)(void *, int) noexcept;

    bool refresh(int count, void *context, Filter filter = nullptr, Group group = nullptr) noexcept {
        if (count < 0)
            return false;
        if (!filter && !group) {
            std::vector<GridViewRow>().swap(rows_);
            std::vector<int>().swap(reverse_);
            source_count_ = count;
            identity_ = true;
            return true;
        }
        try {
            std::vector<GridViewRow> next;
            constexpr std::size_t max_rows = 2000000;
            for (int i = 0; i < count; ++i) {
                if (filter && !filter(context, i))
                    continue;
                int g = group ? group(context, i) : -1;
                if (group && g < 0)
                    return false;
                if (next.size() >= max_rows)
                    return false;
                next.push_back({i, g, false});
            }
            if (group) {
                std::stable_sort(next.begin(), next.end(), [](auto a, auto b) { return a.group < b.group; });
                std::vector<GridViewRow> grouped;
                int previous = -1;
                for (auto r : next) {
                    if (r.group != previous) {
                        if (grouped.size() >= max_rows)
                            return false;
                        grouped.push_back({-1, r.group, true});
                        previous = r.group;
                    }
                    if (grouped.size() >= max_rows)
                        return false;
                    grouped.push_back(r);
                }
                next.swap(grouped);
            }
            // Use a bounded dense reverse index only for grouped views with a reasonable source count.
            std::vector<int> reverse;
            if (group && count <= int(max_rows)) {
                reverse.assign(count, -1);
                for (std::size_t i = 0; i < next.size(); ++i)
                    if (!next[i].header)
                        reverse[next[i].source] = int(i);
            }
            rows_.swap(next);
            reverse_.swap(reverse);
            grouped_ = group != nullptr;
            source_count_ = count;
            identity_ = false;
            return true;
        } catch (...) {
            return false;
        }
    }

    int size() const noexcept {
        return identity_ ? source_count_ : int(rows_.size());
    }

    GridViewRow at(int row) const noexcept {
        if (row < 0 || row >= size())
            return {};
        return identity_ ? GridViewRow{row, -1, false} : rows_[row];
    }

    // Return visible index of a source row, or -1 if filtered out. Identity is O(1).
    int visible_index(int source) const noexcept {
        if (source < 0 || source >= source_count_)
            return -1;
        if (identity_)
            return source;
        if (!reverse_.empty())
            return reverse_[source];
        if (!grouped_) {
            auto it = std::lower_bound(rows_.begin(), rows_.end(), source,
                                       [](const GridViewRow &r, int id) { return r.source < id; });
            return it != rows_.end() && it->source == source ? int(it - rows_.begin()) : -1;
        }
        for (std::size_t i = 0; i < rows_.size(); ++i)
            if (!rows_[i].header && rows_[i].source == source)
                return int(i);
        return -1;
    }

    int source_index(int visible) const noexcept {
        return at(visible).source;
    }

    bool is_group_header(int visible) const noexcept {
        return at(visible).header;
    }

    std::size_t index_bytes() const noexcept {
        return rows_.capacity() * sizeof(GridViewRow) + reverse_.capacity() * sizeof(int);
    }
};
}
