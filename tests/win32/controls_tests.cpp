#include "GDIControls.hpp"
#include "GDIChart.hpp"
#include "GDIStroke.hpp"
#include <cassert>
#include <windowsx.h>
using namespace gdi_engine;
namespace {int clicks=0,tracks=0,ends=0,scrolls=0;unsigned last_scroll=0;LRESULT CALLBACK proc(HWND w,UINT m,WPARAM p,LPARAM l){if(m==WM_COMMAND&&LOWORD(p)==1&&HIWORD(p)==BN_CLICKED)++clicks;if(m==WM_HSCROLL){++scrolls;last_scroll=LOWORD(p);}if(m==WM_HSCROLL&&LOWORD(p)==TB_THUMBTRACK)++tracks;if(m==WM_HSCROLL&&LOWORD(p)==TB_ENDTRACK)++ends;return DefWindowProcW(w,m,p,l);}}
int main(){
    WNDCLASSW wc{};wc.lpfnWndProc=proc;wc.hInstance=GetModuleHandleW(nullptr);wc.lpszClassName=L"GDI.ControlTests";assert(RegisterClassW(&wc));
    auto parent=CreateWindowW(wc.lpszClassName,L"test",WS_OVERLAPPEDWINDOW,0,0,500,400,nullptr,nullptr,wc.hInstance,nullptr);assert(parent);
    auto toggle=create_toggle(parent,1,L"Activado",false);auto slider=create_slider(parent,2,-20,300,50);const wchar_t* labels[]={L"A",L"B",L"C"};auto drop=create_dropdown(parent,3,labels,3,1);assert(toggle&&slider&&drop);ShowWindow(parent,SW_SHOWNOACTIVATE);
    assert(!toggle_value(toggle));SendMessageW(toggle,BM_CLICK,0,0);assert(toggle_value(toggle)&&clicks==1);set_toggle(toggle,false);assert(!toggle_value(toggle));
    assert(slider_value(slider)==50);set_slider(slider,999);assert(slider_value(slider)==300);set_slider(slider,-999);assert(slider_value(slider)==-20);
    assert(is_rounded_dropdown(drop));
    assert(dropdown_value(drop)==1);set_dropdown(drop,2);assert(dropdown_value(drop)==2);
    auto theme=dark_theme();ToggleStyle style{&theme,nullptr};assert(style_toggle(toggle,style));
    HWND controls[]={toggle,slider,drop};Box b[]={{10,10,250,30},{10,50,250,30},{10,90,250,180}};apply_layout(parent,controls,b,3);
    DibSurface surface;assert(surface.ensure(nullptr,400));
    // The owner-drawn path used by PredatorNative must also respect the same 40x20 track.
    for(const auto t:{light_theme(),dark_theme()}){
      DrawContext c(surface.dc(),96,t);c.background({0,0,48,30});c.toggle({0,0,48,30},true);
      GdiFlush();assert(GetPixel(surface.dc(),0,15)==t.background&&GetPixel(surface.dc(),47,15)==t.background);
      assert(GetPixel(surface.dc(),14,15)==t.accent&&GetPixel(surface.dc(),34,15)==RGB(255,255,255));
    }
    assert(set_slider_style(slider,{false,true}));SendMessageW(slider,WM_PRINTCLIENT,reinterpret_cast<WPARAM>(surface.dc()),PRF_CLIENT);assert(set_slider_style(slider,{true,false}));SendMessageW(toggle,WM_PRINTCLIENT,reinterpret_cast<WPARAM>(surface.dc()),PRF_CLIENT);GdiFlush();assert(GetPixel(surface.dc(),249,29)==theme.background);
    // Both switch transitions must overwrite the previous knob completely.
    for(const auto t:{light_theme(),dark_theme()}){
      theme=t;
      for(bool on:{true,false,true,false}){
        set_toggle(toggle,on);assert(toggle_value(toggle)==on);
        SendMessageW(toggle,WM_PRINTCLIENT,reinterpret_cast<WPARAM>(surface.dc()),PRF_CLIENT);
        DibSurface clean;assert(clean.ensure(nullptr,400));
        SendMessageW(toggle,WM_PRINTCLIENT,reinterpret_cast<WPARAM>(clean.dc()),PRF_CLIENT);GdiFlush();
        for(int y=0;y<30;++y)for(int x=0;x<250;++x)assert(GetPixel(surface.dc(),x,y)==GetPixel(clean.dc(),x,y));
      }
    }
    theme=dark_theme();
    // Reuse a dirty surface and compare with a fresh rendering at the same value.
    for(int value:{-20,50,160,300,-20}){set_slider(slider,value);SendMessageW(slider,WM_PRINTCLIENT,reinterpret_cast<WPARAM>(surface.dc()),PRF_CLIENT);GdiFlush();DibSurface clean;assert(clean.ensure(nullptr,400));SendMessageW(slider,WM_PRINTCLIENT,reinterpret_cast<WPARAM>(clean.dc()),PRF_CLIENT);GdiFlush();for(int y=0;y<30;++y)for(int x=0;x<250;++x)assert(GetPixel(surface.dc(),x,y)==GetPixel(clean.dc(),x,y));}
    // Track live value immediately; painting is queued/coalesced until WM_PAINT.
    RECT channel{};SendMessageW(slider,TBM_GETCHANNELRECT,0,reinterpret_cast<LPARAM>(&channel));
    RECT thumb{},client{};GetClientRect(slider,&client);SendMessageW(slider,TBM_GETTHUMBRECT,0,reinterpret_cast<LPARAM>(&thumb));
    const auto track=slider_track(client.right,client.bottom,channel.left,channel.right,(thumb.top+thumb.bottom)/2,window_dpi(slider));
    const int left=track.left,right=track.right;
    assert(left-track.radius>=1&&right+track.radius<client.right);
    assert(right>left+20);
    set_slider(slider,-20);UpdateWindow(slider);
    SendMessageW(slider,WM_LBUTTONDOWN,MK_LBUTTON,MAKELPARAM(left,15));
    assert(GetCapture()==slider);
    ValidateRect(parent,nullptr);UpdateWindow(slider);const int before_tracks=tracks;
    SendMessageW(slider,WM_MOUSEMOVE,MK_LBUTTON,MAKELPARAM((left+right)/2,15));
    assert(slider_value(slider)>-20&&slider_value(slider)<300);
    assert(tracks==before_tracks+1);assert(GetUpdateRect(slider,nullptr,FALSE));assert(!GetUpdateRect(parent,nullptr,FALSE));UpdateWindow(slider);
    SendMessageW(slider,WM_MOUSEMOVE,MK_LBUTTON,MAKELPARAM((left+right)/2,15));assert(tracks==before_tracks+1);assert(!GetUpdateRect(slider,nullptr,FALSE));
    SendMessageW(slider,WM_MOUSEMOVE,MK_LBUTTON,MAKELPARAM(right,15));
    assert(slider_value(slider)==300&&GetCapture()==slider);
    assert(tracks==before_tracks+2);assert(GetUpdateRect(slider,nullptr,FALSE));UpdateWindow(slider);
    SendMessageW(slider,WM_LBUTTONUP,0,MAKELPARAM(right,15));
    assert(GetCapture()!=slider&&ends==1&&slider_value(slider)==300);
    // Own wheel/key input without duplicate native notification or painting.
    SendMessageW(slider,TBM_SETLINESIZE,0,3);SendMessageW(slider,TBM_SETPAGESIZE,0,11);
    set_slider(slider,50);UpdateWindow(slider);ValidateRect(parent,nullptr);
    const int before_input=scrolls;
    auto wheel=[&](UINT message,int delta){SendMessageW(slider,message,MAKEWPARAM(0,static_cast<WORD>(delta)),0);};
    auto key=[&](WPARAM k){SendMessageW(slider,WM_KEYDOWN,k,0);SendMessageW(slider,WM_KEYUP,k,0);};
    wheel(WM_MOUSEWHEEL,60);assert(slider_value(slider)==50&&scrolls==before_input&&!GetUpdateRect(slider,nullptr,FALSE));
    wheel(WM_MOUSEHWHEEL,60);assert(slider_value(slider)==50&&scrolls==before_input);
    // Independent axes, and style updates must preserve pending wheel fractions.
    assert(set_slider_style(slider,{false,true}));assert(set_slider_style(slider,{true,false}));UpdateWindow(slider);
    wheel(WM_MOUSEWHEEL,60);assert(slider_value(slider)==53&&scrolls==before_input+1&&last_scroll==TB_LINEDOWN);
    assert(GetUpdateRect(slider,nullptr,FALSE)&&!GetUpdateRect(parent,nullptr,FALSE));UpdateWindow(slider);
    wheel(WM_MOUSEHWHEEL,60);assert(slider_value(slider)==56&&scrolls==before_input+2);
    wheel(WM_MOUSEWHEEL,-240);assert(slider_value(slider)==50&&scrolls==before_input+3&&last_scroll==TB_LINEUP);
    wheel(WM_MOUSEHWHEEL,-120);assert(slider_value(slider)==47&&scrolls==before_input+4);
    key(VK_UP);key(VK_RIGHT);assert(slider_value(slider)==53&&scrolls==before_input+6);
    key(VK_DOWN);key(VK_LEFT);assert(slider_value(slider)==47&&scrolls==before_input+8);
    key(VK_PRIOR);assert(slider_value(slider)==58&&scrolls==before_input+9);
    key(VK_NEXT);assert(slider_value(slider)==47&&scrolls==before_input+10);
    key(VK_HOME);assert(slider_value(slider)==-20&&scrolls==before_input+11);
    wheel(WM_MOUSEWHEEL,-120);key(VK_LEFT);assert(slider_value(slider)==-20&&scrolls==before_input+11);
    key(VK_END);assert(slider_value(slider)==300&&scrolls==before_input+12);
    wheel(WM_MOUSEWHEEL,120);key(VK_RIGHT);assert(slider_value(slider)==300&&scrolls==before_input+12);
    wheel(WM_MOUSEWHEEL,-60);EnableWindow(slider,FALSE);wheel(WM_MOUSEWHEEL,-120);key(VK_LEFT);
    assert(slider_value(slider)==300&&scrolls==before_input+12);EnableWindow(slider,TRUE);
    wheel(WM_MOUSEWHEEL,-60);assert(slider_value(slider)==300&&scrolls==before_input+12);
    wheel(WM_MOUSEWHEEL,-60);assert(slider_value(slider)==297&&scrolls==before_input+13);
    // Dirty surface after wheel motion must equal a fresh full rendering.
    SendMessageW(slider,WM_PRINTCLIENT,reinterpret_cast<WPARAM>(surface.dc()),PRF_CLIENT);
    {DibSurface fresh;assert(fresh.ensure(nullptr,400));SendMessageW(slider,WM_PRINTCLIENT,reinterpret_cast<WPARAM>(fresh.dc()),PRF_CLIENT);GdiFlush();
    for(int y=0;y<30;++y)for(int x=0;x<250;++x)assert(GetPixel(surface.dc(),x,y)==GetPixel(fresh.dc(),x,y));}
    assert(set_dropdown_theme(drop,theme));
    SendMessageW(drop,WM_PRINTCLIENT,reinterpret_cast<WPARAM>(surface.dc()),PRF_CLIENT);
    GdiFlush();HIGHCONTRASTW hc{sizeof(hc)};if(SystemParametersInfoW(SPI_GETHIGHCONTRAST,sizeof(hc),&hc,0)&&!(hc.dwFlags&HCF_HIGHCONTRASTON))assert(GetPixel(surface.dc(),120,5)==theme.surface);
    assert(set_dropdown_theme(drop,dropdown_light_theme()));
    wchar_t long_label[300]{};for(int i=0;i<299;++i)long_label[i]=L'A';
    assert(SendMessageW(drop,CB_ADDSTRING,0,reinterpret_cast<LPARAM>(long_label))==3);set_dropdown(drop,3);
    SendMessageW(drop,WM_PRINTCLIENT,reinterpret_cast<WPARAM>(surface.dc()),PRF_CLIENT);
    auto combo_baseline=GetGuiResources(GetCurrentProcess(),GR_GDIOBJECTS);
    for(int i=0;i<100;++i)SendMessageW(drop,WM_PRINTCLIENT,reinterpret_cast<WPARAM>(surface.dc()),PRF_CLIENT);
    GdiFlush();assert(GetGuiResources(GetCurrentProcess(),GR_GDIOBJECTS)==combo_baseline);
    TemperatureHistory hist;hist.add(0,100,30);hist.add(0,200,60);hist.add(1,100,40);hist.add(1,200,45);
    GdiOwner<HFONT> font(create_font(96,12,L"Segoe UI"));assert(font);temperature_chart(surface.dc(),{0,0,400,300},96,font.get(),theme,hist,200);
    GdiFlush();auto baseline=GetGuiResources(GetCurrentProcess(),GR_GDIOBJECTS);for(int i=0;i<200;++i)temperature_chart(surface.dc(),{0,0,400,300},96,font.get(),theme,hist,200);GdiFlush();assert(GetGuiResources(GetCurrentProcess(),GR_GDIOBJECTS)==baseline);
    // The GDI composition must preserve gaps and fractional edge coverage.
    fill(surface.dc(),{0,0,100,50},RGB(255,255,255));
    {SmoothStroke line(surface.dc(),{0,0,100,50},96,RGB(0,0,0),{2,true});line.point({5,10});line.point({25,10});line.gap();line.point({60,10});line.point({80,10});}
    GdiFlush();assert(GetPixel(surface.dc(),15,10)==RGB(0,0,0));
    const auto edge=GetPixel(surface.dc(),15,11);assert(GetRValue(edge)>0&&GetRValue(edge)<255);
    assert(GetPixel(surface.dc(),40,10)==RGB(255,255,255));
    ShowWindow(parent,SW_SHOWNOACTIVATE);UpdateWindow(parent);ValidateRect(parent,nullptr);invalidate_rect_transition(parent,{2,2,20,20},{100,100,110,110});auto region=CreateRectRgn(0,0,0,0);assert(region);assert(GetUpdateRgn(parent,region,FALSE)==COMPLEXREGION);assert(PtInRegion(region,5,5)&&!PtInRegion(region,50,50)&&PtInRegion(region,105,105));DeleteObject(region);
    DestroyWindow(parent);UnregisterClassW(wc.lpszClassName,wc.hInstance);
}
