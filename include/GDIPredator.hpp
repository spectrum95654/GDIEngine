#pragma once
#include "GDIUI.hpp"
#include <array>

namespace gdi_engine {
// Original Predator geometry. OSD numbers are drawing identifiers, not hardware commands.
enum class PredatorGlyph : unsigned {
    ModuleLighting,
    ModuleCooling,
    ModuleSettings,
    ModuleProfiles,
    ModuleCpuPower,
    CoolingAuto,
    CoolingMax,
    CoolingManual,
    CoolingThermal,
    RgbDeviceKeyboard,
    RgbDeviceModeButton,
    RgbDeviceLid,
    RgbLabelEffects,
    RgbLabelBrightness,
    RgbLabelSpeed,
    RgbLabelDirection,
    PowerCpu,
    PowerCpuBoost,
    PowerGpu,
    ActionSave,
    ActionReset,
    ActionCheck,
    ActionBattery,
    ActionStop,
    ActionCancel,
    ActionExport,
    ActionImport,
    ActionRepeat,
    ActionGear,
    ActionInfo,
    ProfileEco,
    ProfileSilent,
    ProfileBalanced,
    ProfilePerformance,
    ProfileTurbo,
    OsdTurbo,
    OsdPerformance,
    OsdBalanced,
    OsdSilent,
    OsdEco,
    OsdCapsLocked,
    OsdCapsUnlocked,
    OsdNumLocked,
    OsdNumUnlocked,
    OsdMicMuted,
    OsdMicActive,
    OsdTouchpadDisabled,
    OsdTouchpadEnabled,
    ExtraEmblem,
    ExtraUsbPd,
    ExtraAcPlug,
    ExtraBatteryLevel,
    ExtraClock,
    ExtraChevronDown,
    ExtraChevronUp,
    ExtraClose,
    // Ordered levels, e.g. power plans: down saves, up gives more.
    LevelLowest,
    LevelLow,
    LevelMedium,
    LevelHigh,
    LevelHighest,
    Count
};
const wchar_t *predator_glyph_name(PredatorGlyph glyph) noexcept;
void draw_predator(HDC dc, int cx, int cy, int size, PredatorGlyph glyph, COLORREF ink, COLORREF paper,
                   unsigned battery_percent = 101);

// Adapter for ActionPresentation::painter / trailing_painter. Uses the same cached glyph.
template <PredatorGlyph glyph>
inline void predator_action_icon(HDC dc, RECT r, COLORREF ink, COLORREF paper) noexcept {
    const int n = static_cast<int>(std::min(r.right - r.left, r.bottom - r.top));
    if (n > 0)
        draw_predator(dc, r.left + (r.right - r.left) / 2, r.top + (r.bottom - r.top) / 2, n, glyph, ink,
                      paper);
}

void draw_history_menu_button(const DRAWITEMSTRUCT &item);
// Generic history menu: returns selected interval in seconds, 0 for cancel, -1 for close-on-blur toggle.
int history_menu(HWND button, unsigned range, bool close_on_blur);
void draw_close_button(const DRAWITEMSTRUCT &item, bool hovered);
void draw_color_swatch(const DRAWITEMSTRUCT &item, COLORREF color, bool selected, const wchar_t *label);
// Schematic RGB preview; supplied colors are already brightness-adjusted by host.
// Caller owns returned HBITMAP (DeleteObject after menu destruction).
HBITMAP create_menu_bitmap(PredatorGlyph glyph, int size, COLORREF ink, COLORREF paper);
// Legacy dark-default callback; use TextToast::show_osd for owner theme and all 19 states.
void draw_osd_surface(HDC dc, RECT bounds, unsigned dpi, int state);
void draw_profile_tile(const DRAWITEMSTRUCT &item, int profile, bool active);
// Module indices 0–4 remain unchanged; 5 = Thermal; 6 = Controls.
void draw_module_tile(const DRAWITEMSTRUCT &item, int module, bool active);

struct HardwareSummaryCell {
    Glyph glyph;
    const wchar_t *title;
    const wchar_t *value;
};

struct HardwareSummaryData {
    const wchar_t *model = nullptr;
    const wchar_t *cpu = nullptr;
    const wchar_t *topology = nullptr;
    const wchar_t *cache = nullptr;
    const wchar_t *frequency = nullptr;
    unsigned cores = 0, performance_cores = 0, efficiency_cores = 0;
    std::array<HardwareSummaryCell, 6> cells{};
    bool expanded = false;
};

// Compact 586-DIP card from the original Predator layout. Borrowed text and font,
// no enumeration, persistence or hardware access.
void paint_hardware_summary(HDC, RECT, unsigned, const Theme &, HFONT, const HardwareSummaryData &) noexcept;
void draw_rgb_aux_preview(HDC dc, RECT bounds, unsigned dpi, int device, COLORREF color);
void draw_rgb_preview(HDC dc, RECT bounds, const std::array<COLORREF, 4> &colors, int selected_zone = -1);
}
