#include "GDILoading.hpp"
#include <commctrl.h>
#include <vector>

namespace gdi_engine {
namespace {
constexpr UINT_PTR subclass_id = 0x4C474C44;

struct Entry {
    HWND hwnd;
    RECT region;
    unsigned interval;
    ULONGLONG next;
    unsigned slot = 0;
    ULONGLONG until = 0;
};

thread_local std::vector<Entry> entries;
thread_local UINT_PTR timer = 0;
thread_local unsigned period = 0;

bool visible(HWND h) noexcept {
    return IsWindowVisible(h) && IsWindowEnabled(h) && !IsIconic(GetAncestor(h, GA_ROOT));
}

void sync() noexcept;
LRESULT CALLBACK proc(HWND, UINT, WPARAM, LPARAM, UINT_PTR, DWORD_PTR);

bool contains(HWND h) noexcept {
    return std::any_of(entries.begin(), entries.end(), [=](const Entry &e) { return e.hwnd == h; });
}

void CALLBACK tick(HWND, UINT, UINT_PTR id, DWORD) {
    if (id != timer)
        return;
    auto now = GetTickCount64();
    for (auto &e : entries)
        if (visible(e.hwnd) && now >= e.next) {
            InvalidateRect(e.hwnd, &e.region, FALSE);
            e.next = now + e.interval;
        }
    sync();
}

void sync() noexcept {
    auto now = GetTickCount64();
    // Expired finite slots are removed even if the host never calls sample().
    for (auto it = entries.begin(); it != entries.end();) {
        if (it->until && now >= it->until) {
            HWND h = it->hwnd;
            InvalidateRect(h, &it->region, FALSE);
            it = entries.erase(it);
            if (!contains(h))
                RemoveWindowSubclass(h, proc, subclass_id);
        } else
            ++it;
    }
    unsigned next = 0;
    for (const auto &e : entries)
        if (visible(e.hwnd))
            next = next ? std::min(next, e.interval) : e.interval;
    if (next == period && timer)
        return;
    if (timer) {
        KillTimer(nullptr, timer);
        timer = 0;
    }
    period = 0;
    if (next) {
        timer = SetTimer(nullptr, 0, next, tick);
        if (timer)
            period = next;
    }
    if (entries.empty())
        std::vector<Entry>().swap(entries);
}

void remove(HWND h, unsigned slot = 2) noexcept {
    entries.erase(
        std::remove_if(entries.begin(), entries.end(),
                       [=](const Entry &e) { return e.hwnd == h && (slot == 2 || e.slot == slot); }),
        entries.end());
    if (!contains(h))
        RemoveWindowSubclass(h, proc, subclass_id);
    sync();
}

LRESULT CALLBACK proc(HWND h, UINT m, WPARAM w, LPARAM l, UINT_PTR id, DWORD_PTR) {
    if (m == WM_NCDESTROY) {
        RemoveWindowSubclass(h, proc, id);
        remove(h);
        return DefSubclassProc(h, m, w, l);
    }
    if (m == WM_PAINT || m == WM_SHOWWINDOW || m == WM_ENABLE || m == WM_WINDOWPOSCHANGED)
        sync();
    return DefSubclassProc(h, m, w, l);
}

bool set_slot(HWND h, bool active, RECT region, unsigned interval, unsigned slot, ULONGLONG until) noexcept {
    if (!h || GetWindowThreadProcessId(h, nullptr) != GetCurrentThreadId())
        return false;
    if (!active) {
        if (std::any_of(entries.begin(), entries.end(),
                        [=](const Entry &e) { return e.hwnd == h && e.slot == slot; }))
            remove(h, slot);
        return true;
    }
    if (region.right <= region.left || region.bottom <= region.top)
        return false;
    auto it = std::find_if(entries.begin(), entries.end(),
                           [=](const Entry &e) { return e.hwnd == h && e.slot == slot; });
    if (it == entries.end()) {
        try {
            entries.push_back({h, region, interval, 0, slot, until});
        } catch (...) {
            return false;
        }
        if (!SetWindowSubclass(h, proc, subclass_id, 0)) {
            remove(h, slot);
            return false;
        }
    } else {
        it->region = region;
        it->interval = interval;
        it->until = until;
        it->next = 0;
    }
    sync();
    return !visible(h) || timer != 0;
}
}

bool set_loading_animation(HWND h, bool active, RECT region, LoadingStyle style) noexcept {
    return set_slot(h, active, region, loading_interval(style), 0, 0);
}

bool set_transition_animation(HWND h, bool active, RECT region, unsigned duration, unsigned fps) noexcept {
    LoadingStyle style;
    style.fps = fps;
    duration = std::min(duration, 60000u);
    return set_slot(h, active && duration, region, loading_interval(style), 1, GetTickCount64() + duration);
}

bool loading_animation_active() noexcept {
    return timer != 0;
}

bool loading_animation_active(HWND h) noexcept {
    return timer && h && visible(h) && std::any_of(entries.begin(), entries.end(), [=](const Entry &e) {
               return e.hwnd == h && e.slot == 0;
           });
}
}
