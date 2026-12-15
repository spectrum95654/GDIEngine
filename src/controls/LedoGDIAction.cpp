#include "LedoGDIAction.hpp"
#include "LedoGDISelection.hpp"
#include <commctrl.h>
#include <cwchar>
namespace ledo_gdi {
namespace {
constexpr UINT_PTR hover_id=0x4E434941u;
LRESULT CALLBACK hover_proc(HWND h,UINT m,WPARAM w,LPARAM l,UINT_PTR id,DWORD_PTR hot){
 if(m==WM_NCDESTROY){RemoveWindowSubclass(h,hover_proc,id);return DefSubclassProc(h,m,w,l);}
 bool next=hot!=0;
 if(m==WM_MOUSEMOVE&&!next&&IsWindowEnabled(h)){TRACKMOUSEEVENT t{sizeof(t),TME_LEAVE,h,0};next=TrackMouseEvent(&t)!=FALSE;}
 else if(m==WM_MOUSELEAVE||m==WM_CANCELMODE||(m==WM_ENABLE&&!w))next=false;
 if(next!=(hot!=0)){SetWindowSubclass(h,hover_proc,id,next?1:0);InvalidateRect(h,nullptr,FALSE);}
 return DefSubclassProc(h,m,w,l);
}
COLORREF native(std::uint32_t c) noexcept{return RGB((c>>16)&255,(c>>8)&255,c&255);}
RECT rect(Box b) noexcept{return {b.x,b.y,b.x+b.width,b.y+b.height};}
int text_width(HDC dc,const wchar_t* label) noexcept {SIZE extent{};if(label)GetTextExtentPoint32W(dc,label,static_cast<int>(std::wcslen(label)),&extent);return std::max(0,static_cast<int>(extent.cx));}
// Compile only selected geometry branches; aliases share the same path.
void draw_action(GlyphCanvas& c,Action a) noexcept {
 using I=action_geometry::ActionIcon;using action_geometry::action_glyph;
 switch(a){
#if LEDO_GDI_ACTION_Accept || LEDO_GDI_ACTION_Yes || LEDO_GDI_ACTION_Apply
#if LEDO_GDI_ACTION_Accept
 case Action::Accept:
#endif
#if LEDO_GDI_ACTION_Yes
 case Action::Yes:
#endif
#if LEDO_GDI_ACTION_Apply
 case Action::Apply:
#endif
  action_glyph<I::Check>(c);break;
#endif
#if LEDO_GDI_ACTION_Cancel || LEDO_GDI_ACTION_No || LEDO_GDI_ACTION_Close
#if LEDO_GDI_ACTION_Cancel
 case Action::Cancel:
#endif
#if LEDO_GDI_ACTION_No
 case Action::No:
#endif
#if LEDO_GDI_ACTION_Close
 case Action::Close:
#endif
  action_glyph<I::Cancel>(c);break;
#endif
#if LEDO_GDI_ACTION_Save
 case Action::Save:action_glyph<I::Save>(c);break;
#endif
#if LEDO_GDI_ACTION_Restore
 case Action::Restore:action_glyph<I::Reset>(c);break;
#endif
#if LEDO_GDI_ACTION_Refresh
 case Action::Refresh:action_glyph<I::Refresh>(c);break;
#endif
#if LEDO_GDI_ACTION_Import
 case Action::Import:action_glyph<I::Import>(c);break;
#endif
#if LEDO_GDI_ACTION_Export
 case Action::Export:action_glyph<I::Export>(c);break;
#endif
#if LEDO_GDI_ACTION_Delete
 case Action::Delete:action_glyph<I::Trash>(c);break;
#endif
 default:break;
 }
}
}
bool action_available(Action a) noexcept {
 switch(a){
#define LEDO_GDI_ACTION_CASE(name) case Action::name:return LEDO_GDI_ACTION_##name!=0;
 LEDO_GDI_ACTION_CASE(Accept) LEDO_GDI_ACTION_CASE(Cancel) LEDO_GDI_ACTION_CASE(Yes) LEDO_GDI_ACTION_CASE(No) LEDO_GDI_ACTION_CASE(Apply) LEDO_GDI_ACTION_CASE(Close) LEDO_GDI_ACTION_CASE(Save) LEDO_GDI_ACTION_CASE(Restore) LEDO_GDI_ACTION_CASE(Refresh) LEDO_GDI_ACTION_CASE(Import) LEDO_GDI_ACTION_CASE(Export) LEDO_GDI_ACTION_CASE(Delete)
#undef LEDO_GDI_ACTION_CASE
 }return false;
}
bool track_action_hover(HWND h) noexcept {if(!h)return false;DWORD_PTR data=0;if(GetWindowSubclass(h,hover_proc,hover_id,&data))return true;return SetWindowSubclass(h,hover_proc,hover_id,0)!=FALSE;}
int measure_action_button(HDC dc,HFONT font,const wchar_t* label,unsigned dpi) noexcept {DcState s(dc);if(!s)return scale(action_min_width,dpi);if(font)SelectObject(dc,font);return action_width(text_width(dc,label),dpi);}
void paint_action_button(const DRAWITEMSTRUCT& d,const Theme& t,HFONT font,Action action) noexcept {
 if(!d.hDC)return;auto dpi=GetDpiForWindow(d.hwndItem);if(!dpi)dpi=96;
 DcState guard(d.hDC);if(!guard)return;const auto r=d.rcItem;if(r.right<=r.left||r.bottom<=r.top)return;
 IntersectClipRect(d.hDC,r.left,r.top,r.right,r.bottom);if(font)SelectObject(d.hDC,font);
 DWORD_PTR hot=0;GetWindowSubclass(d.hwndItem,hover_proc,hover_id,&hot);
 const bool dark=GetRValue(t.background)<128;
 const auto state=action_state((d.itemState&ODS_DISABLED)!=0,(d.itemState&ODS_SELECTED)!=0,hot!=0||(d.itemState&ODS_HOTLIGHT)!=0);
 const auto spec=action_spec(action);const auto p=action_palette(dark,spec.role,state);const auto paper=native(p.paper),ink=native(p.ink);const auto icon_ink=spec.role==ActionRole::Primary&&state!=ActionState::Disabled?native(p.border):ink;
 fill(d.hDC,r,t.background);rounded(d.hDC,r,scale(2*action_radius,dpi),paper,native(p.border));
 wchar_t text[256]{};GetWindowTextW(d.hwndItem,text,256);
 const auto content=action_content({static_cast<int>(r.left),static_cast<int>(r.top),static_cast<int>(r.right-r.left),static_cast<int>(r.bottom-r.top)},text_width(d.hDC,text),dpi);
 DrawContext canvas(d.hDC,dpi,t);
 const bool icon_ok=action_available(action)&&content.icon.width&&(content.label.width||!*text);
 if(icon_ok){const auto b=content.icon;GlyphCanvas c(d.hDC,b.x+b.width/2,b.y+b.height/2,b.width,icon_ink,paper,24,2);draw_action(c,action);}
 if(icon_ok&&content.label.width)canvas.text(rect(content.label),text,font,ink,DT_LEFT|DT_VCENTER|DT_SINGLELINE|DT_NOPREFIX|DT_END_ELLIPSIS);
 else if(!icon_ok)canvas.text(r,text,font,ink,DT_CENTER|DT_VCENTER|DT_SINGLELINE|DT_NOPREFIX|DT_END_ELLIPSIS);
 if((d.itemState&ODS_FOCUS)&&!(d.itemState&ODS_NOFOCUSRECT)){RECT focus=r;InflateRect(&focus,-scale(4,dpi),-scale(4,dpi));if(focus.right>focus.left&&focus.bottom>focus.top)DrawFocusRect(d.hDC,&focus);}
}
// Compatibility wrapper, old public API.
void paint_dialog_button(const DRAWITEMSTRUCT& d,const Theme& t,HFONT font,bool primary) noexcept {paint_action_button(d,t,font,primary?Action::Accept:Action::Cancel);}
}
