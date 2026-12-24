#pragma once
#include <windows.h>
#include <memory>
#include <ostream>

namespace studio {
struct Page {
    HWND hwnd{};
    virtual ~Page() = default;
};

using PagePtr = std::unique_ptr<Page>;

template <class State> struct OwnedPage final : Page {
    State state{};

    ~OwnedPage() override {
        if (hwnd && IsWindow(hwnd))
            DestroyWindow(hwnd);
    }
};

template <class State>
PagePtr make_page(HWND parent, const wchar_t *cls, WNDPROC proc, const wchar_t *title,
                  bool floating = false) {
    auto page = std::make_unique<OwnedPage<State>>();
    auto instance = GetModuleHandleW(nullptr);
    WNDCLASSW wc{}; // WM_SIZE handlers explicitly invalidate their layout; no class-wide erase on every drag.
    wc.style = 0;
    wc.lpfnWndProc = proc;
    wc.hInstance = instance;
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.lpszClassName = cls;
    if (!RegisterClassW(&wc) && GetLastError() != ERROR_CLASS_ALREADY_EXISTS)
        return {};
    page->hwnd = CreateWindowExW(
        floating ? 0 : WS_EX_CONTROLPARENT, cls, title,
        floating ? (WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN) : (WS_CHILD | WS_CLIPCHILDREN | WS_CLIPSIBLINGS),
        floating ? CW_USEDEFAULT : 0, floating ? CW_USEDEFAULT : 0, floating ? 760 : 1, floating ? 320 : 1,
        parent, nullptr, instance, &page->state);
    if (!page->hwnd)
        return {};
    return page;
}

PagePtr progress(HWND);
PagePtr icons(HWND);
PagePtr controls(HWND);
PagePtr extras(HWND);
PagePtr graphs(HWND);
PagePtr scrollbars(HWND);
PagePtr frame(HWND);
PagePtr advanced(HWND);
PagePtr diagnostics(HWND);
PagePtr cards(HWND);
PagePtr rgb(HWND);
PagePtr lists(HWND);
PagePtr desktop(HWND);
PagePtr actions(HWND);
PagePtr telemetry(HWND);
PagePtr designer(HWND);
PagePtr source_editor(HWND);
bool source_can_leave(HWND);
bool smoke_source_editor(HWND);
PagePtr next_generation(HWND);
PagePtr catalog(HWND);
PagePtr themes(HWND);
bool smoke_catalog(HWND);
bool smoke_designer(HWND);
int benchmark(std::ostream &);
}
