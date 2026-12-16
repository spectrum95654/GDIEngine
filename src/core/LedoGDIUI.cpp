#include "LedoGDIUI.hpp"
#include "LedoGDISmoothControls.hpp"
namespace ledo_gdi {
namespace {
bool valid(RECT r){return r.right>r.left&&r.bottom>r.top;}
bool visible(HDC dc,RECT r){return valid(r)&&RectVisible(dc,&r)!=FALSE;}
void disk(HDC dc,int x,int y,int radius,COLORREF color){
    if(radius<=0)return;
    DcState state(dc);if(!state)return;
    SelectObject(dc,GetStockObject(NULL_PEN));SelectObject(dc,GetStockObject(DC_BRUSH));SetDCBrushColor(dc,color);
    Ellipse(dc,x-radius,y-radius,x+radius,y+radius);
}
}
HFONT create_font(unsigned dpi,int logical_size,const wchar_t* face,int weight) noexcept {
    return CreateFontW(-scale(logical_size,dpi),0,0,0,weight,FALSE,FALSE,FALSE,DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH,face);
}
void place(HWND control,int x,int y,int width,int height) noexcept {
    if(!control)return;width=std::max(1,width);height=std::max(1,height);
    if(GetWindowLongPtrW(control,GWL_STYLE)&WS_CHILD){RECT r{};auto parent=GetParent(control);if(parent&&GetWindowRect(control,&r)){MapWindowPoints(nullptr,parent,reinterpret_cast<POINT*>(&r),2);if(r.left==x&&r.top==y&&r.right-r.left==width&&r.bottom-r.top==height)return;}}
    MoveWindow(control,x,y,width,height,TRUE);
}
void DrawContext::background(RECT r) const {if(visible(dc_,r))fill(dc_,r,theme_.background);}
void DrawContext::panel(RECT r,int radius) const {if(visible(dc_,r))rounded(dc_,r,px(radius),theme_.surface,theme_.border);}
void DrawContext::text(RECT r,const wchar_t* label,HFONT font,COLORREF color,UINT flags) const {
    if(!visible(dc_,r)||!label)return;
    DcState guard(dc_);if(!guard)return;
    SetBkMode(dc_,TRANSPARENT);SetTextColor(dc_,color);if(font)SelectObject(dc_,font);
    DrawTextW(dc_,label,-1,&r,flags);
}
void paint_button_surface(HDC dc,RECT r,unsigned dpi,const Theme& t,HFONT font,const wchar_t* label,const ActionLayout& layout,ControlColors colors,COLORREF icon_ink,bool focused,ButtonIconPainter painter,const void* context) noexcept {
 if(!dc||!visible(dc,r))return;DcState guard(dc);if(!guard)return;
 IntersectClipRect(dc,r.left,r.top,r.right,r.bottom);if(font)SelectObject(dc,font);
 if(!smooth_controls::rounded_frame(dc,r,scale(std::clamp(layout.radius,0,128),dpi),t.background,colors.paper,colors.border)){fill(dc,r,t.background);rounded(dc,r,scale(2*std::clamp(layout.radius,0,128),dpi),colors.paper,colors.border);}
 SIZE extent{};TEXTMETRICW tm{};GetTextMetricsW(dc,&tm);if(label&&*label)GetTextExtentPoint32W(dc,label,lstrlenW(label),&extent);
 const auto content=action_content({int(r.left),int(r.top),int(r.right-r.left),int(r.bottom-r.top)},int(extent.cx),int(tm.tmHeight),dpi,layout,painter!=nullptr,label&&*label);
 auto rect=[](Box b)->RECT{return {b.x,b.y,b.x+b.width,b.y+b.height};};
 if(painter&&content.icon.width)painter(dc,rect(content.icon),icon_ink,colors.paper,context);
 if(content.label.width)DrawContext(dc,dpi,t).text(rect(content.label),label,font,colors.ink);
 if(focused){InflateRect(&r,-scale(4,dpi),-scale(4,dpi));if(valid(r))DrawFocusRect(dc,&r);}
}
namespace {struct BasicButtonIcon {Glyph glyph;IconWorkspace* workspace;};
void basic_button_icon(HDC dc,RECT r,COLORREF ink,COLORREF paper,const void* ctx) noexcept {const auto& a=*static_cast<const BasicButtonIcon*>(ctx);draw(dc,(r.left+r.right)/2,(r.top+r.bottom)/2,r.right-r.left,a.glyph,ink,paper,a.workspace);}}
void DrawContext::button(RECT r,const wchar_t* label,HFONT font,Glyph glyph,ButtonState state) const {
 const auto colors=control_colors(theme_,{state.disabled,false,state.pressed,state.focused,state.selected});
 BasicButtonIcon icon{glyph,workspace_};paint_button_surface(dc_,r,dpi_,theme_,font,label,ActionLayout{},colors,colors.ink,state.focused,basic_glyph_available(glyph)?basic_button_icon:nullptr,&icon);
}
void DrawContext::toggle(RECT r,bool on,bool enabled) const {
    if(!visible(dc_,r))return;
    const int h=r.bottom-r.top,w=r.right-r.left;if(w<h||h<4)return;
    const auto color=!enabled?theme_.border:on?theme_.accent:theme_.muted;
    if(smooth_controls::toggle(dc_,r,on,theme_.background,color,RGB(255,255,255)))return;
    rounded(dc_,r,h,color,color);
    const int gap=(std::max)(1,px(2)),rad=h/2-gap;
    disk(dc_,on?r.right-h/2:r.left+h/2,r.top+h/2,rad,RGB(255,255,255));
}
void DrawContext::slider(RECT r,int value,int low,int high,bool enabled) const {
    if(!visible(dc_,r))return;
    const int radius=std::min<int>(px(9),(r.bottom-r.top)/2),left=r.left+radius,right=r.right-radius;
    if(right<=left||radius<1)return;
    const int cy=(r.top+r.bottom)/2,pos=left+slider_offset(value,low,high,right-left);
    smooth_controls::slider(dc_,left,right,cy,left,pos,radius,std::max(1,px(2)),theme_.background,theme_.border,enabled?theme_.accent:theme_.muted,enabled?theme_.surface:theme_.disabled,theme_.border,false,true,false,false);
}
void DrawContext::progress(RECT r,int value,int low,int high) const {
    ProgressModel model;if(!model.set_range(low,high))return;model.set_value(value);progress(r,model);
}
void DrawContext::progress(RECT r,const ProgressModel& model,unsigned phase,HFONT font,bool enabled) const {
    if(!visible(dc_,r)||model.high<=model.low)return;
    const auto& opt=model.options;const auto ink=progress_ink(theme_,opt.status,enabled);
    DcState guard(dc_);if(!guard)return;IntersectClipRect(dc_,r.left,r.top,r.right,r.bottom);background(r);
    const bool vertical=opt.shape==ProgressShape::Vertical,indeterminate=opt.mode==ProgressMode::Indeterminate;
    RECT bar=r,label=r;
    if(opt.label==ProgressLabel::Outside){if(vertical){bar.bottom-=px(18);label.top=bar.bottom;}else{bar.right-=px(42);label.left=bar.right;}}
    if(opt.thickness>0){int n=px(std::clamp(opt.thickness,1,128));if(vertical){n=std::min<int>(n,bar.right-bar.left);bar.left+=(bar.right-bar.left-n)/2;bar.right=bar.left+n;}else{n=std::min<int>(n,bar.bottom-bar.top);bar.top+=(bar.bottom-bar.top-n)/2;bar.bottom=bar.top+n;}}
    if(!valid(bar))return;
    const int len=vertical?bar.bottom-bar.top:bar.right-bar.left,thick=vertical?bar.right-bar.left:bar.bottom-bar.top;
    const int rad=opt.radius<0?thick/2:std::min(thick/2,px(std::clamp(opt.radius,0,128)));
    const auto span=indeterminate?progress_span(len,phase):ProgressSpan{0,slider_offset(model.value,model.low,model.high,len)};
    const bool inside=opt.show_label()&&!indeterminate&&opt.label!=ProgressLabel::Outside;
    const auto text_value=progress_percent_text(model.percent());const UINT flags=DT_CENTER|DT_VCENTER|DT_SINGLELINE|DT_NOPREFIX;
    auto region=[&](int a,int b){return vertical?RECT{bar.left,bar.bottom-b,bar.right,bar.bottom-a}:RECT{bar.left+a,bar.top,bar.left+b,bar.bottom};};
    const int segments=static_cast<int>(opt.segment_count());
    for(int i=0;i<segments;++i){int a=static_cast<int>(static_cast<long long>(len)*i/segments),b=static_cast<int>(static_cast<long long>(len)*(i+1)/segments);if(segments>1&&i+1<segments)b-=std::min(px(2),std::max(0,b-a-1));if(b<=a)continue;
      auto base=region(a,b);smooth_controls::pill(dc_,base,theme_.background,theme_.border,rad);
      int start=std::max(a,span.start),end=std::min(b,span.end);if(end>start){if(start==a&&end==b)smooth_controls::pill(dc_,base,theme_.background,ink,rad);else {DcState clip(dc_);if(clip){GdiOwner<HRGN> mask(rad?CreateRoundRectRgn(base.left,base.top,base.right,base.bottom,2*rad,2*rad):CreateRectRgn(base.left,base.top,base.right,base.bottom));if(mask)ExtSelectClipRgn(dc_,mask.get(),RGN_AND);smooth_controls::pill(dc_,region(start,end),theme_.border,ink,rad);}}}
    }
    if(opt.show_label()&&!indeterminate&&opt.label==ProgressLabel::Outside)text(label,text_value.data(),font,theme_.text,flags);
    if(inside&&r.bottom-r.top>=px(14)){text(bar,text_value.data(),font,progress_contrast(theme_.border),flags);
     for(int i=0;i<segments;++i){int a=static_cast<int>(static_cast<long long>(len)*i/segments),b=static_cast<int>(static_cast<long long>(len)*(i+1)/segments);if(segments>1&&i+1<segments)b-=std::min(px(2),std::max(0,b-a-1));a=std::max(a,span.start);b=std::min(b,span.end);if(b<=a)continue;auto active=region(a,b);DcState clip(dc_);if(clip){auto n=std::min<int>(rad,std::min(active.right-active.left,active.bottom-active.top)/2);GdiOwner<HRGN> mask(n?CreateRoundRectRgn(active.left,active.top,active.right,active.bottom,2*n,2*n):CreateRectRgn(active.left,active.top,active.right,active.bottom));if(mask)ExtSelectClipRgn(dc_,mask.get(),RGN_AND);else IntersectClipRect(dc_,active.left,active.top,active.right,active.bottom);text(bar,text_value.data(),font,progress_contrast(ink),flags);}}
    }

}
}
