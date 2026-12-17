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
// Compose the dirty bounding box offscreen; preserve client coordinates and
// destination clipping. No retained bitmap. A full 2560x1600 paint still fits
// the bounded temporary surface; small changes allocate only their dirty area.
template<class Painter> void paint_frame(HWND h,HDC dc,Painter painter) noexcept {
    if(!dc)return;RECT r{},dirty{};GetClientRect(h,&r);if(r.right<=0||r.bottom<=0)return;
    const int region=GetClipBox(dc,&dirty);if(region==NULLREGION)return;
    if(region==ERROR)dirty=r;
    if(!IntersectRect(&dirty,&dirty,&r))return;
    const int width=dirty.right-dirty.left,height=dirty.bottom-dirty.top;
    if(width>4096||height>4096||static_cast<long long>(width)*height>4194304){painter(dc);return;}
    HDC mem=CreateCompatibleDC(dc);if(!mem){painter(dc);return;}
    GdiOwner<HBITMAP> bitmap(CreateCompatibleBitmap(dc,width,height));
    if(!bitmap){DeleteDC(mem);painter(dc);return;}
    auto old=SelectObject(mem,bitmap.get());if(!old||old==HGDI_ERROR){DeleteDC(mem);painter(dc);return;}
    if(!SetViewportOrgEx(mem,-dirty.left,-dirty.top,nullptr)){
     SelectObject(mem,old);DeleteDC(mem);painter(dc);return;
    }
    IntersectClipRect(mem,dirty.left,dirty.top,dirty.right,dirty.bottom);
    // Seed the buffer for painters that intentionally leave some pixels alone.
    // The destination DC's clip remains authoritative for the final transfer.
    BitBlt(mem,dirty.left,dirty.top,width,height,dc,dirty.left,dirty.top,SRCCOPY);
    painter(mem);
    BitBlt(dc,dirty.left,dirty.top,width,height,mem,dirty.left,dirty.top,SRCCOPY);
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
