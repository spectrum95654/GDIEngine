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
void DrawContext::button(RECT r,const wchar_t* label,HFONT font,Glyph glyph,ButtonState state) const {
    if(!visible(dc_,r))return;
    const auto colors=control_colors(theme_,{state.disabled,false,state.pressed,state.focused,state.selected});
    const auto paper=colors.paper,ink=colors.ink;
    DcState guard(dc_);if(!guard)return;
    IntersectClipRect(dc_,r.left,r.top,r.right,r.bottom);
    background(r);rounded(dc_,r,px(control_radius),paper,colors.border);
    const int cy=(r.top+r.bottom)/2;
    draw(dc_,r.left+px(20),cy,px(20),glyph,ink,paper,workspace_);
    RECT label_rect=r;label_rect.left+=px(37);label_rect.right-=px(5);
    text(label_rect,label,font,ink);
    if(state.focused){InflateRect(&r,-px(3),-px(3));if(valid(r))DrawFocusRect(dc_,&r);}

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
    const int radius=(std::max)(1,px(6)),left=r.left+radius,right=r.right-radius;
    if(right<=left||r.bottom-r.top<2*radius)return;
    const int cy=(r.top+r.bottom)/2,half=(std::max)(1,px(2));
    const int pos=left+slider_offset(value,low,high,right-left);
    RECT track{left,cy-half,right,cy+half},active{left,cy-half,pos,cy+half};
    fill(dc_,track,theme_.border);const auto ink=enabled?theme_.accent:theme_.muted;
    if(valid(active))fill(dc_,active,ink);disk(dc_,pos,cy,radius,ink);
}
void DrawContext::progress(RECT r,int value,int low,int high) const {
    ProgressModel model;if(!model.set_range(low,high))return;model.set_value(value);progress(r,model);
}
void DrawContext::progress(RECT r,const ProgressModel& model,unsigned phase,HFONT font,bool enabled) const {
    if(!visible(dc_,r)||model.high<=model.low)return;
    const int width=r.right-r.left,height=r.bottom-r.top;
    const int diameter=std::max(1,std::min(width,height));
    const auto ink=progress_ink(theme_,model.options.status,enabled);
    DcState guard(dc_);if(!guard)return;
    IntersectClipRect(dc_,r.left,r.top,r.right,r.bottom);
    background(r);rounded(dc_,r,diameter,theme_.border,theme_.border);
    const bool indeterminate=model.options.mode==ProgressMode::Indeterminate;
    const auto span=indeterminate?progress_span(width,phase):ProgressSpan{0,slider_offset(model.value,model.low,model.high,width)};
    RECT active{r.left+span.start,r.top,r.left+span.end,r.bottom};
    if(valid(active))rounded(dc_,active,std::min<int>(diameter,active.right-active.left),ink,ink);
    if(model.options.percentage&&!indeterminate&&height>=px(14)){
        const auto label=progress_percent_text(model.percent());
        const UINT flags=DT_CENTER|DT_VCENTER|DT_SINGLELINE|DT_NOPREFIX;
        text(r,label.data(),font,progress_contrast(theme_.border),flags);
        if(valid(active)){DcState clip(dc_);if(clip){IntersectClipRect(dc_,active.left,active.top,active.right,active.bottom);text(r,label.data(),font,progress_contrast(ink),flags);}}
    }
}
}
