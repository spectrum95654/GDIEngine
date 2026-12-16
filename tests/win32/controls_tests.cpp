#include "LedoGDIControls.hpp"
#include "LedoGDIChart.hpp"
#include <cassert>
using namespace ledo_gdi;
namespace {int clicks=0;LRESULT CALLBACK proc(HWND w,UINT m,WPARAM p,LPARAM l){if(m==WM_COMMAND&&LOWORD(p)==1&&HIWORD(p)==BN_CLICKED)++clicks;return DefWindowProcW(w,m,p,l);}}
int main(){
    WNDCLASSW wc{};wc.lpfnWndProc=proc;wc.hInstance=GetModuleHandleW(nullptr);wc.lpszClassName=L"LedoGDI.ControlTests";assert(RegisterClassW(&wc));
    auto parent=CreateWindowW(wc.lpszClassName,L"test",WS_OVERLAPPEDWINDOW,0,0,500,400,nullptr,nullptr,wc.hInstance,nullptr);assert(parent);
    auto toggle=create_toggle(parent,1,L"Activado",false);auto slider=create_slider(parent,2,-20,300,50);const wchar_t* labels[]={L"A",L"B",L"C"};auto drop=create_dropdown(parent,3,labels,3,1);assert(toggle&&slider&&drop);ShowWindow(parent,SW_SHOWNOACTIVATE);
    assert(!toggle_value(toggle));SendMessageW(toggle,BM_CLICK,0,0);assert(toggle_value(toggle)&&clicks==1);set_toggle(toggle,false);assert(!toggle_value(toggle));
    assert(slider_value(slider)==50);set_slider(slider,999);assert(slider_value(slider)==300);set_slider(slider,-999);assert(slider_value(slider)==-20);
    assert(is_rounded_dropdown(drop));
    assert(dropdown_value(drop)==1);set_dropdown(drop,2);assert(dropdown_value(drop)==2);
    auto theme=dark_theme();ToggleStyle style{&theme,nullptr};assert(style_toggle(toggle,style));
    HWND controls[]={toggle,slider,drop};Box b[]={{10,10,250,30},{10,50,250,30},{10,90,250,180}};apply_layout(parent,controls,b,3);
    DibSurface surface;assert(surface.ensure(nullptr,400));assert(set_slider_style(slider,{false,true}));SendMessageW(slider,WM_PRINTCLIENT,reinterpret_cast<WPARAM>(surface.dc()),PRF_CLIENT);assert(set_slider_style(slider,{true,false}));SendMessageW(toggle,WM_PRINTCLIENT,reinterpret_cast<WPARAM>(surface.dc()),PRF_CLIENT);GdiFlush();assert(GetPixel(surface.dc(),249,29)==theme.background);
    // Reuse a dirty surface and compare with a fresh rendering at the same value.
    for(int value:{-20,50,160,300,-20}){set_slider(slider,value);SendMessageW(slider,WM_PRINTCLIENT,reinterpret_cast<WPARAM>(surface.dc()),PRF_CLIENT);GdiFlush();DibSurface clean;assert(clean.ensure(nullptr,400));SendMessageW(slider,WM_PRINTCLIENT,reinterpret_cast<WPARAM>(clean.dc()),PRF_CLIENT);GdiFlush();for(int y=0;y<30;++y)for(int x=0;x<250;++x)assert(GetPixel(surface.dc(),x,y)==GetPixel(clean.dc(),x,y));}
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
    ShowWindow(parent,SW_SHOWNOACTIVATE);UpdateWindow(parent);ValidateRect(parent,nullptr);invalidate_rect_transition(parent,{2,2,20,20},{100,100,110,110});auto region=CreateRectRgn(0,0,0,0);assert(region);assert(GetUpdateRgn(parent,region,FALSE)==COMPLEXREGION);assert(PtInRegion(region,5,5)&&!PtInRegion(region,50,50)&&PtInRegion(region,105,105));DeleteObject(region);
    DestroyWindow(parent);UnregisterClassW(wc.lpszClassName,wc.hInstance);
}
