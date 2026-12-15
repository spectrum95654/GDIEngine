#include "LedoGDIChart.hpp"
#include "LedoGDIAdvancedModel.hpp"
#include "LedoGDIResources.hpp"
#include <cwchar>
namespace ledo_gdi {
namespace {
void label(HDC dc,RECT r,const wchar_t* s,UINT flags){DrawTextW(dc,s,-1,&r,flags|DT_SINGLELINE|DT_VCENTER|DT_NOPREFIX|DT_END_ELLIPSIS);}
void time_text(wchar_t (&s)[32],unsigned seconds,unsigned range){if(!seconds)wcscpy_s(s,32,L"Ahora");else if(range<=60)swprintf_s(s,32,L"-%us",seconds);else swprintf_s(s,32,L"-%u:%02u",seconds/60,seconds%60);}
}
void temperature_chart(HDC dc,RECT rc,unsigned dpi,HFONT font,const Theme& theme,const TemperatureHistory& data,std::uint64_t now)noexcept{
    if(!dc||!RectVisible(dc,&rc))return;DcState saved(dc);if(!saved)return;
    IntersectClipRect(dc,rc.left,rc.top,rc.right,rc.bottom);fill(dc,rc,theme.background);
    auto px=[dpi](int n){return scale(n,dpi);};int left=rc.left+px(40),right=rc.right-px(24),top=rc.top+px(35),bottom=rc.bottom-px(25);if(right<=left||bottom<=top)return;
    const auto seconds=std::clamp(data.range,1u,3600u);const std::uint32_t span=seconds*1000u;const auto start=now>span?now-span:0;
    unsigned low=20,high=100;for(const auto& s:data.channels)for(auto i=s.first_at_or_after(start);i<s.size();++i){auto p=s.at(i);if(p.tick>now)break;if(p.value){low=std::min(low,p.value/10*10);high=std::max(high,(p.value+9)/10*10);}}
    auto y=[&](unsigned v){return bottom-MulDiv(static_cast<int>(v-low),bottom-top,static_cast<int>(high-low));};
    SelectObject(dc,font?static_cast<HGDIOBJ>(font):GetStockObject(DEFAULT_GUI_FONT));SetBkMode(dc,TRANSPARENT);SetTextColor(dc,theme.muted);SelectObject(dc,GetStockObject(DC_PEN));SetDCPenColor(dc,theme.border);
    unsigned step=std::max(10u,((high-low+79)/80)*10);wchar_t buf[64]{};
    for(unsigned v=low;v<=high;v+=step){int yy=y(v);MoveToEx(dc,left,yy,nullptr);LineTo(dc,right,yy);swprintf_s(buf,64,L"%u\u00b0",v);label(dc,{rc.left,yy-px(9),left-px(4),yy+px(9)},buf,DT_RIGHT);}
    int divisions=10;for(int i=0;i<=10;++i){wchar_t t[32];time_text(t,seconds*(10-i)/10,seconds);SIZE size{};GetTextExtentPoint32W(dc,t,static_cast<int>(wcslen(t)),&size);if(size.cx+px(4)>(right-left)/10){divisions=5;break;}}
    for(int i=0;i<=divisions;++i){int xx=left+MulDiv(i,right-left,divisions);MoveToEx(dc,xx,top,nullptr);LineTo(dc,xx,bottom);wchar_t t[32];time_text(t,seconds*(divisions-i)/divisions,seconds);label(dc,{xx-px(32),bottom+px(2),xx+px(32),rc.bottom},t,DT_CENTER);}
    constexpr const wchar_t* names[]={L"CPU",L"GPU",L"Sistema"};const COLORREF colors[]={RGB(190,91,37),theme.accent,RGB(39,149,107)};
    for(int c=0;c<3;++c){const auto& s=data.channels[c];auto v=s.size()?s.at(s.size()-1):HistorySample{};if(v.value&&v.tick>=start&&v.tick<=now)swprintf_s(buf,64,L"%ls: %u \u00b0C",names[c],v.value);else swprintf_s(buf,64,L"%ls: --",names[c]);SetTextColor(dc,colors[c]);label(dc,{left+MulDiv(c,right-left,3),rc.top+px(3),left+MulDiv(c+1,right-left,3),top-px(4)},buf,DT_CENTER);
        GdiOwner<HPEN> pen(CreatePen(PS_SOLID,std::max(1,px(2)),colors[c]));if(!pen)continue;DcState series(dc);if(!series)continue;SelectObject(dc,pen.get());IntersectClipRect(dc,left,top,right+1,bottom+1);
        // Fixed-size batching avoids 28 KiB stack array from original paint.
        std::array<POINT,128> points{};std::size_t n=0;
        auto flush=[&]{if(n>1)Polyline(dc,points.data(),static_cast<int>(n));else if(n==1)SetPixelV(dc,points[0].x,points[0].y,colors[c]);n=0;};
        history_pixels(s,now,span,right-left,[&](int x,unsigned value){if(n==points.size()){auto last=points[n-1];flush();points[n++]=last;}points[n++]={left+x,y(value)};},flush);flush();
    }
}
void series_chart(HDC dc,RECT r,unsigned dpi,const Theme& t,const ChartSeriesView* series,std::size_t count,int lo,int hi) noexcept {
 if(!dc||!series||!count||count>32||lo>=hi||r.right<=r.left||r.bottom<=r.top||!RectVisible(dc,&r))return;DcState guard(dc);if(!guard)return;IntersectClipRect(dc,r.left,r.top,r.right,r.bottom);fill(dc,r,t.background);
 int width=r.right-r.left-1,height=r.bottom-r.top-1;SelectObject(dc,GetStockObject(DC_PEN));SetDCPenColor(dc,t.border);for(int i=0;i<=4;++i){int y=r.top+MulDiv(i,height,4);MoveToEx(dc,r.left,y,nullptr);LineTo(dc,r.right,y);}
 std::size_t longest=0;for(std::size_t c=0;c<count;++c)if(series[c].values&&series[c].count<=INT32_MAX)longest=std::max(longest,series[c].count);if(!longest)return;
 for(std::size_t c=0;c<count;++c){const auto& s=series[c];if(!s.values||!s.count||s.count>INT32_MAX)continue;GdiOwner<HPEN> pen(CreatePen(PS_SOLID,std::max(1,scale(2,dpi)),s.color));DcState selected(dc);if(!pen||!selected)continue;SelectObject(dc,pen.get());bool connected=false;series_pixels(s.values,s.missing,s.count,longest,width,[&](int column,int value){int x=r.left+column,y=r.bottom-1-slider_offset(value,lo,hi,height);if(connected)LineTo(dc,x,y);else{MoveToEx(dc,x,y,nullptr);SetPixelV(dc,x,y,s.color);}connected=true;},[&]{connected=false;});}
}

}

namespace ledo_gdi {
void bar_chart(HDC dc,RECT r,unsigned dpi,const Theme& t,HFONT font,const ChartBar* bars,int count,int lo,int hi,bool horizontal) noexcept {if(!dc||!bars||count<1||count>4096||lo>=hi||r.right<=r.left||r.bottom<=r.top||!RectVisible(dc,&r))return;DcState guard(dc);if(!guard)return;IntersectClipRect(dc,r.left,r.top,r.right,r.bottom);DrawContext c(dc,dpi,t);c.background(r);int width=r.right-r.left,height=r.bottom-r.top,pad=scale(3,dpi);int label_space=horizontal?std::min(width/3,scale(110,dpi)):std::min(height/3,scale(24,dpi));int extent=horizontal?width-label_space:height-label_space;if(extent<=0)return;int base=slider_offset(0,lo,hi,extent);for(int i=0;i<count;++i){int start=segment_edge(horizontal?height:width,i,count),end=segment_edge(horizontal?height:width,i+1,count);if(end<=start)continue;int gap=std::min(pad,(end-start-1)/2),v=slider_offset(bars[i].value,lo,hi,extent);auto ink=bars[i].color==CLR_INVALID?t.accent:bars[i].color;RECT bar{},label{};if(horizontal){int x=r.left+label_space;bar={x+std::min(base,v),r.top+start+gap,x+std::max(base,v),r.top+end-gap};label={r.left,r.top+start,x-pad,r.top+end};}else{int y=r.bottom-label_space;bar={r.left+start+gap,y-std::max(base,v),r.left+end-gap,y-std::min(base,v)};label={r.left+start,y,r.left+end,r.bottom};}if(bar.right>bar.left&&bar.bottom>bar.top)fill(dc,bar,ink);c.text(label,bars[i].label,font,t.text,(horizontal?DT_LEFT:DT_CENTER)|DT_VCENTER|DT_SINGLELINE|DT_NOPREFIX|DT_END_ELLIPSIS);}if(horizontal){int x=r.left+label_space+std::min(base,extent-1);fill(dc,{x,r.top,x+1,r.bottom},t.border);}else{int y=std::clamp<int>(r.bottom-label_space-base,r.top,r.bottom-1);fill(dc,{r.left,y,r.right,y+1},t.border);}}
void sparkline(HDC dc,RECT r,unsigned dpi,const ChartSeriesView& s,int lo,int hi) noexcept {if(!dc||!s.values||!s.count||s.count>INT32_MAX||lo>=hi||r.right<=r.left||r.bottom<=r.top||!RectVisible(dc,&r))return;GdiOwner<HPEN> pen(CreatePen(PS_SOLID,std::max(1,scale(1,dpi)),s.color));DcState guard(dc);if(!pen||!guard)return;IntersectClipRect(dc,r.left,r.top,r.right,r.bottom);SelectObject(dc,pen.get());int width=r.right-r.left-1,height=r.bottom-r.top-1;bool connected=false;series_pixels(s.values,s.missing,s.count,s.count,width,[&](int col,int v){int x=r.left+col,y=r.bottom-1-slider_offset(v,lo,hi,height);if(connected)LineTo(dc,x,y);else{MoveToEx(dc,x,y,nullptr);SetPixelV(dc,x,y,s.color);}connected=true;},[&]{connected=false;});}
}
