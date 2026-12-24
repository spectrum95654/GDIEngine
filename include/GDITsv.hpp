#pragma once
#include <string>
#include <string_view>
#include <vector>

namespace gdi_engine {
// Bounded rectangular TSV. Quoting follows spreadsheet conventions. Output is
// unchanged on failure. No allocation until an explicit copy/paste operation.
struct GridTsv {
    int rows = 0, columns = 0;
    std::vector<std::wstring> cells;
};

inline bool grid_parse_tsv(std::wstring_view input, GridTsv &out) noexcept {
    if (input.empty() || input.size() > 1024u * 1024u)
        return false;
    try {
        GridTsv t;
        std::wstring cell;
        int cols = 0;
        bool quoted = false, closed = false, start = true;
        auto finish_cell = [&]() {
            if (t.cells.size() >= 32768 || cell.size() > 511 || cols >= 32)
                return false;
            t.cells.push_back(std::move(cell));
            cell.clear();
            ++cols;
            start = true;
            closed = false;
            return true;
        };
        auto finish_row = [&]() {
            if (!finish_cell() || (t.rows && cols != t.columns))
                return false;
            t.columns = cols;
            ++t.rows;
            cols = 0;
            return true;
        };
        for (size_t i = 0; i < input.size(); ++i) {
            wchar_t c = input[i];
            if (c == 0)
                return false;
            if (quoted) {
                if (c == L'"') {
                    if (i + 1 < input.size() && input[i + 1] == L'"') {
                        cell += c;
                        ++i;
                    } else {
                        quoted = false;
                        closed = true;
                    }
                } else
                    cell += c;
            } else if (c == L'\t') {
                if (!finish_cell())
                    return false;
            } else if (c == L'\r' || c == L'\n') {
                if (c == L'\r' && i + 1 < input.size() && input[i + 1] == L'\n')
                    ++i;
                if (!finish_row())
                    return false;
            } else if (start && c == L'"') {
                quoted = true;
                start = false;
            } else {
                if (closed || c == L'"')
                    return false;
                cell += c;
                start = false;
            }
            if (cell.size() > 511)
                return false;
        }
        if (quoted)
            return false;
        if (cols || !start || !t.rows) {
            if (!finish_row())
                return false;
        }
        out = std::move(t);
        return true;
    } catch (...) {
        return false;
    }
}

inline void grid_append_tsv_cell(std::wstring &out, std::wstring_view cell) {
    if (cell.find_first_of(L"\t\r\n\"") == std::wstring_view::npos) {
        out.append(cell);
        return;
    }
    out += L'"';
    for (auto c : cell) {
        out += c;
        if (c == L'"')
            out += c;
    }
    out += L'"';
}
}
