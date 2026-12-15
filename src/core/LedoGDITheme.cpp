#include "LedoGDITheme.hpp"
#include "detail/LedoGDISystemTheme.hpp"
namespace ledo_gdi {
namespace {
constexpr wchar_t property[]=L"LedoGDIEngine.Theme.055";
HWND root(HWND h) noexcept {
 if(!h||GetWindowThreadProcessId(h,nullptr)!=GetCurrentThreadId())return nullptr;
 auto r=GetAncestor(h,GA_ROOTOWNER);return r&&GetWindowThreadProcessId(r,nullptr)==GetCurrentThreadId()?r:nullptr;
}
struct Change {HWND root;bool dark;UINT message;};
BOOL CALLBACK child(HWND h,LPARAM l){auto& c=*reinterpret_cast<Change*>(l);if(root(h)==c.root&&inherited_dark(h)==c.dark)SendMessageW(h,c.message,c.dark,0);return TRUE;}
BOOL CALLBACK top(HWND h,LPARAM l){auto& c=*reinterpret_cast<Change*>(l);if(root(h)==c.root&&inherited_dark(h)==c.dark){SendMessageW(h,c.message,c.dark,0);if(IsWindow(h))EnumChildWindows(h,child,l);}return TRUE;}
}
std::optional<bool> inherited_dark(HWND h) noexcept {
 auto r=root(h);if(!r)return std::nullopt;
 auto value=reinterpret_cast<ULONG_PTR>(GetPropW(r,property));if(value==1||value==2)return value==2;return std::nullopt;
}
UINT ledo_gdi_theme_changed() noexcept {static const UINT m=RegisterWindowMessageW(L"LedoGDIEngine.ThemeChanged.055");return m;}
Theme effective_window_theme(bool dark) noexcept {
 return detail::system_contrast_theme(window_theme(dark));
}
bool set_window_theme(HWND h,bool dark) noexcept {
 auto r=root(h);const auto msg=ledo_gdi_theme_changed();if(!r||!msg)return false;
 if(auto old=inherited_dark(r);old&&*old==dark)return true;
 if(!SetPropW(r,property,reinterpret_cast<HANDLE>(static_cast<ULONG_PTR>(dark?2:1))))return false;
 Change c{r,dark,msg};EnumThreadWindows(GetCurrentThreadId(),top,reinterpret_cast<LPARAM>(&c));return true;
}
}
