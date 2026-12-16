#pragma once
#include <windows.h>
#include <utility>
namespace gdi_engine {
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
// Compose the complete frame offscreen; preserve destination clipping. No retained bitmap.
template<class Painter> void paint_frame(HWND h,HDC dc,Painter painter) noexcept {
    if(!dc)return;RECT r{};GetClientRect(h,&r);if(r.right<=0||r.bottom<=0)return;
    if(r.right>4096||r.bottom>4096||static_cast<long long>(r.right)*r.bottom>1048576){painter(dc);return;}
    HDC mem=CreateCompatibleDC(dc);if(!mem){painter(dc);return;}
    GdiOwner<HBITMAP> bitmap(CreateCompatibleBitmap(dc,r.right,r.bottom));
    if(!bitmap){DeleteDC(mem);painter(dc);return;}
    auto old=SelectObject(mem,bitmap.get());if(!old||old==HGDI_ERROR){DeleteDC(mem);painter(dc);return;}
    painter(mem);
    RECT dirty{};const int region=GetClipBox(dc,&dirty);
    if(region==ERROR)dirty=r;
    if(region!=NULLREGION&&IntersectRect(&dirty,&dirty,&r))
        BitBlt(dc,dirty.left,dirty.top,dirty.right-dirty.left,dirty.bottom-dirty.top,mem,dirty.left,dirty.top,SRCCOPY);
    SelectObject(mem,old);DeleteDC(mem);
}
class MenuOwner {
    HMENU value_;
public:
    explicit MenuOwner(HMENU h)noexcept:value_(h){}~MenuOwner(){if(value_)DestroyMenu(value_);}
    MenuOwner(const MenuOwner&)=delete;MenuOwner& operator=(const MenuOwner&)=delete;
    HMENU get()const noexcept{return value_;}explicit operator bool()const noexcept{return value_!=nullptr;}
};
}
