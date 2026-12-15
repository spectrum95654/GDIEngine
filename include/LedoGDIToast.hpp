#pragma once
#include <windows.h>
namespace ledo_gdi {
// Optional temporary OSD. UI-thread only; callback must not throw or destroy the OSD.
// No resident worker. The expiry timer exists only while the OSD is visible.
class TextToast final {
public:
 using IconPainter=void(*)(HDC,RECT,unsigned,int);
private:
 HWND hwnd_{}; ULONGLONG deadline_{}; int region_width_{},region_height_{},region_radius_{};
 IconPainter painter_{};int state_{};
 static LRESULT CALLBACK proc(HWND,UINT,WPARAM,LPARAM);
 bool show_impl(HWND,const wchar_t*,unsigned,IconPainter,int) noexcept;
public:
 TextToast()=default; ~TextToast(){close();}
 TextToast(const TextToast&)=delete;TextToast& operator=(const TextToast&)=delete;
 // Null reference selects the primary monitor. Otherwise use the reference monitor.
 bool show(HWND reference,const wchar_t* message,unsigned duration_ms=1000) noexcept;
 bool show_icon(HWND reference,const wchar_t* label,IconPainter painter,int state,unsigned duration_ms=1000) noexcept;
 void close() noexcept;
 bool visible()const noexcept{return hwnd_&&IsWindowVisible(hwnd_);}
};
}
