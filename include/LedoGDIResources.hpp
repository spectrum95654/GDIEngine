#pragma once
#include <windows.h>
#include <utility>
namespace ledo_gdi {
// Only for owned handles, never stock objects or borrowed resources.
template<class T> class GdiOwner {
    T value_{};
public:
    GdiOwner() noexcept = default;
    explicit GdiOwner(T h)noexcept:value_(h){}
    ~GdiOwner(){reset();}
    GdiOwner(const GdiOwner&)=delete;GdiOwner& operator=(const GdiOwner&)=delete;
    GdiOwner(GdiOwner&& o)noexcept:value_(o.release()){}
    GdiOwner& operator=(GdiOwner&& o)noexcept{if(this!=&o)reset(o.release());return *this;}
    T get()const noexcept{return value_;}explicit operator bool()const noexcept{return value_!=nullptr;}
    T release()noexcept{return std::exchange(value_,nullptr);}
    void reset(T h=nullptr)noexcept{if(h==value_)return;if(value_)DeleteObject(value_);value_=h;}
};
class PaintScope {
    HWND hwnd_;PAINTSTRUCT ps_{};HDC dc_;
public:
    explicit PaintScope(HWND w)noexcept:hwnd_(w),dc_(BeginPaint(w,&ps_)){}
    ~PaintScope(){if(dc_)EndPaint(hwnd_,&ps_);}
    PaintScope(const PaintScope&)=delete;PaintScope& operator=(const PaintScope&)=delete;
    HDC dc()const noexcept{return dc_;}RECT dirty()const noexcept{return ps_.rcPaint;}
};
class MenuOwner {
    HMENU value_;
public:
    explicit MenuOwner(HMENU h)noexcept:value_(h){}~MenuOwner(){if(value_)DestroyMenu(value_);}
    MenuOwner(const MenuOwner&)=delete;MenuOwner& operator=(const MenuOwner&)=delete;
    HMENU get()const noexcept{return value_;}explicit operator bool()const noexcept{return value_!=nullptr;}
};
}
