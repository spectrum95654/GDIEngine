#include "GDIInput.hpp"
#include <commctrl.h>
#include <new>
#include <string>

namespace gdi_engine {
namespace {
constexpr UINT_PTR shortcut_id = 0x5909;

struct State {
    Shortcut value;
};

LRESULT CALLBACK shortcut_proc(HWND, UINT, WPARAM, LPARAM, UINT_PTR, DWORD_PTR);

State *state(HWND h) noexcept {
    DWORD_PTR p = 0;
    return h && GetWindowThreadProcessId(h, nullptr) == GetCurrentThreadId() &&
                   GetWindowSubclass(h, shortcut_proc, shortcut_id, &p)
               ? reinterpret_cast<State *>(p)
               : nullptr;
}

bool valid(Shortcut s) {
    return s.key <= 255 && !(s.modifiers & ~(MOD_CONTROL | MOD_SHIFT | MOD_ALT | MOD_WIN)) &&
           (!s.modifiers || s.key);
}

void text(HWND h, Shortcut s) {
    wchar_t name[64]{};
    UINT scan = MapVirtualKeyW(s.key, MAPVK_VK_TO_VSC);
    if (s.key == VK_LEFT || s.key == VK_RIGHT || s.key == VK_UP || s.key == VK_DOWN || s.key == VK_INSERT ||
        s.key == VK_DELETE || s.key == VK_HOME || s.key == VK_END || s.key == VK_PRIOR || s.key == VK_NEXT)
        scan |= 0x100;
    GetKeyNameTextW(LONG(scan << 16), name, 64);
    std::wstring v;
    if (s.modifiers & MOD_CONTROL)
        v += L"Ctrl + ";
    if (s.modifiers & MOD_ALT)
        v += L"Alt + ";
    if (s.modifiers & MOD_SHIFT)
        v += L"Shift + ";
    if (s.modifiers & MOD_WIN)
        v += L"Win + ";
    if (s.key) {
        if (*name)
            v += name;
        else
            v += std::to_wstring(s.key);
    }
    SetWindowTextW(h, s.key ? v.c_str() : L"");
}

LRESULT CALLBACK shortcut_proc(HWND h, UINT m, WPARAM w, LPARAM l, UINT_PTR id, DWORD_PTR ref) {
    auto s = reinterpret_cast<State *>(ref);
    if (m == WM_NCDESTROY) {
        RemoveWindowSubclass(h, shortcut_proc, id);
        delete s;
        return DefSubclassProc(h, m, w, l);
    }
    if (m == WM_GETDLGCODE) {
        auto msg = reinterpret_cast<const MSG *>(l);
        if (msg && (msg->wParam == VK_TAB || msg->wParam == VK_ESCAPE))
            return 0;
        return DLGC_WANTALLKEYS;
    }
    if (m == WM_KEYDOWN || m == WM_SYSKEYDOWN) {
        if (w == VK_TAB || w == VK_ESCAPE)
            return DefSubclassProc(h, m, w, l);
        if (w == VK_SHIFT || w == VK_CONTROL || w == VK_MENU || w == VK_LWIN || w == VK_RWIN)
            return 0;
        Shortcut next{};
        if (w != VK_BACK && w != VK_DELETE) {
            next.key = static_cast<unsigned>(w);
            if (GetKeyState(VK_CONTROL) < 0)
                next.modifiers |= MOD_CONTROL;
            if (GetKeyState(VK_MENU) < 0)
                next.modifiers |= MOD_ALT;
            if (GetKeyState(VK_SHIFT) < 0)
                next.modifiers |= MOD_SHIFT;
            if (GetKeyState(VK_LWIN) < 0 || GetKeyState(VK_RWIN) < 0)
                next.modifiers |= MOD_WIN;
        }
        if (valid(next) && (next.key != s->value.key || next.modifiers != s->value.modifiers)) {
            int idc = GetDlgCtrlID(h);
            auto parent = GetParent(h);
            if (set_shortcut(h, next) && IsWindow(h))
                SendMessageW(parent, WM_COMMAND, MAKEWPARAM(idc, GDI_ENGINE_SHORTCUT_CHANGED),
                             reinterpret_cast<LPARAM>(h));
        }
        return 0;
    }
    if (m == WM_CHAR || m == WM_SYSCHAR || m == WM_PASTE || m == WM_CUT || m == WM_CLEAR)
        return 0;
    return DefSubclassProc(h, m, w, l);
}
}

HWND create_password_input(HWND p, int id, const wchar_t *v) noexcept {
    auto h = create_input(p, id, v);
    if (h) {
        SetWindowLongPtrW(h, GWL_STYLE, GetWindowLongPtrW(h, GWL_STYLE) | ES_PASSWORD);
        SendMessageW(h, EM_SETPASSWORDCHAR, 0x25CF, 0);
        SetPropW(h, L"GDI.Password", reinterpret_cast<HANDLE>(1));
        InvalidateRect(h, nullptr, FALSE);
    }
    return h;
}

bool set_password_visible(HWND h, bool show) noexcept {
    if (!h || GetWindowThreadProcessId(h, nullptr) != GetCurrentThreadId() || !GetPropW(h, L"GDI.Password"))
        return false;
    SendMessageW(h, EM_SETPASSWORDCHAR, show ? 0 : 0x25CF, 0);
    InvalidateRect(h, nullptr, FALSE);
    return true;
}

bool password_visible(HWND h) noexcept {
    return h && GetPropW(h, L"GDI.Password") && !SendMessageW(h, EM_GETPASSWORDCHAR, 0, 0);
}

HWND create_shortcut_input(HWND p, int id, Shortcut initial) noexcept {
    if (!valid(initial))
        return nullptr;
    auto h = create_input(p, id, L"");
    if (!h)
        return nullptr;
    auto s = new (std::nothrow) State{initial};
    if (!s || !SetWindowSubclass(h, shortcut_proc, shortcut_id, reinterpret_cast<DWORD_PTR>(s))) {
        delete s;
        DestroyWindow(h);
        return nullptr;
    }
    SendMessageW(h, EM_SETREADONLY, TRUE, 0);
    try {
        text(h, initial);
    } catch (...) {
        DestroyWindow(h);
        return nullptr;
    }
    return h;
}

bool get_shortcut(HWND h, Shortcut &v) noexcept {
    auto s = state(h);
    if (!s)
        return false;
    v = s->value;
    return true;
}

bool set_shortcut(HWND h, Shortcut v) noexcept {
    auto s = state(h);
    if (!s || !valid(v))
        return false;
    try {
        s->value = v;
        text(h, v);
        return true;
    } catch (...) {
        return false;
    }
}
}
