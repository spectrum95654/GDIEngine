#include "GDIEngine.hpp"
#include "GDISelection.hpp"
#include "GDIActionGeometry.hpp"
#include "detail/GDITechnicalGeometry.hpp"
#include "detail/GDICoverageComposition.hpp"

namespace gdi_engine {
void fill(HDC dc, RECT r, COLORREF color) {
    auto old = SetDCBrushColor(dc, color);
    FillRect(dc, &r, static_cast<HBRUSH>(GetStockObject(DC_BRUSH)));
    SetDCBrushColor(dc, old);
}

void rounded(HDC dc, RECT r, int diameter, COLORREF paper, COLORREF outline) {
    DcState guard(dc);
    if (!guard)
        return;
    SelectObject(dc, GetStockObject(DC_BRUSH));
    SelectObject(dc, GetStockObject(DC_PEN));
    SetDCBrushColor(dc, paper);
    SetDCPenColor(dc, outline);
    RoundRect(dc, r.left, r.top, r.right, r.bottom, diameter, diameter);
}

namespace {
#if GDI_ENGINE_BASIC_File || GDI_ENGINE_BASIC_FileAdd || GDI_ENGINE_BASIC_Report
void file_outline(GlyphCanvas &c) {
    c.path({{5, 2}, {15, 2}, {20, 7}, {20, 22}, {5, 22}, {5, 2}});
    c.path({{15, 2}, {15, 7}, {20, 7}});
}
#endif
// All new basic glyphs use the existing 24-unit canvas and uniform stroke.
#if GDI_ENGINE_BASIC_Volume || GDI_ENGINE_BASIC_VolumeMute
void speaker_outline(GlyphCanvas &c) {
    c.path({{3, 9}, {7, 9}, {12, 4}, {12, 20}, {7, 15}, {3, 15}, {3, 9}});
}
#endif
#if GDI_ENGINE_BASIC_Microphone || GDI_ENGINE_BASIC_MicrophoneMute
void microphone_outline(GlyphCanvas &c) {
    c.rounded(9, 3, 15, 14, 6);
    c.curve(5, 11, {{5, 21}, {19, 21}, {19, 11}});
    c.line(12, 19, 12, 22);
    c.line(8, 22, 16, 22);
}
#endif
#if GDI_ENGINE_BASIC_Shield || GDI_ENGINE_BASIC_ShieldCheck || GDI_ENGINE_BASIC_ShieldAlert
void shield_outline(GlyphCanvas &c) {
    c.path({{12, 2}, {21, 6}, {21, 12}});
    c.curve(21, 12, {{21, 17}, {16, 20}, {12, 22}, {8, 20}, {3, 17}, {3, 12}});
    c.path({{3, 12}, {3, 6}, {12, 2}});
}
#endif
#if GDI_ENGINE_BASIC_Package || GDI_ENGINE_BASIC_PackageCheck
void package_outline(GlyphCanvas &c) {
    c.path({{3, 7}, {12, 2}, {21, 7}, {21, 17}, {12, 22}, {3, 17}, {3, 7}, {12, 12}, {21, 7}});
    c.line(12, 12, 12, 22);
    c.line(7, 5, 16, 10);
}
#endif
#if GDI_ENGINE_BASIC_User || GDI_ENGINE_BASIC_Users
void user_outline(GlyphCanvas &c) {
    c.circle(10, 7, 4);
    c.curve(2, 21, {{2, 10}, {18, 10}, {18, 21}});
    c.line(2, 21, 18, 21);
}
#endif
#if GDI_ENGINE_BASIC_System || GDI_ENGINE_BASIC_MonitorOff
void monitor_outline(GlyphCanvas &c) {
    c.rounded(3, 3, 21, 16, 3);
    c.line(12, 16, 12, 21);
    c.line(7, 21, 17, 21);
}
#endif
#if GDI_ENGINE_BASIC_Wifi || GDI_ENGINE_BASIC_WifiOff
void wifi_outline(GlyphCanvas &c) {
    c.curve(2, 8, {{7, 2}, {17, 2}, {22, 8}});
    c.curve(5, 12, {{9, 8}, {15, 8}, {19, 12}});
    c.curve(8, 16, {{10, 14}, {14, 14}, {16, 16}});
    c.filled_circle(12, 20, 1);
}
#endif
#if GDI_ENGINE_BASIC_Ethernet || GDI_ENGINE_BASIC_EthernetOff
void ethernet_outline(GlyphCanvas &c) {
    c.path({{3, 5}, {21, 5}, {21, 16}, {16, 16}, {16, 20}, {8, 20}, {8, 16}, {3, 16}, {3, 5}});
    if (c.size_pixels() <= 20) {
        for (int x : {8, 12, 16})
            c.line(x, 6, x, 10);
    } else {
        for (int x : {7, 10, 13, 16})
            c.line(x, 6, x, 10);
    }
}
#endif
#if GDI_ENGINE_BASIC_Camera || GDI_ENGINE_BASIC_CameraOff
void camera_outline(GlyphCanvas &c) {
    c.path({{3, 7}, {7, 7}, {9, 4}, {15, 4}, {17, 7}, {21, 7}, {21, 21}, {3, 21}, {3, 7}});
    c.circle(12, 14, 4);
}
#endif
#if GDI_ENGINE_BASIC_Bell || GDI_ENGINE_BASIC_BellOff
void bell_outline(GlyphCanvas &c) {
    c.curve(6, 10, {{6, 6}, {8, 4}, {12, 4}, {16, 4}, {18, 6}, {18, 10}});
    c.path({{6, 10}, {6, 15}, {3, 18}, {21, 18}, {18, 15}, {18, 10}});
    c.curve(10, 21, {{11, 23}, {13, 23}, {14, 21}});
    c.line(12, 2, 12, 4);
}
#endif
#if GDI_ENGINE_BASIC_Pin || GDI_ENGINE_BASIC_PinOff
void pin_outline(GlyphCanvas &c) {
    c.path(
        {{8, 3}, {16, 3}, {15, 5}, {15, 10}, {19, 14}, {19, 16}, {5, 16}, {5, 14}, {9, 10}, {9, 5}, {8, 3}});
    c.line(12, 16, 12, 22);
}
#endif
void geometry(GlyphCanvas &c, Glyph glyph) {
    switch (glyph) {
#if GDI_ENGINE_BASIC_System
    case Glyph::System:
        monitor_outline(c);
        break;
#endif
#if GDI_ENGINE_BASIC_Memory
    case Glyph::Memory:
        c.rounded(2, 5, 22, 17, 3);
        for (int x : {6, 10, 14, 18}) {
            c.line(x, 9, x, 13);
            c.line(x, 17, x, 20);
        }
        break;
#endif
#if GDI_ENGINE_BASIC_Graphics
    case Glyph::Graphics:
        technical_geometry::gpu(c);
        break;
#endif
#if GDI_ENGINE_BASIC_Report
    case Glyph::Report:
        file_outline(c);
        c.line(8, 11, 17, 11);
        c.line(8, 15, 17, 15);
        if (c.size_pixels() > 20)
            c.line(8, 19, 14, 19);
        break;
#endif
#if GDI_ENGINE_BASIC_Refresh
    case Glyph::Refresh:
        action_geometry::action_glyph<action_geometry::ActionIcon::Refresh>(c);
        break;
#endif
#if GDI_ENGINE_BASIC_Save
    case Glyph::Save:
        action_geometry::action_glyph<action_geometry::ActionIcon::Save>(c);
        break;
#endif
#if GDI_ENGINE_BASIC_Search
    case Glyph::Search:
        c.circle(10, 10, 7);
        c.line(15, 15, 21, 21);
        break;
#endif
#if GDI_ENGINE_BASIC_Filter
    case Glyph::Filter:
        c.path({{3, 4}, {21, 4}, {14, 13}, {14, 21}, {10, 18}, {10, 13}, {3, 4}});
        break;
#endif
#if GDI_ENGINE_BASIC_Copy
    case Glyph::Copy:
        technical_geometry::copy(c);
        break;
#endif
#if GDI_ENGINE_BASIC_Paste
    case Glyph::Paste:
        technical_geometry::paste(c);
        break;
#endif
#if GDI_ENGINE_BASIC_Add
    case Glyph::Add:
        c.line(12, 4, 12, 20);
        c.line(4, 12, 20, 12);
        break;
#endif
#if GDI_ENGINE_BASIC_Remove
    case Glyph::Remove:
        c.line(4, 12, 20, 12);
        break;
#endif
#if GDI_ENGINE_BASIC_Delete
    case Glyph::Delete:
        action_geometry::action_glyph<action_geometry::ActionIcon::Trash>(c);
        break;
#endif
#if GDI_ENGINE_BASIC_Edit
    case Glyph::Edit:
        c.path({{3, 21}, {5, 14}, {16, 3}, {21, 8}, {10, 19}, {3, 21}});
        c.line(13, 6, 18, 11);
        break;
#endif
#if GDI_ENGINE_BASIC_Folder
    case Glyph::Folder:
        c.path({{2, 5}, {9, 5}, {12, 8}, {22, 8}, {22, 20}, {2, 20}, {2, 5}});
        break;
#endif
#if GDI_ENGINE_BASIC_FolderOpen
    case Glyph::FolderOpen:
        c.path({{2, 20}, {2, 5}, {9, 5}, {12, 8}, {20, 8}, {20, 11}});
        c.path({{2, 20}, {6, 11}, {22, 11}, {18, 20}, {2, 20}});
        break;
#endif
#if GDI_ENGINE_BASIC_File
    case Glyph::File:
        file_outline(c);
        break;
#endif
#if GDI_ENGINE_BASIC_FileAdd
    case Glyph::FileAdd:
        file_outline(c);
        c.line(9, 14, 16, 14);
        c.line(12, 10, 12, 18);
        break;
#endif
#if GDI_ENGINE_BASIC_Wifi
    case Glyph::Wifi:
        wifi_outline(c);
        break;
#endif
#if GDI_ENGINE_BASIC_Bluetooth
    case Glyph::Bluetooth:
        technical_geometry::bluetooth(c);
        break;
#endif
#if GDI_ENGINE_BASIC_Ethernet
    case Glyph::Ethernet:
        ethernet_outline(c);
        break;
#endif
#if GDI_ENGINE_BASIC_Usb
    case Glyph::Usb:
        technical_geometry::usb(c);
        break;
#endif
#if GDI_ENGINE_BASIC_Drive
    case Glyph::Drive:
        c.rounded(3, 3, 21, 21, 3);
        c.circle(12, 10, 4);
        c.line(12, 10, 17, 15);
        if (c.size_pixels() > 20)
            c.filled_circle(17, 18, 1);
        break;
#endif
#if GDI_ENGINE_BASIC_Mouse
    case Glyph::Mouse:
        c.rounded(6, 2, 18, 22, 10);
        c.line(12, 2, 12, 10);
        c.line(6, 10, 18, 10);
        break;
#endif
#if GDI_ENGINE_BASIC_BarChart
    case Glyph::BarChart:
        c.path({{3, 3}, {3, 21}, {22, 21}});
        c.line(8, 17, 8, 13);
        c.line(13, 17, 13, 9);
        c.line(18, 17, 18, 5);
        break;
#endif
#if GDI_ENGINE_BASIC_HistoryChart
    case Glyph::HistoryChart:
        c.path({{3, 3}, {3, 21}, {22, 21}});
        c.path({{4, 15}, {7, 10}, {11, 17}, {15, 7}, {18, 11}, {22, 4}});
        break;
#endif
#if GDI_ENGINE_BASIC_CurveEditor
    case Glyph::CurveEditor:
        c.path({{3, 3}, {3, 21}, {22, 21}});
        c.path({{4, 17}, {10, 14}, {15, 6}, {22, 6}});
        for (auto p : {POINT{4, 17}, POINT{10, 14}, POINT{15, 6}, POINT{22, 6}})
            c.filled_circle(p.x, p.y, 1);
        break;
#endif
#if GDI_ENGINE_BASIC_Activity
    case Glyph::Activity:
        c.path({{2, 12}, {7, 12}, {10, 4}, {14, 20}, {17, 12}, {22, 12}});
        break;
#endif
#if GDI_ENGINE_BASIC_Temperature
    case Glyph::Temperature:
        technical_geometry::temperature(c);
        break;
#endif
#if GDI_ENGINE_BASIC_Warning
    case Glyph::Warning:
        c.path({{12, 3}, {22, 21}, {2, 21}, {12, 3}});
        c.line(12, 8, 12, 14);
        c.filled_circle(12, 17, 1);
        break;
#endif
#if GDI_ENGINE_BASIC_Error
    case Glyph::Error:
        c.circle(12, 12, 10);
        c.line(8, 8, 16, 16);
        c.line(16, 8, 8, 16);
        break;
#endif
#if GDI_ENGINE_BASIC_Success
    case Glyph::Success:
        c.circle(12, 12, 10);
        c.path({{6, 12}, {10, 16}, {18, 7}});
        break;
#endif
#if GDI_ENGINE_BASIC_Pause
    case Glyph::Pause:
        c.line(9, 5, 9, 19);
        c.line(15, 5, 15, 19);
        break;
#endif
#if GDI_ENGINE_BASIC_Lock
    case Glyph::Lock:
        technical_geometry::lock(c, true);
        break;
#endif
#if GDI_ENGINE_BASIC_Unlock
    case Glyph::Unlock:
        technical_geometry::lock(c, false);
        break;
#endif
#if GDI_ENGINE_BASIC_Terminal
    case Glyph::Terminal:
        technical_geometry::terminal(c);
        break;
#endif
#if GDI_ENGINE_BASIC_Tree
    case Glyph::Tree:
        c.path({{4, 3}, {4, 19}, {9, 19}});
        c.line(4, 10, 9, 10);
        c.rounded(9, 7, 21, 12, 2);
        c.rounded(9, 16, 21, 21, 2);
        break;
#endif
#if GDI_ENGINE_BASIC_Crosshair
    case Glyph::Crosshair:
        c.circle(12, 12, 7);
        c.line(2, 12, 8, 12);
        c.line(16, 12, 22, 12);
        c.line(12, 2, 12, 8);
        c.line(12, 16, 12, 22);
        break;
#endif
#if GDI_ENGINE_BASIC_LiftOff
    case Glyph::LiftOff:
        c.line(3, 21, 21, 21);
        c.line(12, 3, 12, 17);
        c.path({{8, 7}, {12, 3}, {16, 7}});
        c.path({{8, 13}, {12, 17}, {16, 13}});
        break;
#endif
#if GDI_ENGINE_BASIC_Radio
    case Glyph::Radio:
        c.filled_circle(12, 12, 2);
        c.curve(7, 7, {{4, 10}, {4, 14}, {7, 17}});
        c.curve(17, 7, {{20, 10}, {20, 14}, {17, 17}});
        c.curve(4, 3, {{1, 8}, {1, 16}, {4, 21}});
        c.curve(20, 3, {{23, 8}, {23, 16}, {20, 21}});
        break;
#endif
#if GDI_ENGINE_BASIC_Layers
    case Glyph::Layers:
        c.path({{2, 8}, {12, 3}, {22, 8}, {12, 13}, {2, 8}});
        c.path({{2, 12}, {12, 17}, {22, 12}});
        c.path({{2, 16}, {12, 21}, {22, 16}});
        break;
#endif
#if GDI_ENGINE_BASIC_Palette
    case Glyph::Palette:
        c.curve(12, 3,
                {{2, 3},
                 {0, 16},
                 {8, 21},
                 {14, 24},
                 {18, 18},
                 {14, 15},
                 {9, 12},
                 {22, 15},
                 {22, 9},
                 {22, 5},
                 {17, 3},
                 {12, 3}});
        for (auto a : {POINT{7, 9}, POINT{11, 6}, POINT{16, 7}})
            c.filled_circle(a.x, a.y, 1);
        break;
#endif
#if GDI_ENGINE_BASIC_Eraser
    case Glyph::Eraser:
        c.path({{3, 15}, {13, 4}, {21, 11}, {11, 22}, {8, 22}, {3, 17}, {3, 15}});
        c.line(8, 9, 16, 16);
        c.line(11, 22, 22, 22);
        break;
#endif
#if GDI_ENGINE_BASIC_Undo
    case Glyph::Undo:
        c.path({{9, 4}, {3, 10}, {9, 16}});
        c.line(3, 10, 14, 10);
        c.curve(14, 10, {{22, 10}, {22, 20}, {14, 20}});
        break;
#endif
#if GDI_ENGINE_BASIC_Redo
    case Glyph::Redo:
        c.path({{15, 4}, {21, 10}, {15, 16}});
        c.line(21, 10, 10, 10);
        c.curve(10, 10, {{2, 10}, {2, 20}, {10, 20}});
        break;
#endif
#if GDI_ENGINE_BASIC_Film
    case Glyph::Film:
        c.rounded(3, 3, 21, 21, 2);
        c.line(7, 3, 7, 21);
        c.line(17, 3, 17, 21);
        for (int y : {8, 16}) {
            c.line(3, y, 7, y);
            c.line(17, y, 21, y);
        }
        break;
#endif
#if GDI_ENGINE_BASIC_Record
    case Glyph::Record:
        c.circle(12, 12, 9);
        c.filled_circle(12, 12, 4);
        break;
#endif
#if GDI_ENGINE_BASIC_Play
    case Glyph::Play:
        c.path({{7, 3}, {21, 12}, {7, 21}, {7, 3}});
        break;
#endif
#if GDI_ENGINE_BASIC_Power
    case Glyph::Power:
        c.line(12, 2, 12, 12);
        c.curve(7, 5, {{-1, 10}, {3, 22}, {12, 22}, {21, 22}, {25, 10}, {17, 5}});
        break;
#endif
#if GDI_ENGINE_BASIC_ChevronLeft
    case Glyph::ChevronLeft:
        c.path({{15, 4}, {7, 12}, {15, 20}});
        break;
#endif
#if GDI_ENGINE_BASIC_ChevronRight
    case Glyph::ChevronRight:
        c.path({{9, 4}, {17, 12}, {9, 20}});
        break;
#endif
#if GDI_ENGINE_BASIC_ArrowUp
    case Glyph::ArrowUp:
        c.line(12, 21, 12, 3);
        c.path({{5, 10}, {12, 3}, {19, 10}});
        break;
#endif
#if GDI_ENGINE_BASIC_ArrowDown
    case Glyph::ArrowDown:
        c.line(12, 3, 12, 21);
        c.path({{5, 14}, {12, 21}, {19, 14}});
        break;
#endif
#if GDI_ENGINE_BASIC_Volume
    case Glyph::Volume:
        speaker_outline(c);
        c.curve(16, 8, {{19, 10}, {19, 14}, {16, 16}});
        c.curve(19, 4, {{24, 8}, {24, 16}, {19, 20}});
        break;
#endif
#if GDI_ENGINE_BASIC_VolumeMute
    case Glyph::VolumeMute:
        speaker_outline(c);
        c.line(15, 9, 21, 15);
        c.line(15, 15, 21, 9);
        break;
#endif
#if GDI_ENGINE_BASIC_Microphone
    case Glyph::Microphone:
        microphone_outline(c);
        break;
#endif
#if GDI_ENGINE_BASIC_MicrophoneMute
    case Glyph::MicrophoneMute:
        microphone_outline(c);
        c.line(3, 3, 21, 21);
        break;
#endif
#if GDI_ENGINE_BASIC_PreviousTrack
    case Glyph::PreviousTrack:
        c.line(4, 4, 4, 20);
        c.path({{20, 4}, {7, 12}, {20, 20}, {20, 4}});
        break;
#endif
#if GDI_ENGINE_BASIC_NextTrack
    case Glyph::NextTrack:
        c.line(20, 4, 20, 20);
        c.path({{4, 4}, {17, 12}, {4, 20}, {4, 4}});
        break;
#endif
#if GDI_ENGINE_BASIC_Image
    case Glyph::Image:
        c.rounded(2, 3, 22, 21, 3);
        c.circle(8, 8, 2);
        c.path({{3, 18}, {9, 12}, {13, 16}, {17, 10}, {21, 15}});
        break;
#endif
#if GDI_ENGINE_BASIC_Gamepad
    case Glyph::Gamepad:
        c.curve(6, 6, {{2, 6}, {1, 12}, {2, 17}, {3, 21}, {6, 19}, {9, 15}});
        c.line(9, 15, 15, 15);
        c.curve(15, 15, {{18, 19}, {21, 21}, {22, 17}, {23, 12}, {22, 6}, {18, 6}});
        c.line(18, 6, 6, 6);
        c.line(5, 11, 11, 11);
        c.line(8, 8, 8, 14);
        c.filled_circle(17, 10, 1);
        c.filled_circle(19, 13, 1);
        break;
#endif
#if GDI_ENGINE_BASIC_RotateRight
    case Glyph::RotateRight:
        c.curve(20, 9, {{17, 1}, {5, 1}, {3, 10}, {1, 18}, {12, 24}, {19, 17}});
        c.path({{20, 3}, {20, 9}, {14, 9}});
        break;
#endif
#if GDI_ENGINE_BASIC_FlipHorizontal
    case Glyph::FlipHorizontal:
        c.path({{3, 5}, {9, 12}, {3, 19}, {3, 5}});
        c.path({{21, 5}, {15, 12}, {21, 19}, {21, 5}});
        for (int y : {3, 9, 15, 21})
            c.line(12, y, 12, y + 1);
        break;
#endif
#if GDI_ENGINE_BASIC_FlipVertical
    case Glyph::FlipVertical:
        c.path({{5, 3}, {12, 9}, {19, 3}, {5, 3}});
        c.path({{5, 21}, {12, 15}, {19, 21}, {5, 21}});
        for (int x : {3, 9, 15, 21})
            c.line(x, 12, x + 1, 12);
        break;
#endif
#if GDI_ENGINE_BASIC_Crop
    case Glyph::Crop:
        c.path({{6, 2}, {6, 18}, {22, 18}});
        c.path({{2, 6}, {18, 6}, {18, 22}});
        break;
#endif
#if GDI_ENGINE_BASIC_SSD
    case Glyph::SSD:
        c.rounded(3, 3, 21, 21, 3);
        c.rounded(7, 6, 17, 13, 2);
        c.line(7, 17, 17, 17);
        for (int x : {8, 12, 16})
            c.line(x, 19, x, 21);
        break;
#endif
#if GDI_ENGINE_BASIC_Server
    case Glyph::Server:
        for (int y : {3, 13}) {
            c.rounded(3, y, 21, y + 8, 2);
            c.filled_circle(7, y + 4, 1);
            c.line(11, y + 4, 18, y + 4);
        }
        break;
#endif
#if GDI_ENGINE_BASIC_Printer
    case Glyph::Printer:
        c.path({{7, 8}, {7, 3}, {17, 3}, {17, 8}});
        c.rounded(3, 8, 21, 18, 3);
        c.path({{7, 15}, {17, 15}, {17, 22}, {7, 22}, {7, 15}});
        c.filled_circle(17, 11, 1);
        break;
#endif
#if GDI_ENGINE_BASIC_Headphones
    case Glyph::Headphones:
        c.curve(3, 13, {{3, 0}, {21, 0}, {21, 13}});
        c.rounded(3, 12, 8, 21, 3);
        c.rounded(16, 12, 21, 21, 3);
        break;
#endif
#if GDI_ENGINE_BASIC_Camera
    case Glyph::Camera:
        camera_outline(c);
        break;
#endif
#if GDI_ENGINE_BASIC_Webcam
    case Glyph::Webcam:
        c.circle(12, 10, 8);
        c.circle(12, 10, 3);
        c.line(12, 18, 12, 21);
        c.line(6, 21, 18, 21);
        break;
#endif
#if GDI_ENGINE_BASIC_Smartphone
    case Glyph::Smartphone:
        c.rounded(6, 2, 18, 22, 3);
        c.line(9, 5, 15, 5);
        c.line(10, 19, 14, 19);
        break;
#endif
#if GDI_ENGINE_BASIC_MemoryCard
    case Glyph::MemoryCard:
        c.path({{5, 2}, {15, 2}, {20, 7}, {20, 22}, {5, 22}, {5, 2}});
        for (int x : {8, 11, 14})
            c.line(x, 4, x, 9);
        break;
#endif
#if GDI_ENGINE_BASIC_Shield
    case Glyph::Shield:
        shield_outline(c);
        break;
#endif
#if GDI_ENGINE_BASIC_ShieldCheck
    case Glyph::ShieldCheck:
        shield_outline(c);
        c.path({{8, 12}, {11, 15}, {16, 9}});
        break;
#endif
#if GDI_ENGINE_BASIC_ShieldAlert
    case Glyph::ShieldAlert:
        shield_outline(c);
        c.line(12, 7, 12, 12);
        c.filled_circle(12, 16, 1);
        break;
#endif
#if GDI_ENGINE_BASIC_Package
    case Glyph::Package:
        package_outline(c);
        break;
#endif
#if GDI_ENGINE_BASIC_PackageCheck
    case Glyph::PackageCheck:
        package_outline(c);
        c.path({{14, 16}, {16, 18}, {20, 13}});
        break;
#endif
#if GDI_ENGINE_BASIC_User
    case Glyph::User:
        user_outline(c);
        break;
#endif
#if GDI_ENGINE_BASIC_Users
    case Glyph::Users:
        user_outline(c);
        c.curve(16, 4, {{22, 3}, {23, 10}, {18, 12}});
        c.curve(18, 14, {{22, 15}, {22, 18}, {22, 20}});
        break;
#endif
#if GDI_ENGINE_BASIC_Wrench
    case Glyph::Wrench:
        c.path({{14, 3},
                {11, 6},
                {15, 10},
                {19, 6},
                {21, 8},
                {20, 13},
                {16, 15},
                {13, 14},
                {6, 21},
                {3, 18},
                {10, 11},
                {9, 7},
                {14, 3}});
        break;
#endif
#if GDI_ENGINE_BASIC_Brush
    case Glyph::Brush:
        c.path({{10, 12}, {18, 3}, {21, 6}, {13, 15}, {10, 12}});
        c.curve(10, 12, {{4, 12}, {7, 19}, {2, 21}, {10, 23}, {14, 18}, {13, 15}});
        break;
#endif
#if GDI_ENGINE_BASIC_Eyedropper
    case Glyph::Eyedropper:
        c.path({{3, 21}, {4, 15}, {15, 4}, {20, 9}, {9, 20}, {3, 21}});
        c.line(11, 4, 20, 13);
        break;
#endif
#if GDI_ENGINE_BASIC_Fill
    case Glyph::Fill:
        c.path({{3, 12}, {11, 4}, {20, 13}, {12, 21}, {3, 12}});
        c.line(7, 2, 14, 9);
        c.line(3, 12, 18, 12);
        c.curve(21, 15, {{18, 19}, {19, 22}, {21, 22}});
        c.curve(21, 22, {{23, 22}, {24, 19}, {21, 15}});
        break;
#endif
#if GDI_ENGINE_BASIC_Rectangle
    case Glyph::Rectangle:
        c.path({{3, 5}, {21, 5}, {21, 19}, {3, 19}, {3, 5}});
        break;
#endif
#if GDI_ENGINE_BASIC_Ellipse
    case Glyph::Ellipse:
        c.curve(2, 12, {{2, 2}, {22, 2}, {22, 12}, {22, 22}, {2, 22}, {2, 12}});
        break;
#endif
#if GDI_ENGINE_BASIC_Text
    case Glyph::Text:
        c.line(4, 4, 20, 4);
        c.line(12, 4, 12, 21);
        c.line(8, 21, 16, 21);
        c.line(4, 4, 4, 7);
        c.line(20, 4, 20, 7);
        break;
#endif
#if GDI_ENGINE_BASIC_Move
    case Glyph::Move:
        c.line(12, 2, 12, 22);
        c.line(2, 12, 22, 12);
        c.path({{8, 6}, {12, 2}, {16, 6}});
        c.path({{8, 18}, {12, 22}, {16, 18}});
        c.path({{6, 8}, {2, 12}, {6, 16}});
        c.path({{18, 8}, {22, 12}, {18, 16}});
        break;
#endif
#if GDI_ENGINE_BASIC_Selection
    case Glyph::Selection:
        for (int x : {3, 9, 15}) {
            c.line(x, 3, x + 4, 3);
            c.line(x, 21, x + 4, 21);
        }
        for (int y : {3, 9, 15}) {
            c.line(3, y, 3, y + 4);
            c.line(21, y, 21, y + 4);
        }
        c.line(19, 3, 21, 3);
        c.line(21, 19, 21, 21);
        c.line(19, 21, 21, 21);
        break;
#endif
#if GDI_ENGINE_BASIC_Home
    case Glyph::Home:
        c.path({{2, 11}, {12, 3}, {22, 11}});
        c.path({{5, 10}, {5, 21}, {10, 21}, {10, 15}, {14, 15}, {14, 21}, {19, 21}, {19, 10}});
        break;
#endif
#if GDI_ENGINE_BASIC_Menu
    case Glyph::Menu:
        for (int y : {5, 12, 19})
            c.line(3, y, 21, y);
        break;
#endif
#if GDI_ENGINE_BASIC_More
    case Glyph::More:
        for (int x : {5, 12, 19})
            c.filled_circle(x, 12, 2);
        break;
#endif
#if GDI_ENGINE_BASIC_Grid
    case Glyph::Grid:
        for (int x : {3, 13})
            for (int y : {3, 13})
                c.rounded(x, y, x + 8, y + 8, 1);
        break;
#endif
#if GDI_ENGINE_BASIC_List
    case Glyph::List:
        for (int y : {5, 12, 19}) {
            c.filled_circle(4, y, 1);
            c.line(8, y, 21, y);
        }
        break;
#endif
#if GDI_ENGINE_BASIC_Maximize
    case Glyph::Maximize:
        c.path({{3, 10}, {3, 3}, {10, 3}});
        c.path({{14, 3}, {21, 3}, {21, 10}});
        c.path({{21, 14}, {21, 21}, {14, 21}});
        c.path({{10, 21}, {3, 21}, {3, 14}});
        break;
#endif
#if GDI_ENGINE_BASIC_Minimize
    case Glyph::Minimize:
        c.path({{3, 10}, {10, 10}, {10, 3}});
        c.path({{14, 3}, {14, 10}, {21, 10}});
        c.path({{21, 14}, {14, 14}, {14, 21}});
        c.path({{10, 21}, {10, 14}, {3, 14}});
        break;
#endif
#if GDI_ENGINE_BASIC_ExternalLink
    case Glyph::ExternalLink:
        c.path({{11, 5}, {3, 5}, {3, 21}, {19, 21}, {19, 13}});
        c.path({{14, 3}, {21, 3}, {21, 10}});
        c.line(21, 3, 10, 14);
        break;
#endif
#if GDI_ENGINE_BASIC_GitBranch
    case Glyph::GitBranch:
        c.circle(6, 5, 3);
        c.circle(6, 19, 3);
        c.circle(18, 5, 3);
        c.line(6, 8, 6, 16);
        c.curve(18, 8, {{18, 14}, {6, 10}, {6, 16}});
        break;
#endif
#if GDI_ENGINE_BASIC_GitCommit
    case Glyph::GitCommit:
        c.circle(12, 12, 5);
        c.line(2, 12, 7, 12);
        c.line(17, 12, 22, 12);
        break;
#endif
#if GDI_ENGINE_BASIC_GitMerge
    case Glyph::GitMerge:
        c.circle(6, 5, 3);
        c.circle(6, 19, 3);
        c.circle(18, 19, 3);
        c.line(6, 8, 6, 16);
        c.curve(6, 8, {{6, 14}, {18, 10}, {18, 16}});
        break;
#endif
#if GDI_ENGINE_BASIC_PullRequest
    case Glyph::PullRequest:
        c.circle(6, 5, 3);
        c.circle(6, 19, 3);
        c.circle(18, 19, 3);
        c.line(6, 8, 6, 16);
        c.path({{15, 3}, {11, 7}, {15, 11}});
        c.curve(11, 7, {{19, 6}, {18, 10}, {18, 16}});
        break;
#endif
#if GDI_ENGINE_BASIC_Code
    case Glyph::Code:
        c.path({{7, 6}, {2, 12}, {7, 18}});
        c.path({{17, 6}, {22, 12}, {17, 18}});
        c.line(14, 3, 10, 21);
        break;
#endif
#if GDI_ENGINE_BASIC_Bug
    case Glyph::Bug:
        c.rounded(7, 7, 17, 21, 6);
        c.path({{9, 7}, {9, 4}, {6, 2}});
        c.path({{15, 7}, {15, 4}, {18, 2}});
        c.line(12, 10, 12, 21);
        for (int y : {10, 15, 19}) {
            c.line(3, y, 7, y);
            c.line(17, y, 21, y);
        }
        break;
#endif
#if GDI_ENGINE_BASIC_Tag
    case Glyph::Tag:
        c.path({{3, 3}, {12, 3}, {22, 13}, {13, 22}, {3, 12}, {3, 3}});
        c.circle(8, 8, 2);
        break;
#endif
#if GDI_ENGINE_BASIC_Archive
    case Glyph::Archive:
        c.rounded(4, 7, 20, 22, 2);
        c.rounded(3, 2, 21, 7, 2);
        c.line(9, 12, 15, 12);
        break;
#endif
#if GDI_ENGINE_BASIC_Humidity
    case Glyph::Humidity:
        c.curve(12, 2, {{7, 8}, {3, 12}, {4, 16}, {5, 24}, {19, 24}, {20, 16}, {21, 12}, {17, 8}, {12, 2}});
        c.curve(8, 15, {{8, 18}, {10, 19}, {12, 19}});
        break;
#endif
#if GDI_ENGINE_BASIC_Wind
    case Glyph::Wind:
        c.line(2, 7, 15, 7);
        c.curve(15, 7, {{20, 7}, {20, 1}, {16, 2}});
        c.line(2, 12, 20, 12);
        c.curve(20, 12, {{24, 12}, {23, 6}, {20, 7}});
        c.line(2, 17, 13, 17);
        c.curve(13, 17, {{18, 17}, {18, 23}, {14, 22}});
        break;
#endif
#if GDI_ENGINE_BASIC_Rain
    case Glyph::Rain:
        c.curve(5, 14, {{-1, 14}, {1, 5}, {7, 7}, {9, 0}, {18, 2}, {18, 8}, {25, 6}, {25, 15}, {19, 14}});
        c.line(5, 14, 19, 14);
        for (int x : {7, 12, 17})
            c.line(x, 17, x - 2, 22);
        break;
#endif
#if GDI_ENGINE_BASIC_Compass
    case Glyph::Compass:
        c.circle(12, 12, 10);
        c.path({{16, 7}, {14, 14}, {8, 17}, {10, 10}, {16, 7}});
        break;
#endif
#if GDI_ENGINE_BASIC_Gauge
    case Glyph::Gauge:
        c.curve(3, 18, {{-1, 5}, {9, 1}, {12, 3}, {19, 2}, {25, 10}, {21, 18}});
        c.line(3, 18, 21, 18);
        c.line(12, 15, 17, 8);
        c.filled_circle(12, 15, 1);
        c.line(5, 12, 7, 13);
        c.line(12, 5, 12, 7);
        break;
#endif
#if GDI_ENGINE_BASIC_Satellite
    case Glyph::Satellite:
        c.path({{10, 7}, {17, 14}, {14, 17}, {7, 10}, {10, 7}});
        c.path({{3, 3}, {8, 3}, {12, 7}, {7, 12}, {3, 8}, {3, 3}});
        c.path({{17, 12}, {21, 16}, {21, 21}, {16, 21}, {12, 17}});
        c.curve(3, 15, {{3, 19}, {5, 21}, {9, 21}});
        c.curve(3, 18, {{3, 21}, {4, 22}, {6, 22}});
        break;
#endif
#if GDI_ENGINE_BASIC_Database
    case Glyph::Database:
        c.curve(3, 6, {{3, 1}, {21, 1}, {21, 6}, {21, 11}, {3, 11}, {3, 6}});
        c.line(3, 6, 3, 18);
        c.line(21, 6, 21, 18);
        for (int y : {12, 18})
            c.curve(3, y, {{3, y + 5}, {21, y + 5}, {21, y}});
        break;
#endif
#if GDI_ENGINE_BASIC_Globe
    case Glyph::Globe:
        c.circle(12, 12, 10);
        c.curve(12, 2, {{5, 5}, {5, 19}, {12, 22}, {19, 19}, {19, 5}, {12, 2}});
        c.line(2, 12, 22, 12);
        break;
#endif
#if GDI_ENGINE_BASIC_WifiOff
    case Glyph::WifiOff:
        wifi_outline(c);
        c.line(3, 3, 21, 21);
        break;
#endif
#if GDI_ENGINE_BASIC_BluetoothOff
    case Glyph::BluetoothOff:
        technical_geometry::bluetooth(c);
        c.line(3, 3, 21, 21);
        break;
#endif
#if GDI_ENGINE_BASIC_Taskbar
    case Glyph::Taskbar:
        c.rounded(2, 4, 22, 20, 3);
        c.line(2, 15, 22, 15);
        for (int x : {8, 12, 16})
            c.line(x, 17, x, 18);
        break;
#endif
#if GDI_ENGINE_BASIC_TaskbarHide
    case Glyph::TaskbarHide:
        c.rounded(2, 4, 22, 20, 3);
        c.line(4, 16, 7, 16);
        c.line(17, 16, 20, 16);
        c.line(12, 7, 12, 16);
        c.path({{9, 13}, {12, 16}, {15, 13}});
        break;
#endif
#if GDI_ENGINE_BASIC_Airplane
    case Glyph::Airplane:
        c.path({{12, 2},
                {14, 5},
                {14, 10},
                {22, 15},
                {22, 18},
                {14, 15},
                {14, 19},
                {17, 21},
                {17, 22},
                {12, 21},
                {7, 22},
                {7, 21},
                {10, 19},
                {10, 15},
                {2, 18},
                {2, 15},
                {10, 10},
                {10, 5},
                {12, 2}});
        break;
#endif
#if GDI_ENGINE_BASIC_EthernetOff
    case Glyph::EthernetOff:
        ethernet_outline(c);
        c.line(3, 3, 21, 21);
        break;
#endif
#if GDI_ENGINE_BASIC_MonitorOff
    case Glyph::MonitorOff:
        monitor_outline(c);
        c.line(3, 3, 21, 21);
        break;
#endif
#if GDI_ENGINE_BASIC_DualMonitor
    case Glyph::DualMonitor:
        c.path({{7, 6}, {7, 3}, {22, 3}, {22, 14}, {19, 14}});
        c.rounded(2, 8, 18, 19, 3);
        c.line(10, 19, 10, 22);
        c.line(6, 22, 14, 22);
        break;
#endif
#if GDI_ENGINE_BASIC_Screenshot
    case Glyph::Screenshot:
        c.path({{8, 3}, {3, 3}, {3, 8}});
        c.path({{16, 3}, {21, 3}, {21, 8}});
        c.path({{21, 16}, {21, 21}, {16, 21}});
        c.path({{8, 21}, {3, 21}, {3, 16}});
        c.path({{6, 10}, {9, 10}, {10, 8}, {14, 8}, {15, 10}, {18, 10}, {18, 17}, {6, 17}, {6, 10}});
        c.circle(12, 13, 2);
        break;
#endif
#if GDI_ENGINE_BASIC_CameraOff
    case Glyph::CameraOff:
        camera_outline(c);
        c.line(3, 3, 21, 21);
        break;
#endif
#if GDI_ENGINE_BASIC_Bell
    case Glyph::Bell:
        bell_outline(c);
        break;
#endif
#if GDI_ENGINE_BASIC_BellOff
    case Glyph::BellOff:
        bell_outline(c);
        c.line(3, 3, 21, 21);
        break;
#endif
#if GDI_ENGINE_BASIC_Pin
    case Glyph::Pin:
        pin_outline(c);
        break;
#endif
#if GDI_ENGINE_BASIC_PinOff
    case Glyph::PinOff:
        pin_outline(c);
        c.line(3, 3, 21, 21);
        break;
#endif
#if GDI_ENGINE_BASIC_NightLight
    case Glyph::NightLight:
        c.curve(14, 3, {{5, 1}, {1, 9}, {4, 16}});
        c.curve(4, 16, {{8, 24}, {20, 22}, {21, 13}});
        c.curve(21, 13, {{14, 17}, {8, 10}, {14, 3}});
        c.line(19, 3, 19, 9);
        c.line(16, 6, 22, 6);
        break;
#endif
#if GDI_ENGINE_BASIC_Leaf
    case Glyph::Leaf:
        c.curve(5, 19, {{1, 8}, {8, 4}, {21, 3}});
        c.curve(21, 3, {{23, 16}, {15, 23}, {5, 19}});
        c.line(3, 22, 17, 8);
        c.line(10, 15, 8, 10);
        c.line(13, 12, 18, 12);
        break;
#endif
    default:
        break;
    }
}

bool blit_mask(HDC dc, int cx, int cy, int size, const std::uint8_t *coverage, COLORREF ink, COLORREF paper,
               DibSurface &surface, detail::CoveragePalette &colors) {
    if (!surface.ensure_capacity(dc, size) || !GdiFlush())
        return false;
    const auto rgb = [](COLORREF c) {
        return (std::uint32_t(GetRValue(c)) << 16) | (std::uint32_t(GetGValue(c)) << 8) | GetBValue(c);
    };
    const auto &palette = colors.get(rgb(ink), rgb(paper));
    detail::compose_coverage_rows(coverage, surface.bits(), size, size, surface.side(), palette);
    return BitBlt(dc, cx - size / 2, cy - size / 2, size, size, surface.dc(), 0, 0, SRCCOPY) != FALSE;
}
}

bool basic_glyph_available(Glyph glyph) noexcept {
    switch (glyph) {
#if GDI_ENGINE_BASIC_System
    case Glyph::System:
        return true;
#endif
#if GDI_ENGINE_BASIC_Memory
    case Glyph::Memory:
        return true;
#endif
#if GDI_ENGINE_BASIC_Graphics
    case Glyph::Graphics:
        return true;
#endif
#if GDI_ENGINE_BASIC_Report
    case Glyph::Report:
        return true;
#endif
#if GDI_ENGINE_BASIC_Refresh
    case Glyph::Refresh:
        return true;
#endif
#if GDI_ENGINE_BASIC_Save
    case Glyph::Save:
        return true;
#endif
#if GDI_ENGINE_BASIC_Search
    case Glyph::Search:
        return true;
#endif
#if GDI_ENGINE_BASIC_Filter
    case Glyph::Filter:
        return true;
#endif
#if GDI_ENGINE_BASIC_Copy
    case Glyph::Copy:
        return true;
#endif
#if GDI_ENGINE_BASIC_Paste
    case Glyph::Paste:
        return true;
#endif
#if GDI_ENGINE_BASIC_Add
    case Glyph::Add:
        return true;
#endif
#if GDI_ENGINE_BASIC_Remove
    case Glyph::Remove:
        return true;
#endif
#if GDI_ENGINE_BASIC_Delete
    case Glyph::Delete:
        return true;
#endif
#if GDI_ENGINE_BASIC_Edit
    case Glyph::Edit:
        return true;
#endif
#if GDI_ENGINE_BASIC_Folder
    case Glyph::Folder:
        return true;
#endif
#if GDI_ENGINE_BASIC_FolderOpen
    case Glyph::FolderOpen:
        return true;
#endif
#if GDI_ENGINE_BASIC_File
    case Glyph::File:
        return true;
#endif
#if GDI_ENGINE_BASIC_FileAdd
    case Glyph::FileAdd:
        return true;
#endif
#if GDI_ENGINE_BASIC_Wifi
    case Glyph::Wifi:
        return true;
#endif
#if GDI_ENGINE_BASIC_Bluetooth
    case Glyph::Bluetooth:
        return true;
#endif
#if GDI_ENGINE_BASIC_Ethernet
    case Glyph::Ethernet:
        return true;
#endif
#if GDI_ENGINE_BASIC_Usb
    case Glyph::Usb:
        return true;
#endif
#if GDI_ENGINE_BASIC_Drive
    case Glyph::Drive:
        return true;
#endif
#if GDI_ENGINE_BASIC_Mouse
    case Glyph::Mouse:
        return true;
#endif
#if GDI_ENGINE_BASIC_BarChart
    case Glyph::BarChart:
        return true;
#endif
#if GDI_ENGINE_BASIC_HistoryChart
    case Glyph::HistoryChart:
        return true;
#endif
#if GDI_ENGINE_BASIC_CurveEditor
    case Glyph::CurveEditor:
        return true;
#endif
#if GDI_ENGINE_BASIC_Activity
    case Glyph::Activity:
        return true;
#endif
#if GDI_ENGINE_BASIC_Temperature
    case Glyph::Temperature:
        return true;
#endif
#if GDI_ENGINE_BASIC_Warning
    case Glyph::Warning:
        return true;
#endif
#if GDI_ENGINE_BASIC_Error
    case Glyph::Error:
        return true;
#endif
#if GDI_ENGINE_BASIC_Success
    case Glyph::Success:
        return true;
#endif
#if GDI_ENGINE_BASIC_Pause
    case Glyph::Pause:
        return true;
#endif
#if GDI_ENGINE_BASIC_Lock
    case Glyph::Lock:
        return true;
#endif
#if GDI_ENGINE_BASIC_Unlock
    case Glyph::Unlock:
        return true;
#endif
#if GDI_ENGINE_BASIC_Terminal
    case Glyph::Terminal:
        return true;
#endif
#if GDI_ENGINE_BASIC_Tree
    case Glyph::Tree:
        return true;
#endif
#if GDI_ENGINE_BASIC_Crosshair
    case Glyph::Crosshair:
        return true;
#endif
#if GDI_ENGINE_BASIC_LiftOff
    case Glyph::LiftOff:
        return true;
#endif
#if GDI_ENGINE_BASIC_Radio
    case Glyph::Radio:
        return true;
#endif
#if GDI_ENGINE_BASIC_Layers
    case Glyph::Layers:
        return true;
#endif
#if GDI_ENGINE_BASIC_Palette
    case Glyph::Palette:
        return true;
#endif
#if GDI_ENGINE_BASIC_Eraser
    case Glyph::Eraser:
        return true;
#endif
#if GDI_ENGINE_BASIC_Undo
    case Glyph::Undo:
        return true;
#endif
#if GDI_ENGINE_BASIC_Redo
    case Glyph::Redo:
        return true;
#endif
#if GDI_ENGINE_BASIC_Film
    case Glyph::Film:
        return true;
#endif
#if GDI_ENGINE_BASIC_Record
    case Glyph::Record:
        return true;
#endif
#if GDI_ENGINE_BASIC_Play
    case Glyph::Play:
        return true;
#endif
#if GDI_ENGINE_BASIC_Power
    case Glyph::Power:
        return true;
#endif
#if GDI_ENGINE_BASIC_ChevronLeft
    case Glyph::ChevronLeft:
        return true;
#endif
#if GDI_ENGINE_BASIC_ChevronRight
    case Glyph::ChevronRight:
        return true;
#endif
#if GDI_ENGINE_BASIC_ArrowUp
    case Glyph::ArrowUp:
        return true;
#endif
#if GDI_ENGINE_BASIC_ArrowDown
    case Glyph::ArrowDown:
        return true;
#endif
#if GDI_ENGINE_BASIC_Volume
    case Glyph::Volume:
        return true;
#endif
#if GDI_ENGINE_BASIC_VolumeMute
    case Glyph::VolumeMute:
        return true;
#endif
#if GDI_ENGINE_BASIC_Microphone
    case Glyph::Microphone:
        return true;
#endif
#if GDI_ENGINE_BASIC_MicrophoneMute
    case Glyph::MicrophoneMute:
        return true;
#endif
#if GDI_ENGINE_BASIC_PreviousTrack
    case Glyph::PreviousTrack:
        return true;
#endif
#if GDI_ENGINE_BASIC_NextTrack
    case Glyph::NextTrack:
        return true;
#endif
#if GDI_ENGINE_BASIC_Image
    case Glyph::Image:
        return true;
#endif
#if GDI_ENGINE_BASIC_Gamepad
    case Glyph::Gamepad:
        return true;
#endif
#if GDI_ENGINE_BASIC_RotateRight
    case Glyph::RotateRight:
        return true;
#endif
#if GDI_ENGINE_BASIC_FlipHorizontal
    case Glyph::FlipHorizontal:
        return true;
#endif
#if GDI_ENGINE_BASIC_FlipVertical
    case Glyph::FlipVertical:
        return true;
#endif
#if GDI_ENGINE_BASIC_Crop
    case Glyph::Crop:
        return true;
#endif
#if GDI_ENGINE_BASIC_SSD
    case Glyph::SSD:
        return true;
#endif
#if GDI_ENGINE_BASIC_Server
    case Glyph::Server:
        return true;
#endif
#if GDI_ENGINE_BASIC_Printer
    case Glyph::Printer:
        return true;
#endif
#if GDI_ENGINE_BASIC_Headphones
    case Glyph::Headphones:
        return true;
#endif
#if GDI_ENGINE_BASIC_Camera
    case Glyph::Camera:
        return true;
#endif
#if GDI_ENGINE_BASIC_Webcam
    case Glyph::Webcam:
        return true;
#endif
#if GDI_ENGINE_BASIC_Smartphone
    case Glyph::Smartphone:
        return true;
#endif
#if GDI_ENGINE_BASIC_MemoryCard
    case Glyph::MemoryCard:
        return true;
#endif
#if GDI_ENGINE_BASIC_Shield
    case Glyph::Shield:
        return true;
#endif
#if GDI_ENGINE_BASIC_ShieldCheck
    case Glyph::ShieldCheck:
        return true;
#endif
#if GDI_ENGINE_BASIC_ShieldAlert
    case Glyph::ShieldAlert:
        return true;
#endif
#if GDI_ENGINE_BASIC_Package
    case Glyph::Package:
        return true;
#endif
#if GDI_ENGINE_BASIC_PackageCheck
    case Glyph::PackageCheck:
        return true;
#endif
#if GDI_ENGINE_BASIC_User
    case Glyph::User:
        return true;
#endif
#if GDI_ENGINE_BASIC_Users
    case Glyph::Users:
        return true;
#endif
#if GDI_ENGINE_BASIC_Wrench
    case Glyph::Wrench:
        return true;
#endif
#if GDI_ENGINE_BASIC_Brush
    case Glyph::Brush:
        return true;
#endif
#if GDI_ENGINE_BASIC_Eyedropper
    case Glyph::Eyedropper:
        return true;
#endif
#if GDI_ENGINE_BASIC_Fill
    case Glyph::Fill:
        return true;
#endif
#if GDI_ENGINE_BASIC_Rectangle
    case Glyph::Rectangle:
        return true;
#endif
#if GDI_ENGINE_BASIC_Ellipse
    case Glyph::Ellipse:
        return true;
#endif
#if GDI_ENGINE_BASIC_Text
    case Glyph::Text:
        return true;
#endif
#if GDI_ENGINE_BASIC_Move
    case Glyph::Move:
        return true;
#endif
#if GDI_ENGINE_BASIC_Selection
    case Glyph::Selection:
        return true;
#endif
#if GDI_ENGINE_BASIC_Home
    case Glyph::Home:
        return true;
#endif
#if GDI_ENGINE_BASIC_Menu
    case Glyph::Menu:
        return true;
#endif
#if GDI_ENGINE_BASIC_More
    case Glyph::More:
        return true;
#endif
#if GDI_ENGINE_BASIC_Grid
    case Glyph::Grid:
        return true;
#endif
#if GDI_ENGINE_BASIC_List
    case Glyph::List:
        return true;
#endif
#if GDI_ENGINE_BASIC_Maximize
    case Glyph::Maximize:
        return true;
#endif
#if GDI_ENGINE_BASIC_Minimize
    case Glyph::Minimize:
        return true;
#endif
#if GDI_ENGINE_BASIC_ExternalLink
    case Glyph::ExternalLink:
        return true;
#endif
#if GDI_ENGINE_BASIC_GitBranch
    case Glyph::GitBranch:
        return true;
#endif
#if GDI_ENGINE_BASIC_GitCommit
    case Glyph::GitCommit:
        return true;
#endif
#if GDI_ENGINE_BASIC_GitMerge
    case Glyph::GitMerge:
        return true;
#endif
#if GDI_ENGINE_BASIC_PullRequest
    case Glyph::PullRequest:
        return true;
#endif
#if GDI_ENGINE_BASIC_Code
    case Glyph::Code:
        return true;
#endif
#if GDI_ENGINE_BASIC_Bug
    case Glyph::Bug:
        return true;
#endif
#if GDI_ENGINE_BASIC_Tag
    case Glyph::Tag:
        return true;
#endif
#if GDI_ENGINE_BASIC_Archive
    case Glyph::Archive:
        return true;
#endif
#if GDI_ENGINE_BASIC_Humidity
    case Glyph::Humidity:
        return true;
#endif
#if GDI_ENGINE_BASIC_Wind
    case Glyph::Wind:
        return true;
#endif
#if GDI_ENGINE_BASIC_Rain
    case Glyph::Rain:
        return true;
#endif
#if GDI_ENGINE_BASIC_Compass
    case Glyph::Compass:
        return true;
#endif
#if GDI_ENGINE_BASIC_Gauge
    case Glyph::Gauge:
        return true;
#endif
#if GDI_ENGINE_BASIC_Satellite
    case Glyph::Satellite:
        return true;
#endif
#if GDI_ENGINE_BASIC_Database
    case Glyph::Database:
        return true;
#endif
#if GDI_ENGINE_BASIC_Globe
    case Glyph::Globe:
        return true;
#endif
#if GDI_ENGINE_BASIC_WifiOff
    case Glyph::WifiOff:
        return true;
#endif
#if GDI_ENGINE_BASIC_BluetoothOff
    case Glyph::BluetoothOff:
        return true;
#endif
#if GDI_ENGINE_BASIC_Taskbar
    case Glyph::Taskbar:
        return true;
#endif
#if GDI_ENGINE_BASIC_TaskbarHide
    case Glyph::TaskbarHide:
        return true;
#endif
#if GDI_ENGINE_BASIC_Airplane
    case Glyph::Airplane:
        return true;
#endif
#if GDI_ENGINE_BASIC_EthernetOff
    case Glyph::EthernetOff:
        return true;
#endif
#if GDI_ENGINE_BASIC_MonitorOff
    case Glyph::MonitorOff:
        return true;
#endif
#if GDI_ENGINE_BASIC_DualMonitor
    case Glyph::DualMonitor:
        return true;
#endif
#if GDI_ENGINE_BASIC_Screenshot
    case Glyph::Screenshot:
        return true;
#endif
#if GDI_ENGINE_BASIC_CameraOff
    case Glyph::CameraOff:
        return true;
#endif
#if GDI_ENGINE_BASIC_Bell
    case Glyph::Bell:
        return true;
#endif
#if GDI_ENGINE_BASIC_BellOff
    case Glyph::BellOff:
        return true;
#endif
#if GDI_ENGINE_BASIC_Pin
    case Glyph::Pin:
        return true;
#endif
#if GDI_ENGINE_BASIC_PinOff
    case Glyph::PinOff:
        return true;
#endif
#if GDI_ENGINE_BASIC_NightLight
    case Glyph::NightLight:
        return true;
#endif
#if GDI_ENGINE_BASIC_Leaf
    case Glyph::Leaf:
        return true;
#endif
    default:
        return false;
    }
}

const wchar_t *glyph_name(Glyph g) noexcept {
    switch (g) {
    case Glyph::System:
        return L"System";
    case Glyph::Memory:
        return L"Memory";
    case Glyph::Graphics:
        return L"Graphics";
    case Glyph::Report:
        return L"Report";
    case Glyph::Refresh:
        return L"Refresh";
    case Glyph::Save:
        return L"Save";
    case Glyph::Search:
        return L"Search";
    case Glyph::Filter:
        return L"Filter";
    case Glyph::Copy:
        return L"Copy";
    case Glyph::Paste:
        return L"Paste";
    case Glyph::Add:
        return L"Add";
    case Glyph::Remove:
        return L"Remove";
    case Glyph::Delete:
        return L"Delete";
    case Glyph::Edit:
        return L"Edit";
    case Glyph::Folder:
        return L"Folder";
    case Glyph::FolderOpen:
        return L"FolderOpen";
    case Glyph::File:
        return L"File";
    case Glyph::FileAdd:
        return L"FileAdd";
    case Glyph::Wifi:
        return L"Wifi";
    case Glyph::Bluetooth:
        return L"Bluetooth";
    case Glyph::Ethernet:
        return L"Ethernet";
    case Glyph::Usb:
        return L"Usb";
    case Glyph::Drive:
        return L"Drive";
    case Glyph::Mouse:
        return L"Mouse";
    case Glyph::BarChart:
        return L"BarChart";
    case Glyph::HistoryChart:
        return L"HistoryChart";
    case Glyph::CurveEditor:
        return L"CurveEditor";
    case Glyph::Activity:
        return L"Activity";
    case Glyph::Temperature:
        return L"Temperature";
    case Glyph::Warning:
        return L"Warning";
    case Glyph::Error:
        return L"Error";
    case Glyph::Success:
        return L"Success";
    case Glyph::Pause:
        return L"Pause";
    case Glyph::Lock:
        return L"Lock";
    case Glyph::Unlock:
        return L"Unlock";
    case Glyph::Terminal:
        return L"Terminal";
    case Glyph::Tree:
        return L"Tree";
    case Glyph::Crosshair:
        return L"Crosshair";
    case Glyph::LiftOff:
        return L"LiftOff";
    case Glyph::Radio:
        return L"Radio";
    case Glyph::Layers:
        return L"Layers";
    case Glyph::Palette:
        return L"Palette";
    case Glyph::Eraser:
        return L"Eraser";
    case Glyph::Undo:
        return L"Undo";
    case Glyph::Redo:
        return L"Redo";
    case Glyph::Film:
        return L"Film";
    case Glyph::Record:
        return L"Record";
    case Glyph::Play:
        return L"Play";
    case Glyph::Power:
        return L"Power";
    case Glyph::ChevronLeft:
        return L"ChevronLeft";
    case Glyph::ChevronRight:
        return L"ChevronRight";
    case Glyph::ArrowUp:
        return L"ArrowUp";
    case Glyph::ArrowDown:
        return L"ArrowDown";
    case Glyph::Volume:
        return L"Volume";
    case Glyph::VolumeMute:
        return L"VolumeMute";
    case Glyph::Microphone:
        return L"Microphone";
    case Glyph::MicrophoneMute:
        return L"MicrophoneMute";
    case Glyph::PreviousTrack:
        return L"PreviousTrack";
    case Glyph::NextTrack:
        return L"NextTrack";
    case Glyph::Image:
        return L"Image";
    case Glyph::Gamepad:
        return L"Gamepad";
    case Glyph::RotateRight:
        return L"RotateRight";
    case Glyph::FlipHorizontal:
        return L"FlipHorizontal";
    case Glyph::FlipVertical:
        return L"FlipVertical";
    case Glyph::Crop:
        return L"Crop";
    case Glyph::SSD:
        return L"SSD";
    case Glyph::Server:
        return L"Server";
    case Glyph::Printer:
        return L"Printer";
    case Glyph::Headphones:
        return L"Headphones";
    case Glyph::Camera:
        return L"Camera";
    case Glyph::Webcam:
        return L"Webcam";
    case Glyph::Smartphone:
        return L"Smartphone";
    case Glyph::MemoryCard:
        return L"MemoryCard";
    case Glyph::Shield:
        return L"Shield";
    case Glyph::ShieldCheck:
        return L"ShieldCheck";
    case Glyph::ShieldAlert:
        return L"ShieldAlert";
    case Glyph::Package:
        return L"Package";
    case Glyph::PackageCheck:
        return L"PackageCheck";
    case Glyph::User:
        return L"User";
    case Glyph::Users:
        return L"Users";
    case Glyph::Wrench:
        return L"Wrench";
    case Glyph::Brush:
        return L"Brush";
    case Glyph::Eyedropper:
        return L"Eyedropper";
    case Glyph::Fill:
        return L"Fill";
    case Glyph::Rectangle:
        return L"Rectangle";
    case Glyph::Ellipse:
        return L"Ellipse";
    case Glyph::Text:
        return L"Text";
    case Glyph::Move:
        return L"Move";
    case Glyph::Selection:
        return L"Selection";
    case Glyph::Home:
        return L"Home";
    case Glyph::Menu:
        return L"Menu";
    case Glyph::More:
        return L"More";
    case Glyph::Grid:
        return L"Grid";
    case Glyph::List:
        return L"List";
    case Glyph::Maximize:
        return L"Maximize";
    case Glyph::Minimize:
        return L"Minimize";
    case Glyph::ExternalLink:
        return L"ExternalLink";
    case Glyph::GitBranch:
        return L"GitBranch";
    case Glyph::GitCommit:
        return L"GitCommit";
    case Glyph::GitMerge:
        return L"GitMerge";
    case Glyph::PullRequest:
        return L"PullRequest";
    case Glyph::Code:
        return L"Code";
    case Glyph::Bug:
        return L"Bug";
    case Glyph::Tag:
        return L"Tag";
    case Glyph::Archive:
        return L"Archive";
    case Glyph::Humidity:
        return L"Humidity";
    case Glyph::Wind:
        return L"Wind";
    case Glyph::Rain:
        return L"Rain";
    case Glyph::Compass:
        return L"Compass";
    case Glyph::Gauge:
        return L"Gauge";
    case Glyph::Satellite:
        return L"Satellite";
    case Glyph::Database:
        return L"Database";
    case Glyph::Globe:
        return L"Globe";
    case Glyph::WifiOff:
        return L"WifiOff";
    case Glyph::BluetoothOff:
        return L"BluetoothOff";
    case Glyph::Taskbar:
        return L"Taskbar";
    case Glyph::TaskbarHide:
        return L"TaskbarHide";
    case Glyph::Airplane:
        return L"Airplane";
    case Glyph::EthernetOff:
        return L"EthernetOff";
    case Glyph::MonitorOff:
        return L"MonitorOff";
    case Glyph::DualMonitor:
        return L"DualMonitor";
    case Glyph::Screenshot:
        return L"Screenshot";
    case Glyph::CameraOff:
        return L"CameraOff";
    case Glyph::Bell:
        return L"Bell";
    case Glyph::BellOff:
        return L"BellOff";
    case Glyph::Pin:
        return L"Pin";
    case Glyph::PinOff:
        return L"PinOff";
    case Glyph::NightLight:
        return L"NightLight";
    case Glyph::Leaf:
        return L"Leaf";
    default:
        return L"";
    }
}

GlyphCategory glyph_category(Glyph g) noexcept {
    switch (g) {
    case Glyph::System:
        return GlyphCategory::Peripherals;
    case Glyph::Memory:
        return GlyphCategory::Hardware;
    case Glyph::Graphics:
        return GlyphCategory::Hardware;
    case Glyph::Report:
        return GlyphCategory::Navigation;
    case Glyph::Refresh:
        return GlyphCategory::Actions;
    case Glyph::Save:
        return GlyphCategory::Actions;
    case Glyph::Search:
        return GlyphCategory::Actions;
    case Glyph::Filter:
        return GlyphCategory::Actions;
    case Glyph::Copy:
        return GlyphCategory::Actions;
    case Glyph::Paste:
        return GlyphCategory::Actions;
    case Glyph::Add:
        return GlyphCategory::Actions;
    case Glyph::Remove:
        return GlyphCategory::Actions;
    case Glyph::Delete:
        return GlyphCategory::Actions;
    case Glyph::Edit:
        return GlyphCategory::Actions;
    case Glyph::Folder:
        return GlyphCategory::Navigation;
    case Glyph::FolderOpen:
        return GlyphCategory::Navigation;
    case Glyph::File:
        return GlyphCategory::Navigation;
    case Glyph::FileAdd:
        return GlyphCategory::Navigation;
    case Glyph::Wifi:
        return GlyphCategory::Connectivity;
    case Glyph::Bluetooth:
        return GlyphCategory::Connectivity;
    case Glyph::Ethernet:
        return GlyphCategory::Connectivity;
    case Glyph::Usb:
        return GlyphCategory::Connectivity;
    case Glyph::Drive:
        return GlyphCategory::Hardware;
    case Glyph::Mouse:
        return GlyphCategory::Peripherals;
    case Glyph::BarChart:
        return GlyphCategory::Charts;
    case Glyph::HistoryChart:
        return GlyphCategory::Charts;
    case Glyph::CurveEditor:
        return GlyphCategory::Charts;
    case Glyph::Activity:
        return GlyphCategory::Charts;
    case Glyph::Temperature:
        return GlyphCategory::Hardware;
    case Glyph::Warning:
        return GlyphCategory::States;
    case Glyph::Error:
        return GlyphCategory::States;
    case Glyph::Success:
        return GlyphCategory::States;
    case Glyph::Pause:
        return GlyphCategory::States;
    case Glyph::Lock:
        return GlyphCategory::Actions;
    case Glyph::Unlock:
        return GlyphCategory::Actions;
    case Glyph::Terminal:
        return GlyphCategory::Actions;
    case Glyph::Tree:
        return GlyphCategory::Navigation;
    case Glyph::Crosshair:
        return GlyphCategory::Peripherals;
    case Glyph::LiftOff:
        return GlyphCategory::Peripherals;
    case Glyph::Radio:
        return GlyphCategory::Connectivity;
    case Glyph::Layers:
        return GlyphCategory::Navigation;
    case Glyph::Palette:
        return GlyphCategory::Actions;
    case Glyph::Eraser:
        return GlyphCategory::Actions;
    case Glyph::Undo:
        return GlyphCategory::Actions;
    case Glyph::Redo:
        return GlyphCategory::Actions;
    case Glyph::Film:
        return GlyphCategory::Peripherals;
    case Glyph::Record:
        return GlyphCategory::Actions;
    case Glyph::Play:
        return GlyphCategory::Actions;
    case Glyph::Power:
        return GlyphCategory::Actions;
    case Glyph::ChevronLeft:
        return GlyphCategory::Navigation;
    case Glyph::ChevronRight:
        return GlyphCategory::Navigation;
    case Glyph::ArrowUp:
        return GlyphCategory::Navigation;
    case Glyph::ArrowDown:
        return GlyphCategory::Navigation;
    case Glyph::Volume:
        return GlyphCategory::Peripherals;
    case Glyph::VolumeMute:
        return GlyphCategory::Peripherals;
    case Glyph::Microphone:
        return GlyphCategory::Peripherals;
    case Glyph::MicrophoneMute:
        return GlyphCategory::Peripherals;
    case Glyph::PreviousTrack:
        return GlyphCategory::Actions;
    case Glyph::NextTrack:
        return GlyphCategory::Actions;
    case Glyph::Image:
        return GlyphCategory::Navigation;
    case Glyph::Gamepad:
        return GlyphCategory::Peripherals;
    case Glyph::RotateRight:
        return GlyphCategory::Actions;
    case Glyph::FlipHorizontal:
        return GlyphCategory::Actions;
    case Glyph::FlipVertical:
        return GlyphCategory::Actions;
    case Glyph::Crop:
        return GlyphCategory::Actions;
    case Glyph::SSD:
        return GlyphCategory::Hardware;
    case Glyph::Server:
        return GlyphCategory::Hardware;
    case Glyph::Printer:
        return GlyphCategory::Peripherals;
    case Glyph::Headphones:
        return GlyphCategory::Peripherals;
    case Glyph::Camera:
        return GlyphCategory::Peripherals;
    case Glyph::Webcam:
        return GlyphCategory::Peripherals;
    case Glyph::Smartphone:
        return GlyphCategory::Peripherals;
    case Glyph::MemoryCard:
        return GlyphCategory::Hardware;
    case Glyph::Shield:
        return GlyphCategory::States;
    case Glyph::ShieldCheck:
        return GlyphCategory::States;
    case Glyph::ShieldAlert:
        return GlyphCategory::States;
    case Glyph::Package:
        return GlyphCategory::Navigation;
    case Glyph::PackageCheck:
        return GlyphCategory::States;
    case Glyph::User:
        return GlyphCategory::Peripherals;
    case Glyph::Users:
        return GlyphCategory::Peripherals;
    case Glyph::Wrench:
        return GlyphCategory::Actions;
    case Glyph::Brush:
        return GlyphCategory::Actions;
    case Glyph::Eyedropper:
        return GlyphCategory::Actions;
    case Glyph::Fill:
        return GlyphCategory::Actions;
    case Glyph::Rectangle:
        return GlyphCategory::Actions;
    case Glyph::Ellipse:
        return GlyphCategory::Actions;
    case Glyph::Text:
        return GlyphCategory::Actions;
    case Glyph::Move:
        return GlyphCategory::Actions;
    case Glyph::Selection:
        return GlyphCategory::Actions;
    case Glyph::Home:
        return GlyphCategory::Navigation;
    case Glyph::Menu:
        return GlyphCategory::Navigation;
    case Glyph::More:
        return GlyphCategory::Navigation;
    case Glyph::Grid:
        return GlyphCategory::Navigation;
    case Glyph::List:
        return GlyphCategory::Navigation;
    case Glyph::Maximize:
        return GlyphCategory::Navigation;
    case Glyph::Minimize:
        return GlyphCategory::Navigation;
    case Glyph::ExternalLink:
        return GlyphCategory::Navigation;
    case Glyph::GitBranch:
        return GlyphCategory::Navigation;
    case Glyph::GitCommit:
        return GlyphCategory::Navigation;
    case Glyph::GitMerge:
        return GlyphCategory::Navigation;
    case Glyph::PullRequest:
        return GlyphCategory::Navigation;
    case Glyph::Code:
        return GlyphCategory::Navigation;
    case Glyph::Bug:
        return GlyphCategory::States;
    case Glyph::Tag:
        return GlyphCategory::Navigation;
    case Glyph::Archive:
        return GlyphCategory::Navigation;
    case Glyph::Humidity:
        return GlyphCategory::Hardware;
    case Glyph::Wind:
        return GlyphCategory::Hardware;
    case Glyph::Rain:
        return GlyphCategory::Hardware;
    case Glyph::Compass:
        return GlyphCategory::Hardware;
    case Glyph::Gauge:
        return GlyphCategory::Charts;
    case Glyph::Satellite:
        return GlyphCategory::Connectivity;
    case Glyph::Database:
        return GlyphCategory::Hardware;
    case Glyph::Globe:
        return GlyphCategory::Connectivity;
    case Glyph::WifiOff:
        return GlyphCategory::Connectivity;
    case Glyph::BluetoothOff:
        return GlyphCategory::Connectivity;
    case Glyph::Taskbar:
        return GlyphCategory::Navigation;
    case Glyph::TaskbarHide:
        return GlyphCategory::Navigation;
    case Glyph::Airplane:
        return GlyphCategory::Connectivity;
    case Glyph::EthernetOff:
        return GlyphCategory::Connectivity;
    case Glyph::MonitorOff:
        return GlyphCategory::Peripherals;
    case Glyph::DualMonitor:
        return GlyphCategory::Peripherals;
    case Glyph::Screenshot:
        return GlyphCategory::Actions;
    case Glyph::CameraOff:
        return GlyphCategory::Peripherals;
    case Glyph::Bell:
        return GlyphCategory::States;
    case Glyph::BellOff:
        return GlyphCategory::States;
    case Glyph::Pin:
        return GlyphCategory::Actions;
    case Glyph::PinOff:
        return GlyphCategory::Actions;
    case Glyph::NightLight:
        return GlyphCategory::States;
    case Glyph::Leaf:
        return GlyphCategory::States;
    default:
        return GlyphCategory::Actions;
    }
}

IconWorkspace &shared_icon_workspace() noexcept {
    thread_local IconWorkspace workspace(IconWorkspace::default_budget, false);
    return workspace;
}

void detail::draw_geometry(HDC dc, int cx, int cy, int size, IconKey key, COLORREF ink, COLORREF paper,
                           GeometryPainter painter, const void *context, IconWorkspace *workspace) {
    if (!dc || !painter || size <= 0 || size > 256 || key.grid <= 0 || key.stroke <= 0)
        return;
    RECT bounds{cx - size / 2, cy - size / 2, cx - size / 2 + size, cy - size / 2 + size};
    if (!RectVisible(dc, &bounds))
        return;
    const bool uniform = uniform_icon_stroke(key.family);
    const auto direct = [&] {
        GlyphCanvas c(dc, cx, cy, size, ink, paper, key.grid, key.stroke, nullptr, nullptr, nullptr, uniform);
        painter(c, context);
    };
    if (!workspace || !workspace->can_cache(size)) {
        direct();
        return;
    }
    if (const auto *e = workspace->cache_.find(key, size)) {
        // No alternate transfer backend: a failed GDI operation leaves the draw
        // incomplete; a future draw can retry without invalidating the mask.
        ++workspace->stats_.hits;
        blit_mask(dc, cx, cy, size, e->coverage.get(), ink, paper, workspace->composition_,
                  workspace->palette_);
        return;
    }
    ++workspace->stats_.misses;
    auto *e = workspace->cache_.prepare(key, size);
    if (!e) {
        direct();
        return;
    }
    bool success = false;
    {
        GlyphCanvas c(dc, cx, cy, size, ink, paper, key.grid, key.stroke,
                      size <= 32 && workspace->retain_scratch_ ? &workspace->scratch_ : nullptr,
                      e->coverage.get(), &success, uniform);
        painter(c, context);
    }
    if (success)
        workspace->cache_.commit(*e);
    else
        workspace->cache_.discard(*e);
}

void draw(HDC dc, int cx, int cy, int size, Glyph glyph, COLORREF ink, COLORREF paper,
          IconWorkspace *workspace) {
    if (!basic_glyph_available(glyph))
        return;
    detail::draw_geometry(
        dc, cx, cy, size,
        {detail::IconFamily::Basic, static_cast<unsigned>(glyph), 24,
         glyph == Glyph::Graphics && size >= 24 ? 1 : 2},
        ink, paper, [](GlyphCanvas &c, const void *g) { geometry(c, *static_cast<const Glyph *>(g)); },
        &glyph, workspace);
}
}
