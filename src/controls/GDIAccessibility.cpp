#include "GDIAccessibility.hpp"
#include <initguid.h>
#include <oleacc.h>
#include <objbase.h>
#include <UIAutomation.h>
#include <commctrl.h>
#include <atomic>
#include <new>
#include <string>
#include <vector>

namespace gdi_engine {
namespace {
constexpr UINT_PTR access_id = 0x590A, choice_id = 0x590B;

IAccPropServices *services() noexcept {
    IAccPropServices *p = nullptr;
    auto hr = CoCreateInstance(CLSID_AccPropServices, nullptr, CLSCTX_INPROC_SERVER, IID_IAccPropServices,
                               reinterpret_cast<void **>(&p));
    return SUCCEEDED(hr) ? p : nullptr;
}

LRESULT CALLBACK proc(HWND h, UINT m, WPARAM w, LPARAM l, UINT_PTR id, DWORD_PTR) {
    if (m == WM_NCDESTROY) {
        clear_accessible_metadata(h);
        RemoveWindowSubclass(h, proc, id);
    }
    return DefSubclassProc(h, m, w, l);
}

UINT choice_message() {
    static const auto m = RegisterWindowMessageW(L"GDIEngine.AccessibleChoice.090");
    return m;
}
class ChoiceProvider;
LRESULT CALLBACK choice_proc(HWND, UINT, WPARAM, LPARAM, UINT_PTR, DWORD_PTR);

class ChoiceProvider final : public IRawElementProviderSimple, public IValueProvider {
    std::atomic<ULONG> refs_{1};

public:
    std::atomic<HWND> window;
    std::wstring name;
    std::vector<std::wstring> labels;
    int (*get)(HWND) noexcept;
    bool (*set)(HWND, int) noexcept;
    unsigned change;
    int last = -1;

    ChoiceProvider(HWND h, const AccessibleChoiceAdapter &a)
        : window(h), name(a.name), get(a.get), set(a.set), change(a.change_code) {
        for (int i = 0; i < a.count; ++i)
            labels.emplace_back(a.labels[i]);
        last = get(h);
    }

    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID iid, void **out) override {
        if (!out)
            return E_POINTER;
        *out = nullptr;
        if (IsEqualIID(iid, IID_IUnknown) || IsEqualIID(iid, __uuidof(IRawElementProviderSimple)))
            *out = static_cast<IRawElementProviderSimple *>(this);
        else if (IsEqualIID(iid, __uuidof(IValueProvider)))
            *out = static_cast<IValueProvider *>(this);
        else
            return E_NOINTERFACE;
        AddRef();
        return S_OK;
    }

    ULONG STDMETHODCALLTYPE AddRef() override {
        return ++refs_;
    }

    ULONG STDMETHODCALLTYPE Release() override {
        auto n = --refs_;
        if (!n)
            delete this;
        return n;
    }

    HRESULT STDMETHODCALLTYPE get_ProviderOptions(ProviderOptions *out) override {
        if (!out)
            return E_POINTER;
        *out = ProviderOptions_ServerSideProvider;
        return S_OK;
    }

    HRESULT STDMETHODCALLTYPE GetPatternProvider(PATTERNID pattern, IUnknown **out) override {
        if (!out)
            return E_POINTER;
        *out = nullptr;
        if (pattern == UIA_ValuePatternId) {
            *out = static_cast<IValueProvider *>(this);
            AddRef();
        }
        return S_OK;
    }

    HRESULT STDMETHODCALLTYPE GetPropertyValue(PROPERTYID property, VARIANT *out) override {
        if (!out)
            return E_POINTER;
        VariantInit(out);
        auto h = window.load();
        if (!h)
            return UIA_E_ELEMENTNOTAVAILABLE;
        switch (property) {
        case UIA_NamePropertyId:
            out->vt = VT_BSTR;
            out->bstrVal = SysAllocString(name.c_str());
            return out->bstrVal ? S_OK : E_OUTOFMEMORY;
        case UIA_ControlTypePropertyId:
            out->vt = VT_I4;
            out->lVal = UIA_CustomControlTypeId;
            break;
        case UIA_IsControlElementPropertyId:
        case UIA_IsContentElementPropertyId:
        case UIA_IsKeyboardFocusablePropertyId:
            out->vt = VT_BOOL;
            out->boolVal = VARIANT_TRUE;
            break;
        case UIA_IsEnabledPropertyId:
            out->vt = VT_BOOL;
            out->boolVal = IsWindowEnabled(h) ? VARIANT_TRUE : VARIANT_FALSE;
            break;
        default:
            break;
        }
        return S_OK;
    }

    HRESULT STDMETHODCALLTYPE get_HostRawElementProvider(IRawElementProviderSimple **out) override {
        if (!out)
            return E_POINTER;
        *out = nullptr;
        auto h = window.load();
        return h ? UiaHostProviderFromHwnd(h, out) : UIA_E_ELEMENTNOTAVAILABLE;
    }

    LRESULT request(LPARAM command) {
        auto h = window.load();
        return h && choice_message()
                   ? SendMessageW(h, choice_message(), reinterpret_cast<WPARAM>(this), command)
                   : 0;
    }

    HRESULT STDMETHODCALLTYPE SetValue(LPCWSTR v) override {
        if (!v)
            return E_INVALIDARG;
        int i = -1;
        for (std::size_t n = 0; n < labels.size(); ++n)
            if (labels[n] == v) {
                i = static_cast<int>(n);
                break;
            }
        if (i < 0)
            return E_INVALIDARG;
        auto result = request(i);
        return result == 2 ? S_OK : result == 1 ? UIA_E_ELEMENTNOTENABLED : UIA_E_ELEMENTNOTAVAILABLE;
    }

    HRESULT STDMETHODCALLTYPE get_Value(BSTR *out) override {
        if (!out)
            return E_POINTER;
        *out = nullptr;
        auto result = request(-1);
        if (!result)
            return UIA_E_ELEMENTNOTAVAILABLE;
        int index = int((result - 1) >> 1) - 1;
        if (index < 0 || index >= static_cast<int>(labels.size()))
            return E_FAIL;
        *out = SysAllocString(labels[index].c_str());
        return *out ? S_OK : E_OUTOFMEMORY;
    }

    HRESULT STDMETHODCALLTYPE get_IsReadOnly(BOOL *out) override {
        if (!out)
            return E_POINTER;
        auto result = request(-1);
        *out = !result || !((result - 1) & 1);
        return result ? S_OK : UIA_E_ELEMENTNOTAVAILABLE;
    }

    void changed(HWND h) noexcept {
        int now = get(h), old = last;
        last = now;
        if (now == old || now < 0 || now >= static_cast<int>(labels.size()) || old < 0 ||
            old >= static_cast<int>(labels.size()) || !UiaClientsAreListening())
            return;
        VARIANT a{}, b{};
        a.vt = b.vt = VT_BSTR;
        a.bstrVal = SysAllocString(labels[old].c_str());
        b.bstrVal = SysAllocString(labels[now].c_str());
        if (a.bstrVal && b.bstrVal)
            UiaRaiseAutomationPropertyChangedEvent(this, UIA_ValueValuePropertyId, a, b);
        VariantClear(&a);
        VariantClear(&b);
    }
};

ChoiceProvider *provider(HWND h) noexcept {
    DWORD_PTR ref = 0;
    return h && GetWindowThreadProcessId(h, nullptr) == GetCurrentThreadId() &&
                   GetWindowSubclass(h, choice_proc, choice_id, &ref)
               ? reinterpret_cast<ChoiceProvider *>(ref)
               : nullptr;
}

LRESULT CALLBACK choice_proc(HWND h, UINT m, WPARAM w, LPARAM l, UINT_PTR id, DWORD_PTR ref) {
    auto p = reinterpret_cast<ChoiceProvider *>(ref);
    if (m == WM_NCDESTROY) {
        RemoveWindowSubclass(h, choice_proc, id);
        p->window.store(nullptr);
        p->Release();
        return DefSubclassProc(h, m, w, l);
    }
    if (m == WM_GETOBJECT && static_cast<LONG>(l) == UiaRootObjectId)
        return UiaReturnRawElementProvider(h, w, l, p);
    if (m == choice_message() && m) {
        if (w != reinterpret_cast<WPARAM>(p))
            return 0;
        bool enabled = IsWindowEnabled(h) && p->set;
        if (l == -1) {
            int index = p->get(h);
            if (index < 0 || index >= static_cast<int>(p->labels.size()))
                index = -1;
            return 1 + (index + 1) * 2 + (enabled ? 1 : 0);
        }
        if (l < 0 || l >= static_cast<LPARAM>(p->labels.size()))
            return 0;
        if (!enabled)
            return 1;
        int old = p->get(h);
        if (old != l) {
            if (!p->set(h, static_cast<int>(l)))
                return 0;
            if (auto live = provider(h); live == p) {
                p->AddRef();
                auto change = p->change;
                p->changed(h);
                auto parent = provider(h) == p ? GetParent(h) : nullptr;
                if (parent && change)
                    SendMessageW(parent, WM_COMMAND, MAKEWPARAM(GetDlgCtrlID(h), change),
                                 reinterpret_cast<LPARAM>(h));
                p->Release();
            }
        }
        return 2;
    }
    return DefSubclassProc(h, m, w, l);
}
}

bool set_accessible_metadata(HWND h, const wchar_t *name, const wchar_t *description) noexcept {
    if (!h || !name || GetWindowThreadProcessId(h, nullptr) != GetCurrentThreadId())
        return false;
    auto p = services();
    if (!p)
        return false;
    auto a = p->SetHwndPropStr(h, DWORD(OBJID_CLIENT), CHILDID_SELF, PROPID_ACC_NAME, name);
    HRESULT b = S_OK;
    if (description)
        b = p->SetHwndPropStr(h, DWORD(OBJID_CLIENT), CHILDID_SELF, PROPID_ACC_DESCRIPTION, description);
    else {
        const MSAAPROPID prop = PROPID_ACC_DESCRIPTION;
        p->ClearHwndProps(h, DWORD(OBJID_CLIENT), CHILDID_SELF, &prop, 1);
    }
    p->Release();
    if (FAILED(a) || FAILED(b) || !SetWindowSubclass(h, proc, access_id, 0)) {
        clear_accessible_metadata(h);
        return false;
    }
    NotifyWinEvent(EVENT_OBJECT_NAMECHANGE, h, OBJID_CLIENT, CHILDID_SELF);
    return true;
}

void clear_accessible_metadata(HWND h) noexcept {
    if (!h || GetWindowThreadProcessId(h, nullptr) != GetCurrentThreadId())
        return;
    auto p = services();
    if (p) {
        const MSAAPROPID props[] = {PROPID_ACC_NAME, PROPID_ACC_DESCRIPTION};
        p->ClearHwndProps(h, DWORD(OBJID_CLIENT), CHILDID_SELF, props, 2);
        p->Release();
    }
}

void accessible_value_changed(HWND h) noexcept {
    if (h) {
        if (auto p = provider(h)) {
            p->AddRef();
            p->changed(h);
            p->Release();
        }
        NotifyWinEvent(EVENT_OBJECT_VALUECHANGE, h, OBJID_CLIENT, CHILDID_SELF);
    }
}

bool attach_accessible_choice(HWND h, const AccessibleChoiceAdapter &a) noexcept {
    if (!h || GetWindowThreadProcessId(h, nullptr) != GetCurrentThreadId() || !a.name || !a.labels ||
        a.count < 1 || a.count > 4096 || !a.get || !choice_message())
        return false;
    for (int i = 0; i < a.count; ++i)
        if (!a.labels[i])
            return false;
    try {
        auto p = new ChoiceProvider(h, a);
        detach_accessible_choice(h);
        if (!SetWindowSubclass(h, choice_proc, choice_id, reinterpret_cast<DWORD_PTR>(p))) {
            p->Release();
            return false;
        }
        return true;
    } catch (...) {
        return false;
    }
}

void detach_accessible_choice(HWND h) noexcept {
    if (auto p = provider(h)) {
        RemoveWindowSubclass(h, choice_proc, choice_id);
        p->window.store(nullptr);
        p->Release();
    }
}
}
