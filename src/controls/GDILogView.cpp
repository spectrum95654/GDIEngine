#include "detail/GDIClipboard.hpp"
#include "GDIGrid.hpp"
#include <commctrl.h>
#include <vector>
#include <string>
#include <memory>
#include <cwchar>
#include <new>

namespace gdi_engine {
namespace {
constexpr UINT_PTR log_id = 0x5B2;

struct LogView {
    LogRead read;
    void *context;
    int rows = 0;
    unsigned mask = log_all_severities;
    std::wstring query;
    std::vector<int> matches;
    bool follow = false;

    bool filtered() const noexcept {
        return mask != log_all_severities || !query.empty();
    }

    int size() const noexcept {
        return filtered() ? static_cast<int>(matches.size()) : rows;
    }

    int source(int i) const noexcept {
        return i >= 0 && i < size() ? (filtered() ? matches[i] : i) : -1;
    }
};

LRESULT CALLBACK proc(HWND, UINT, WPARAM, LPARAM, UINT_PTR, DWORD_PTR);

LogView *get(HWND h) {
    DWORD_PTR p = 0;
    return h && GetWindowThreadProcessId(h, nullptr) == GetCurrentThreadId() &&
                   GetWindowSubclass(h, proc, log_id, &p)
               ? reinterpret_cast<LogView *>(p)
               : nullptr;
}

bool fetch(const LogView &s, int row, LogRecord &out) {
    if (row < 0 || !s.read(s.context, row, out))
        return false;
    out.time[31] = out.message[511] = 0;
    return static_cast<unsigned>(out.severity) < 5;
}

const wchar_t *level(LogSeverity v) {
    switch (v) {
    case LogSeverity::Info:
        return L"INFO";
    case LogSeverity::Success:
        return L"OK";
    case LogSeverity::Warning:
        return L"WARN";
    case LogSeverity::Error:
        return L"ERROR";
    default:
        return L"DEBUG";
    }
}

bool contains(const wchar_t *text, const std::wstring &search) {
    if (search.empty())
        return true;
    auto n = static_cast<int>(wcslen(text)), m = static_cast<int>(search.size());
    for (int i = 0; i <= n - m; ++i)
        if (CompareStringOrdinal(text + i, m, search.c_str(), m, TRUE) == CSTR_EQUAL)
            return true;
    return false;
}

bool rebuild(HWND h, LogView &s, int rows, unsigned mask, const std::wstring &query) noexcept {
    if (rows < 0 || mask > log_all_severities || query.size() > 127)
        return false;
    try {
        std::wstring q = query;
        std::vector<int> next;
        if (mask != log_all_severities || !q.empty()) {
            if (mask)
                for (int i = 0; i < rows; ++i) {
                    LogRecord r{};
                    if (fetch(s, i, r) && (mask & (1u << static_cast<unsigned>(r.severity))) &&
                        (contains(r.message, q) || contains(r.time, q) || contains(level(r.severity), q)))
                        next.push_back(i);
                }
        }
        s.rows = rows;
        s.mask = mask;
        s.query.swap(q);
        s.matches.swap(next);
        grid_select(h, -1);
        if (!grid_set_rows(h, s.size()))
            return false;
        if (s.follow && s.size())
            grid_scroll_to(h, s.size() - 1);
        return true;
    } catch (...) {
        return false;
    }
}

void text(void *context, int row, int col, wchar_t *buffer, int capacity) noexcept {
    auto s = static_cast<LogView *>(context);
    if (capacity <= 0)
        return;
    buffer[0] = 0;
    LogRecord r{};
    if (!fetch(*s, s->source(row), r))
        return;
    const wchar_t *v = col == 0 ? r.time : col == 1 ? level(r.severity) : r.message;
    lstrcpynW(buffer, v, capacity);
}

GridCellVisual visual(void *context, int row, int col) noexcept {
    if (col != 1)
        return {};
    auto s = static_cast<LogView *>(context);
    LogRecord r{};
    if (!fetch(*s, s->source(row), r))
        return {};
    NoticeKind k = r.severity == LogSeverity::Success   ? NoticeKind::Success
                   : r.severity == LogSeverity::Warning ? NoticeKind::Warning
                   : r.severity == LogSeverity::Error   ? NoticeKind::Error
                   : r.severity == LogSeverity::Debug   ? NoticeKind::Inactive
                                                        : NoticeKind::Info;
    return {CLR_INVALID, true, k, nullptr, true};
}

LRESULT CALLBACK proc(HWND h, UINT m, WPARAM w, LPARAM l, UINT_PTR id, DWORD_PTR ref) {
    auto s = reinterpret_cast<LogView *>(ref);
    if (m == WM_NCDESTROY) {
        RemoveWindowSubclass(h, proc, id);
        auto result = DefSubclassProc(h, m, w, l);
        delete s;
        return result;
    }
    if (m == WM_KEYDOWN && w == 'C' && (GetKeyState(VK_CONTROL) & 0x8000)) {
        log_view_copy(h);
        return 0;
    }
    return DefSubclassProc(h, m, w, l);
}
}

HWND create_log_view(HWND parent, int id, int rows, LogRead read, void *context) noexcept {
    if (rows < 0 || !read)
        return nullptr;
    auto s = std::unique_ptr<LogView>(new (std::nothrow) LogView{read, context, rows});
    if (!s)
        return nullptr;
    const GridColumn cols[] = {{L"Hora", 115}, {L"Nivel", 85}, {L"Mensaje", 450}};
    auto h = create_grid(parent, id, cols, 3, rows, text, s.get());
    if (!h)
        return nullptr;
    if (!grid_set_multiple(h, true) || !grid_set_visual(h, visual) ||
        !SetWindowSubclass(h, proc, log_id, reinterpret_cast<DWORD_PTR>(s.get()))) {
        DestroyWindow(h);
        return nullptr;
    }
    s.release();
    return h;
}

bool log_view_refresh(HWND h, int rows) noexcept {
    auto s = get(h);
    if (!s || rows < 0)
        return false;
    if (!s->filtered()) {
        s->rows = rows;
        bool ok = grid_set_rows(h, rows);
        if (ok && s->follow && rows)
            grid_scroll_to(h, rows - 1);
        return ok;
    }
    return rebuild(h, *s, rows, s->mask, s->query);
}

bool log_view_filter(HWND h, unsigned mask, const wchar_t *search) noexcept {
    auto s = get(h);
    if (!s || mask > log_all_severities)
        return false;
    try {
        std::wstring q;
        if (search) {
            for (int i = 0; search[i]; ++i) {
                if (i >= 127)
                    return false;
                q.push_back(search[i]);
            }
        }
        return rebuild(h, *s, s->rows, mask, q);
    } catch (...) {
        return false;
    }
}

bool log_view_follow_tail(HWND h, bool enabled) noexcept {
    auto s = get(h);
    if (!s)
        return false;
    s->follow = enabled;
    if (enabled && s->size())
        grid_scroll_to(h, s->size() - 1);
    return true;
}

int log_view_source_row(HWND h, int visible) noexcept {
    auto s = get(h);
    return s ? s->source(visible) : -1;
}

bool log_view_copy(HWND h) noexcept {
    auto s = get(h);
    if (!s || !grid_selected_count(h))
        return false;
    try {
        std::wstring value;

        struct Copy {
            LogView *view;
            std::wstring *output;
        };

        Copy copy{s, &value};
        auto append = [](void *context, int first, int last) noexcept {
            auto &c = *static_cast<Copy *>(context);
            try {
                for (int i = first; i < last; ++i) {
                    LogRecord r{};
                    if (!fetch(*c.view, c.view->source(i), r))
                        continue;
                    auto extra = wcslen(r.time) + wcslen(level(r.severity)) + wcslen(r.message) + 4;
                    if (extra > detail::clipboard_text_limit - c.output->size())
                        return false;
                    *c.output += r.time;
                    *c.output += L'\t';
                    *c.output += level(r.severity);
                    *c.output += L'\t';
                    *c.output += r.message;
                    *c.output += L"\r\n";
                }
                return true;
            } catch (...) {
                return false;
            }
        };
        if (!grid_visit_selection(h, append, &copy))
            return false;
        if (value.empty())
            return false;
        return detail::copy_clipboard_text(h, value);
    } catch (...) {
        return false;
    }
}
}
