#include "GDIEngine.hpp"
#include "GDISelection.hpp"
#include "GDIActionGeometry.hpp"
#include "detail/GDITechnicalGeometry.hpp"
#include "detail/GDICoverageComposition.hpp"
namespace gdi_engine {
void fill(HDC dc, RECT r, COLORREF color) {
    auto old=SetDCBrushColor(dc,color);
    FillRect(dc,&r,static_cast<HBRUSH>(GetStockObject(DC_BRUSH)));
    SetDCBrushColor(dc,old);
}
void rounded(HDC dc, RECT r, int diameter, COLORREF paper, COLORREF outline) {
    DcState guard(dc); if(!guard) return;
    SelectObject(dc,GetStockObject(DC_BRUSH)); SelectObject(dc,GetStockObject(DC_PEN));
    SetDCBrushColor(dc,paper); SetDCPenColor(dc,outline);
    RoundRect(dc,r.left,r.top,r.right,r.bottom,diameter,diameter);
}
namespace {
#if GDI_ENGINE_BASIC_File || GDI_ENGINE_BASIC_FileAdd || GDI_ENGINE_BASIC_Report
void file_outline(GlyphCanvas& c){c.path({{5,2},{15,2},{20,7},{20,22},{5,22},{5,2}});c.path({{15,2},{15,7},{20,7}});}
#endif
void geometry(GlyphCanvas& c,Glyph glyph) {
    switch(glyph) {
#if GDI_ENGINE_BASIC_System
    case Glyph::System:
        c.rounded(3,3,21,16,3); c.line(12,16,12,21); c.line(7,21,17,21); break;
#endif
#if GDI_ENGINE_BASIC_Memory
    case Glyph::Memory:
        c.rounded(2,5,22,17,3); for(int x:{6,10,14,18}) {c.line(x,9,x,13);c.line(x,17,x,20);} break;
#endif
#if GDI_ENGINE_BASIC_Graphics
    case Glyph::Graphics:
        technical_geometry::gpu(c); break;
#endif
#if GDI_ENGINE_BASIC_Report
    case Glyph::Report:
        file_outline(c); c.line(8,11,17,11); c.line(8,15,17,15); if(c.size_pixels()>20)c.line(8,19,14,19); break;
#endif
#if GDI_ENGINE_BASIC_Refresh
    case Glyph::Refresh:
        action_geometry::action_glyph<action_geometry::ActionIcon::Refresh>(c); break;
#endif
#if GDI_ENGINE_BASIC_Save
    case Glyph::Save:
        action_geometry::action_glyph<action_geometry::ActionIcon::Save>(c); break;
#endif
#if GDI_ENGINE_BASIC_Search
    case Glyph::Search: c.circle(10,10,7);c.line(15,15,21,21); break;
#endif
#if GDI_ENGINE_BASIC_Filter
    case Glyph::Filter: c.path({{3,4},{21,4},{14,13},{14,21},{10,18},{10,13},{3,4}}); break;
#endif
#if GDI_ENGINE_BASIC_Copy
    case Glyph::Copy: technical_geometry::copy(c); break;
#endif
#if GDI_ENGINE_BASIC_Paste
    case Glyph::Paste: technical_geometry::paste(c); break;
#endif
#if GDI_ENGINE_BASIC_Add
    case Glyph::Add: c.line(12,4,12,20);c.line(4,12,20,12); break;
#endif
#if GDI_ENGINE_BASIC_Remove
    case Glyph::Remove: c.line(4,12,20,12); break;
#endif
#if GDI_ENGINE_BASIC_Delete
    case Glyph::Delete: action_geometry::action_glyph<action_geometry::ActionIcon::Trash>(c); break;
#endif
#if GDI_ENGINE_BASIC_Edit
    case Glyph::Edit: c.path({{3,21},{5,14},{16,3},{21,8},{10,19},{3,21}});c.line(13,6,18,11); break;
#endif
#if GDI_ENGINE_BASIC_Folder
    case Glyph::Folder: c.path({{2,5},{9,5},{12,8},{22,8},{22,20},{2,20},{2,5}}); break;
#endif
#if GDI_ENGINE_BASIC_FolderOpen
    case Glyph::FolderOpen: c.path({{2,20},{2,5},{9,5},{12,8},{20,8},{20,11}});c.path({{2,20},{6,11},{22,11},{18,20},{2,20}}); break;
#endif
#if GDI_ENGINE_BASIC_File
    case Glyph::File: file_outline(c); break;
#endif
#if GDI_ENGINE_BASIC_FileAdd
    case Glyph::FileAdd: file_outline(c);c.line(9,14,16,14);c.line(12,10,12,18); break;
#endif
#if GDI_ENGINE_BASIC_Wifi
    case Glyph::Wifi: c.curve(2,8,{{7,2},{17,2},{22,8}});c.curve(5,12,{{9,8},{15,8},{19,12}});c.curve(8,16,{{10,14},{14,14},{16,16}});c.filled_circle(12,20,1); break;
#endif
#if GDI_ENGINE_BASIC_Bluetooth
    case Glyph::Bluetooth: technical_geometry::bluetooth(c); break;
#endif
#if GDI_ENGINE_BASIC_Ethernet
    case Glyph::Ethernet: c.path({{3,5},{21,5},{21,16},{16,16},{16,20},{8,20},{8,16},{3,16},{3,5}});if(c.size_pixels()<=20){for(int x:{8,12,16})c.line(x,6,x,10);}else{for(int x:{7,10,13,16})c.line(x,6,x,10); } break;
#endif
#if GDI_ENGINE_BASIC_Usb
    case Glyph::Usb: technical_geometry::usb(c); break;
#endif
#if GDI_ENGINE_BASIC_Drive
    case Glyph::Drive: c.rounded(3,3,21,21,3);c.circle(12,10,4);c.line(12,10,17,15);if(c.size_pixels()>20)c.filled_circle(17,18,1); break;
#endif
#if GDI_ENGINE_BASIC_Mouse
    case Glyph::Mouse: c.rounded(6,2,18,22,10);c.line(12,2,12,10);c.line(6,10,18,10); break;
#endif
#if GDI_ENGINE_BASIC_BarChart
    case Glyph::BarChart: c.path({{3,3},{3,21},{22,21}});c.line(8,17,8,13);c.line(13,17,13,9);c.line(18,17,18,5); break;
#endif
#if GDI_ENGINE_BASIC_HistoryChart
    case Glyph::HistoryChart: c.path({{3,3},{3,21},{22,21}});c.path({{4,15},{7,10},{11,17},{15,7},{18,11},{22,4}}); break;
#endif
#if GDI_ENGINE_BASIC_CurveEditor
    case Glyph::CurveEditor: c.path({{3,3},{3,21},{22,21}});c.path({{4,17},{10,14},{15,6},{22,6}});for(auto p:{POINT{4,17},POINT{10,14},POINT{15,6},POINT{22,6}})c.filled_circle(p.x,p.y,1); break;
#endif
#if GDI_ENGINE_BASIC_Activity
    case Glyph::Activity: c.path({{2,12},{7,12},{10,4},{14,20},{17,12},{22,12}}); break;
#endif
#if GDI_ENGINE_BASIC_Temperature
    case Glyph::Temperature: technical_geometry::temperature(c); break;
#endif
#if GDI_ENGINE_BASIC_Warning
    case Glyph::Warning: c.path({{12,3},{22,21},{2,21},{12,3}});c.line(12,8,12,14);c.filled_circle(12,17,1); break;
#endif
#if GDI_ENGINE_BASIC_Error
    case Glyph::Error: c.circle(12,12,10);c.line(8,8,16,16);c.line(16,8,8,16); break;
#endif
#if GDI_ENGINE_BASIC_Success
    case Glyph::Success: c.circle(12,12,10);c.path({{6,12},{10,16},{18,7}}); break;
#endif
#if GDI_ENGINE_BASIC_Pause
    case Glyph::Pause: c.line(9,5,9,19);c.line(15,5,15,19); break;
#endif
#if GDI_ENGINE_BASIC_Lock
    case Glyph::Lock: technical_geometry::lock(c,true); break;
#endif
#if GDI_ENGINE_BASIC_Unlock
    case Glyph::Unlock: technical_geometry::lock(c,false); break;
#endif
#if GDI_ENGINE_BASIC_Terminal
    case Glyph::Terminal: technical_geometry::terminal(c); break;
#endif
#if GDI_ENGINE_BASIC_Tree
    case Glyph::Tree: c.path({{4,3},{4,19},{9,19}});c.line(4,10,9,10);c.rounded(9,7,21,12,2);c.rounded(9,16,21,21,2); break;
#endif
    default:break;
    }
}
void blit_mask(HDC dc,int cx,int cy,int size,const std::uint8_t* coverage,COLORREF ink,COLORREF paper,std::uint32_t* pixels,detail::CoveragePalette& colors){
    const auto rgb=[](COLORREF c){return (std::uint32_t(GetRValue(c))<<16)|(std::uint32_t(GetGValue(c))<<8)|GetBValue(c);};
    const auto& palette=colors.get(rgb(ink),rgb(paper));
    detail::compose_coverage(coverage,pixels,static_cast<std::size_t>(size)*size,palette);
    BITMAPINFO bi{};bi.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);bi.bmiHeader.biWidth=size;bi.bmiHeader.biHeight=-size;bi.bmiHeader.biPlanes=1;bi.bmiHeader.biBitCount=32;bi.bmiHeader.biCompression=BI_RGB;
    StretchDIBits(dc,cx-size/2,cy-size/2,size,size,0,0,size,size,pixels,&bi,DIB_RGB_COLORS,SRCCOPY);
}
}
bool basic_glyph_available(Glyph glyph) noexcept {switch(glyph){
#if GDI_ENGINE_BASIC_System
case Glyph::System: return true;
#endif
#if GDI_ENGINE_BASIC_Memory
case Glyph::Memory: return true;
#endif
#if GDI_ENGINE_BASIC_Graphics
case Glyph::Graphics: return true;
#endif
#if GDI_ENGINE_BASIC_Report
case Glyph::Report: return true;
#endif
#if GDI_ENGINE_BASIC_Refresh
case Glyph::Refresh: return true;
#endif
#if GDI_ENGINE_BASIC_Save
case Glyph::Save: return true;
#endif
#if GDI_ENGINE_BASIC_Search
case Glyph::Search: return true;
#endif
#if GDI_ENGINE_BASIC_Filter
case Glyph::Filter: return true;
#endif
#if GDI_ENGINE_BASIC_Copy
case Glyph::Copy: return true;
#endif
#if GDI_ENGINE_BASIC_Paste
case Glyph::Paste: return true;
#endif
#if GDI_ENGINE_BASIC_Add
case Glyph::Add: return true;
#endif
#if GDI_ENGINE_BASIC_Remove
case Glyph::Remove: return true;
#endif
#if GDI_ENGINE_BASIC_Delete
case Glyph::Delete: return true;
#endif
#if GDI_ENGINE_BASIC_Edit
case Glyph::Edit: return true;
#endif
#if GDI_ENGINE_BASIC_Folder
case Glyph::Folder: return true;
#endif
#if GDI_ENGINE_BASIC_FolderOpen
case Glyph::FolderOpen: return true;
#endif
#if GDI_ENGINE_BASIC_File
case Glyph::File: return true;
#endif
#if GDI_ENGINE_BASIC_FileAdd
case Glyph::FileAdd: return true;
#endif
#if GDI_ENGINE_BASIC_Wifi
case Glyph::Wifi: return true;
#endif
#if GDI_ENGINE_BASIC_Bluetooth
case Glyph::Bluetooth: return true;
#endif
#if GDI_ENGINE_BASIC_Ethernet
case Glyph::Ethernet: return true;
#endif
#if GDI_ENGINE_BASIC_Usb
case Glyph::Usb: return true;
#endif
#if GDI_ENGINE_BASIC_Drive
case Glyph::Drive: return true;
#endif
#if GDI_ENGINE_BASIC_Mouse
case Glyph::Mouse: return true;
#endif
#if GDI_ENGINE_BASIC_BarChart
case Glyph::BarChart: return true;
#endif
#if GDI_ENGINE_BASIC_HistoryChart
case Glyph::HistoryChart: return true;
#endif
#if GDI_ENGINE_BASIC_CurveEditor
case Glyph::CurveEditor: return true;
#endif
#if GDI_ENGINE_BASIC_Activity
case Glyph::Activity: return true;
#endif
#if GDI_ENGINE_BASIC_Temperature
case Glyph::Temperature: return true;
#endif
#if GDI_ENGINE_BASIC_Warning
case Glyph::Warning: return true;
#endif
#if GDI_ENGINE_BASIC_Error
case Glyph::Error: return true;
#endif
#if GDI_ENGINE_BASIC_Success
case Glyph::Success: return true;
#endif
#if GDI_ENGINE_BASIC_Pause
case Glyph::Pause: return true;
#endif
#if GDI_ENGINE_BASIC_Lock
case Glyph::Lock: return true;
#endif
#if GDI_ENGINE_BASIC_Unlock
case Glyph::Unlock: return true;
#endif
#if GDI_ENGINE_BASIC_Terminal
case Glyph::Terminal: return true;
#endif
#if GDI_ENGINE_BASIC_Tree
case Glyph::Tree: return true;
#endif
default:return false;}}
const wchar_t* glyph_name(Glyph g) noexcept {switch(g){case Glyph::System:return L"System";case Glyph::Memory:return L"Memory";case Glyph::Graphics:return L"Graphics";case Glyph::Report:return L"Report";case Glyph::Refresh:return L"Refresh";case Glyph::Save:return L"Save";case Glyph::Search:return L"Search";case Glyph::Filter:return L"Filter";case Glyph::Copy:return L"Copy";case Glyph::Paste:return L"Paste";case Glyph::Add:return L"Add";case Glyph::Remove:return L"Remove";case Glyph::Delete:return L"Delete";case Glyph::Edit:return L"Edit";case Glyph::Folder:return L"Folder";case Glyph::FolderOpen:return L"FolderOpen";case Glyph::File:return L"File";case Glyph::FileAdd:return L"FileAdd";case Glyph::Wifi:return L"Wifi";case Glyph::Bluetooth:return L"Bluetooth";case Glyph::Ethernet:return L"Ethernet";case Glyph::Usb:return L"Usb";case Glyph::Drive:return L"Drive";case Glyph::Mouse:return L"Mouse";case Glyph::BarChart:return L"BarChart";case Glyph::HistoryChart:return L"HistoryChart";case Glyph::CurveEditor:return L"CurveEditor";case Glyph::Activity:return L"Activity";case Glyph::Temperature:return L"Temperature";case Glyph::Warning:return L"Warning";case Glyph::Error:return L"Error";case Glyph::Success:return L"Success";case Glyph::Pause:return L"Pause";case Glyph::Lock:return L"Lock";case Glyph::Unlock:return L"Unlock";case Glyph::Terminal:return L"Terminal";case Glyph::Tree:return L"Tree";default:return L"";}}
GlyphCategory glyph_category(Glyph g) noexcept {switch(g){case Glyph::System:return GlyphCategory::Peripherals;case Glyph::Memory:return GlyphCategory::Hardware;case Glyph::Graphics:return GlyphCategory::Hardware;case Glyph::Report:return GlyphCategory::Navigation;case Glyph::Refresh:return GlyphCategory::Actions;case Glyph::Save:return GlyphCategory::Actions;case Glyph::Search:return GlyphCategory::Actions;case Glyph::Filter:return GlyphCategory::Actions;case Glyph::Copy:return GlyphCategory::Actions;case Glyph::Paste:return GlyphCategory::Actions;case Glyph::Add:return GlyphCategory::Actions;case Glyph::Remove:return GlyphCategory::Actions;case Glyph::Delete:return GlyphCategory::Actions;case Glyph::Edit:return GlyphCategory::Actions;case Glyph::Folder:return GlyphCategory::Navigation;case Glyph::FolderOpen:return GlyphCategory::Navigation;case Glyph::File:return GlyphCategory::Navigation;case Glyph::FileAdd:return GlyphCategory::Navigation;case Glyph::Wifi:return GlyphCategory::Connectivity;case Glyph::Bluetooth:return GlyphCategory::Connectivity;case Glyph::Ethernet:return GlyphCategory::Connectivity;case Glyph::Usb:return GlyphCategory::Connectivity;case Glyph::Drive:return GlyphCategory::Hardware;case Glyph::Mouse:return GlyphCategory::Peripherals;case Glyph::BarChart:return GlyphCategory::Charts;case Glyph::HistoryChart:return GlyphCategory::Charts;case Glyph::CurveEditor:return GlyphCategory::Charts;case Glyph::Activity:return GlyphCategory::Charts;case Glyph::Temperature:return GlyphCategory::Hardware;case Glyph::Warning:return GlyphCategory::States;case Glyph::Error:return GlyphCategory::States;case Glyph::Success:return GlyphCategory::States;case Glyph::Pause:return GlyphCategory::States;case Glyph::Lock:return GlyphCategory::Actions;case Glyph::Unlock:return GlyphCategory::Actions;case Glyph::Terminal:return GlyphCategory::Actions;case Glyph::Tree:return GlyphCategory::Navigation;default:return GlyphCategory::Actions;}}
IconWorkspace& shared_icon_workspace() noexcept {
    thread_local IconWorkspace workspace(IconWorkspace::default_budget,false);
    return workspace;
}
void detail::draw_geometry(HDC dc,int cx,int cy,int size,IconKey key,COLORREF ink,COLORREF paper,GeometryPainter painter,const void* context,IconWorkspace* workspace){
    if(!dc||!painter||size<=0||size>256||key.grid<=0||key.stroke<=0)return;
    RECT bounds{cx-size/2,cy-size/2,cx-size/2+size,cy-size/2+size};
    if(!RectVisible(dc,&bounds))return;
    const auto direct=[&]{GlyphCanvas c(dc,cx,cy,size,ink,paper,key.grid,key.stroke);painter(c,context);};
    if(!workspace||!workspace->can_cache(size)){direct();return;}
    if(const auto* e=workspace->cache_.find(key,size)){
        std::array<std::uint32_t,32*32> small;
        auto* pixels=size<=32?small.data():workspace->composition(static_cast<std::size_t>(size)*size);
        if(pixels){++workspace->stats_.hits;blit_mask(dc,cx,cy,size,e->coverage.get(),ink,paper,pixels,workspace->palette_);return;}
        ++workspace->stats_.misses;direct();return;
    }
    ++workspace->stats_.misses;
    auto* e=workspace->cache_.prepare(key,size);
    if(!e){direct();return;}
    bool success=false;
    {GlyphCanvas c(dc,cx,cy,size,ink,paper,key.grid,key.stroke,size<=32&&workspace->retain_scratch_?&workspace->scratch_:nullptr,e->coverage.get(),&success);painter(c,context);}
    if(success)workspace->cache_.commit(*e);else workspace->cache_.discard(*e);
}
void draw(HDC dc,int cx,int cy,int size,Glyph glyph,COLORREF ink,COLORREF paper,IconWorkspace* workspace){
    if(!basic_glyph_available(glyph))return;
    detail::draw_geometry(dc,cx,cy,size,{detail::IconFamily::Basic,static_cast<unsigned>(glyph)},ink,paper,[](GlyphCanvas& c,const void* g){geometry(c,*static_cast<const Glyph*>(g));},&glyph,workspace);
}
}
