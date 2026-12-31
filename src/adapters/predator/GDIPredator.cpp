#include "GDIPredator.hpp"
#include "PredatorGeometry.hpp"
#include "GDISelection.hpp"

namespace gdi_engine {
namespace ps = predator_style;

const wchar_t *predator_glyph_name(PredatorGlyph glyph) noexcept {
    switch (glyph) {

#if GDI_ENGINE_PREDATOR_ModuleLighting
    case PredatorGlyph::ModuleLighting:
        return L"Module / Lighting";
#endif

#if GDI_ENGINE_PREDATOR_ModuleCooling
    case PredatorGlyph::ModuleCooling:
        return L"Module / Cooling";
#endif

#if GDI_ENGINE_PREDATOR_ModuleSettings
    case PredatorGlyph::ModuleSettings:
        return L"Module / Settings";
#endif

#if GDI_ENGINE_PREDATOR_ModuleProfiles
    case PredatorGlyph::ModuleProfiles:
        return L"Module / Profiles";
#endif

#if GDI_ENGINE_PREDATOR_ModuleCpuPower
    case PredatorGlyph::ModuleCpuPower:
        return L"Module / CpuPower";
#endif

#if GDI_ENGINE_PREDATOR_CoolingAuto
    case PredatorGlyph::CoolingAuto:
        return L"Cooling / Auto";
#endif

#if GDI_ENGINE_PREDATOR_CoolingMax
    case PredatorGlyph::CoolingMax:
        return L"Cooling / Max";
#endif

#if GDI_ENGINE_PREDATOR_CoolingManual
    case PredatorGlyph::CoolingManual:
        return L"Cooling / Manual";
#endif

#if GDI_ENGINE_PREDATOR_CoolingThermal
    case PredatorGlyph::CoolingThermal:
        return L"Cooling / Thermal";
#endif

#if GDI_ENGINE_PREDATOR_RgbDeviceKeyboard
    case PredatorGlyph::RgbDeviceKeyboard:
        return L"RgbDevice / Keyboard";
#endif

#if GDI_ENGINE_PREDATOR_RgbDeviceModeButton
    case PredatorGlyph::RgbDeviceModeButton:
        return L"RgbDevice / ModeButton";
#endif

#if GDI_ENGINE_PREDATOR_RgbDeviceLid
    case PredatorGlyph::RgbDeviceLid:
        return L"RgbDevice / Lid";
#endif

#if GDI_ENGINE_PREDATOR_RgbLabelDirection
    case PredatorGlyph::RgbLabelDirection:
        return L"RgbLabel / Direction";
#endif

#if GDI_ENGINE_PREDATOR_RgbLabelEffects
    case PredatorGlyph::RgbLabelEffects:
        return L"RgbLabel / Effects";
#endif

#if GDI_ENGINE_PREDATOR_RgbLabelBrightness
    case PredatorGlyph::RgbLabelBrightness:
        return L"RgbLabel / Brightness";
#endif

#if GDI_ENGINE_PREDATOR_RgbLabelSpeed
    case PredatorGlyph::RgbLabelSpeed:
        return L"RgbLabel / Speed";
#endif

#if GDI_ENGINE_PREDATOR_PowerCpu
    case PredatorGlyph::PowerCpu:
        return L"Power / Cpu";
#endif

#if GDI_ENGINE_PREDATOR_PowerCpuBoost
    case PredatorGlyph::PowerCpuBoost:
        return L"Power / CpuBoost";
#endif

#if GDI_ENGINE_PREDATOR_PowerGpu
    case PredatorGlyph::PowerGpu:
        return L"Power / Gpu";
#endif

#if GDI_ENGINE_PREDATOR_ActionSave
    case PredatorGlyph::ActionSave:
        return L"Action / Save";
#endif

#if GDI_ENGINE_PREDATOR_ActionReset
    case PredatorGlyph::ActionReset:
        return L"Action / Reset";
#endif

#if GDI_ENGINE_PREDATOR_ActionCheck
    case PredatorGlyph::ActionCheck:
        return L"Action / Check";
#endif

#if GDI_ENGINE_PREDATOR_ActionBattery
    case PredatorGlyph::ActionBattery:
        return L"Action / Battery";
#endif

#if GDI_ENGINE_PREDATOR_ActionStop
    case PredatorGlyph::ActionStop:
        return L"Action / Stop";
#endif

#if GDI_ENGINE_PREDATOR_ActionCancel
    case PredatorGlyph::ActionCancel:
        return L"Action / Cancel";
#endif

#if GDI_ENGINE_PREDATOR_ActionExport
    case PredatorGlyph::ActionExport:
        return L"Action / Export";
#endif

#if GDI_ENGINE_PREDATOR_ActionImport
    case PredatorGlyph::ActionImport:
        return L"Action / Import";
#endif

#if GDI_ENGINE_PREDATOR_ActionRepeat
    case PredatorGlyph::ActionRepeat:
        return L"Action / Repeat";
#endif

#if GDI_ENGINE_PREDATOR_ActionGear
    case PredatorGlyph::ActionGear:
        return L"Action / Gear";
#endif

#if GDI_ENGINE_PREDATOR_ActionInfo
    case PredatorGlyph::ActionInfo:
        return L"Action / Info";
#endif

#if GDI_ENGINE_PREDATOR_ProfileEco
    case PredatorGlyph::ProfileEco:
        return L"Profile / Eco";
#endif

#if GDI_ENGINE_PREDATOR_ProfileSilent
    case PredatorGlyph::ProfileSilent:
        return L"Profile / Silent";
#endif

#if GDI_ENGINE_PREDATOR_ProfileBalanced
    case PredatorGlyph::ProfileBalanced:
        return L"Profile / Balanced";
#endif

#if GDI_ENGINE_PREDATOR_ProfilePerformance
    case PredatorGlyph::ProfilePerformance:
        return L"Profile / Performance";
#endif

#if GDI_ENGINE_PREDATOR_ProfileTurbo
    case PredatorGlyph::ProfileTurbo:
        return L"Profile / Turbo";
#endif

#if GDI_ENGINE_PREDATOR_OsdTurbo
    case PredatorGlyph::OsdTurbo:
        return L"Osd / Turbo";
#endif

#if GDI_ENGINE_PREDATOR_OsdPerformance
    case PredatorGlyph::OsdPerformance:
        return L"Osd / Performance";
#endif

#if GDI_ENGINE_PREDATOR_OsdBalanced
    case PredatorGlyph::OsdBalanced:
        return L"Osd / Balanced";
#endif

#if GDI_ENGINE_PREDATOR_OsdSilent
    case PredatorGlyph::OsdSilent:
        return L"Osd / Silent";
#endif

#if GDI_ENGINE_PREDATOR_OsdEco
    case PredatorGlyph::OsdEco:
        return L"Osd / Eco";
#endif

#if GDI_ENGINE_PREDATOR_OsdCapsLocked
    case PredatorGlyph::OsdCapsLocked:
        return L"Osd / CapsLocked";
#endif

#if GDI_ENGINE_PREDATOR_OsdCapsUnlocked
    case PredatorGlyph::OsdCapsUnlocked:
        return L"Osd / CapsUnlocked";
#endif

#if GDI_ENGINE_PREDATOR_OsdNumLocked
    case PredatorGlyph::OsdNumLocked:
        return L"Osd / NumLocked";
#endif

#if GDI_ENGINE_PREDATOR_OsdNumUnlocked
    case PredatorGlyph::OsdNumUnlocked:
        return L"Osd / NumUnlocked";
#endif

#if GDI_ENGINE_PREDATOR_OsdMicMuted
    case PredatorGlyph::OsdMicMuted:
        return L"Osd / MicMuted";
#endif

#if GDI_ENGINE_PREDATOR_OsdMicActive
    case PredatorGlyph::OsdMicActive:
        return L"Osd / MicActive";
#endif

#if GDI_ENGINE_PREDATOR_OsdTouchpadDisabled
    case PredatorGlyph::OsdTouchpadDisabled:
        return L"Osd / TouchpadDisabled";
#endif

#if GDI_ENGINE_PREDATOR_OsdTouchpadEnabled
    case PredatorGlyph::OsdTouchpadEnabled:
        return L"Osd / TouchpadEnabled";
#endif

#if GDI_ENGINE_PREDATOR_ExtraEmblem
    case PredatorGlyph::ExtraEmblem:
        return L"Extra / Emblem";
#endif

#if GDI_ENGINE_PREDATOR_ExtraUsbPd
    case PredatorGlyph::ExtraUsbPd:
        return L"Extra / UsbPd";
#endif

#if GDI_ENGINE_PREDATOR_ExtraAcPlug
    case PredatorGlyph::ExtraAcPlug:
        return L"Extra / AcPlug";
#endif

#if GDI_ENGINE_PREDATOR_ExtraBatteryLevel
    case PredatorGlyph::ExtraBatteryLevel:
        return L"Extra / BatteryLevel";
#endif

#if GDI_ENGINE_PREDATOR_ExtraClock
    case PredatorGlyph::ExtraClock:
        return L"Extra / Clock";
#endif

#if GDI_ENGINE_PREDATOR_ExtraChevronDown
    case PredatorGlyph::ExtraChevronDown:
        return L"Extra / ChevronDown";
#endif

#if GDI_ENGINE_PREDATOR_ExtraChevronUp
    case PredatorGlyph::ExtraChevronUp:
        return L"Extra / ChevronUp";
#endif

#if GDI_ENGINE_PREDATOR_ExtraClose
    case PredatorGlyph::ExtraClose:
        return L"Extra / Close";
#endif

#if GDI_ENGINE_PREDATOR_LevelLowest
    case PredatorGlyph::LevelLowest:
        return L"Level / Lowest";
#endif

#if GDI_ENGINE_PREDATOR_LevelLow
    case PredatorGlyph::LevelLow:
        return L"Level / Low";
#endif

#if GDI_ENGINE_PREDATOR_LevelMedium
    case PredatorGlyph::LevelMedium:
        return L"Level / Medium";
#endif

#if GDI_ENGINE_PREDATOR_LevelHigh
    case PredatorGlyph::LevelHigh:
        return L"Level / High";
#endif

#if GDI_ENGINE_PREDATOR_LevelHighest
    case PredatorGlyph::LevelHighest:
        return L"Level / Highest";
#endif
    default:
        return L"";
    }
}

void draw_predator(HDC dc, int cx, int cy, int size, PredatorGlyph glyph, COLORREF ink, COLORREF paper,
                   unsigned battery_percent) {
    if (!dc || size <= 0 || size > 256 || !*predator_glyph_name(glyph))
        return;
    RECT r{cx - size / 2, cy - size / 2, cx - size / 2 + size, cy - size / 2 + size};
    if (!RectVisible(dc, &r))
        return;
    switch (glyph) {

#if GDI_ENGINE_PREDATOR_ModuleLighting
    case PredatorGlyph::ModuleLighting:
        ps::module_icon(dc, cx, cy, size, 0, ink, paper);
        break;
#endif

#if GDI_ENGINE_PREDATOR_ModuleCooling
    case PredatorGlyph::ModuleCooling:
        ps::module_icon(dc, cx, cy, size, 1, ink, paper);
        break;
#endif

#if GDI_ENGINE_PREDATOR_ModuleSettings
    case PredatorGlyph::ModuleSettings:
        ps::module_icon(dc, cx, cy, size, 2, ink, paper);
        break;
#endif

#if GDI_ENGINE_PREDATOR_ModuleProfiles
    case PredatorGlyph::ModuleProfiles:
        ps::module_icon(dc, cx, cy, size, 3, ink, paper);
        break;
#endif

#if GDI_ENGINE_PREDATOR_ModuleCpuPower
    case PredatorGlyph::ModuleCpuPower:
        ps::module_icon(dc, cx, cy, size, 4, ink, paper);
        break;
#endif

#if GDI_ENGINE_PREDATOR_CoolingAuto
    case PredatorGlyph::CoolingAuto:
        ps::cooling_icon(dc, cx, cy, size, 0, ink, paper);
        break;
#endif

#if GDI_ENGINE_PREDATOR_CoolingMax
    case PredatorGlyph::CoolingMax:
        ps::cooling_icon(dc, cx, cy, size, 1, ink, paper);
        break;
#endif

#if GDI_ENGINE_PREDATOR_CoolingManual
    case PredatorGlyph::CoolingManual:
        ps::cooling_icon(dc, cx, cy, size, 2, ink, paper);
        break;
#endif

#if GDI_ENGINE_PREDATOR_CoolingThermal
    case PredatorGlyph::CoolingThermal:
        ps::cooling_icon(dc, cx, cy, size, 3, ink, paper);
        break;
#endif

#if GDI_ENGINE_PREDATOR_RgbDeviceKeyboard
    case PredatorGlyph::RgbDeviceKeyboard:
        ps::rgb_device_icon(dc, cx, cy, size, 0, ink, paper);
        break;
#endif

#if GDI_ENGINE_PREDATOR_RgbDeviceModeButton
    case PredatorGlyph::RgbDeviceModeButton:
        ps::rgb_device_icon(dc, cx, cy, size, 1, ink, paper);
        break;
#endif

#if GDI_ENGINE_PREDATOR_RgbDeviceLid
    case PredatorGlyph::RgbDeviceLid:
        ps::rgb_device_icon(dc, cx, cy, size, 2, ink, paper);
        break;
#endif

#if GDI_ENGINE_PREDATOR_RgbLabelDirection
    case PredatorGlyph::RgbLabelDirection:
        ps::rgb_label_icon(dc, cx, cy, size, 5, ink, paper);
        break;
#endif

#if GDI_ENGINE_PREDATOR_RgbLabelEffects
    case PredatorGlyph::RgbLabelEffects:
        ps::rgb_label_icon(dc, cx, cy, size, 2, ink, paper);
        break;
#endif

#if GDI_ENGINE_PREDATOR_RgbLabelBrightness
    case PredatorGlyph::RgbLabelBrightness:
        ps::rgb_label_icon(dc, cx, cy, size, 3, ink, paper);
        break;
#endif

#if GDI_ENGINE_PREDATOR_RgbLabelSpeed
    case PredatorGlyph::RgbLabelSpeed:
        ps::rgb_label_icon(dc, cx, cy, size, 4, ink, paper);
        break;
#endif

#if GDI_ENGINE_PREDATOR_PowerCpu
    case PredatorGlyph::PowerCpu:
        ps::power_icon(dc, cx, cy, size, 0, paper, ink);
        break;
#endif

#if GDI_ENGINE_PREDATOR_PowerCpuBoost
    case PredatorGlyph::PowerCpuBoost:
        ps::power_icon(dc, cx, cy, size, 1, paper, ink);
        break;
#endif

#if GDI_ENGINE_PREDATOR_PowerGpu
    case PredatorGlyph::PowerGpu:
        ps::power_icon(dc, cx, cy, size, 2, paper, ink);
        break;
#endif

#if GDI_ENGINE_PREDATOR_ActionSave
    case PredatorGlyph::ActionSave:
        detail::cached_geometry(dc, cx, cy, size,
                                {detail::IconFamily::PredatorExtra, static_cast<unsigned>(glyph)}, ink, paper,
                                [&](GlyphCanvas &c) { ps::action_glyph<ps::ActionIcon::Save>(c); });
        break;
#endif

#if GDI_ENGINE_PREDATOR_ActionReset
    case PredatorGlyph::ActionReset:
        detail::cached_geometry(dc, cx, cy, size,
                                {detail::IconFamily::PredatorExtra, static_cast<unsigned>(glyph)}, ink, paper,
                                [&](GlyphCanvas &c) { ps::action_glyph<ps::ActionIcon::Reset>(c); });
        break;
#endif

#if GDI_ENGINE_PREDATOR_ActionCheck
    case PredatorGlyph::ActionCheck:
        detail::cached_geometry(dc, cx, cy, size,
                                {detail::IconFamily::PredatorExtra, static_cast<unsigned>(glyph)}, ink, paper,
                                [&](GlyphCanvas &c) { ps::action_glyph<ps::ActionIcon::Check>(c); });
        break;
#endif

#if GDI_ENGINE_PREDATOR_ActionBattery
    case PredatorGlyph::ActionBattery:
        detail::cached_geometry(dc, cx, cy, size,
                                {detail::IconFamily::PredatorExtra, static_cast<unsigned>(glyph)}, ink, paper,
                                [&](GlyphCanvas &c) { ps::action_glyph<ps::ActionIcon::Battery>(c); });
        break;
#endif

#if GDI_ENGINE_PREDATOR_ActionStop
    case PredatorGlyph::ActionStop:
        detail::cached_geometry(dc, cx, cy, size,
                                {detail::IconFamily::PredatorExtra, static_cast<unsigned>(glyph)}, ink, paper,
                                [&](GlyphCanvas &c) { ps::action_glyph<ps::ActionIcon::Stop>(c); });
        break;
#endif

#if GDI_ENGINE_PREDATOR_ActionCancel
    case PredatorGlyph::ActionCancel:
        detail::cached_geometry(dc, cx, cy, size,
                                {detail::IconFamily::PredatorExtra, static_cast<unsigned>(glyph)}, ink, paper,
                                [&](GlyphCanvas &c) { ps::action_glyph<ps::ActionIcon::Cancel>(c); });
        break;
#endif

#if GDI_ENGINE_PREDATOR_ActionExport
    case PredatorGlyph::ActionExport:
        detail::cached_geometry(dc, cx, cy, size,
                                {detail::IconFamily::PredatorExtra, static_cast<unsigned>(glyph)}, ink, paper,
                                [&](GlyphCanvas &c) { ps::action_glyph<ps::ActionIcon::Export>(c); });
        break;
#endif

#if GDI_ENGINE_PREDATOR_ActionImport
    case PredatorGlyph::ActionImport:
        detail::cached_geometry(dc, cx, cy, size,
                                {detail::IconFamily::PredatorExtra, static_cast<unsigned>(glyph)}, ink, paper,
                                [&](GlyphCanvas &c) { ps::action_glyph<ps::ActionIcon::Import>(c); });
        break;
#endif

#if GDI_ENGINE_PREDATOR_ActionRepeat
    case PredatorGlyph::ActionRepeat:
        detail::cached_geometry(dc, cx, cy, size,
                                {detail::IconFamily::PredatorExtra, static_cast<unsigned>(glyph)}, ink, paper,
                                [&](GlyphCanvas &c) { ps::action_glyph<ps::ActionIcon::Repeat>(c); });
        break;
#endif

#if GDI_ENGINE_PREDATOR_ActionGear
    case PredatorGlyph::ActionGear:
        detail::cached_geometry(dc, cx, cy, size,
                                {detail::IconFamily::PredatorExtra, static_cast<unsigned>(glyph)}, ink, paper,
                                [&](GlyphCanvas &c) { ps::action_glyph<ps::ActionIcon::Gear>(c); });
        break;
#endif

#if GDI_ENGINE_PREDATOR_ActionInfo
    case PredatorGlyph::ActionInfo:
        detail::cached_geometry(dc, cx, cy, size,
                                {detail::IconFamily::PredatorExtra, static_cast<unsigned>(glyph)}, ink, paper,
                                [&](GlyphCanvas &c) { ps::action_glyph<ps::ActionIcon::Info>(c); });
        break;
#endif

#if GDI_ENGINE_PREDATOR_ProfileEco
    case PredatorGlyph::ProfileEco:
        ps::profile_icon(dc, cx, cy, size, 0, ink, paper);
        break;
#endif

#if GDI_ENGINE_PREDATOR_ProfileSilent
    case PredatorGlyph::ProfileSilent:
        ps::profile_icon(dc, cx, cy, size, 1, ink, paper);
        break;
#endif

#if GDI_ENGINE_PREDATOR_ProfileBalanced
    case PredatorGlyph::ProfileBalanced:
        ps::profile_icon(dc, cx, cy, size, 2, ink, paper);
        break;
#endif

#if GDI_ENGINE_PREDATOR_ProfilePerformance
    case PredatorGlyph::ProfilePerformance:
        ps::profile_icon(dc, cx, cy, size, 3, ink, paper);
        break;
#endif

#if GDI_ENGINE_PREDATOR_ProfileTurbo
    case PredatorGlyph::ProfileTurbo:
        ps::profile_icon(dc, cx, cy, size, 4, ink, paper);
        break;
#endif

#if GDI_ENGINE_PREDATOR_OsdTurbo
    case PredatorGlyph::OsdTurbo:
        ps::osd_icon(dc, cx, cy, size, 0, ink, paper);
        break;
#endif

#if GDI_ENGINE_PREDATOR_OsdPerformance
    case PredatorGlyph::OsdPerformance:
        ps::osd_icon(dc, cx, cy, size, 1, ink, paper);
        break;
#endif

#if GDI_ENGINE_PREDATOR_OsdBalanced
    case PredatorGlyph::OsdBalanced:
        ps::osd_icon(dc, cx, cy, size, 2, ink, paper);
        break;
#endif

#if GDI_ENGINE_PREDATOR_OsdSilent
    case PredatorGlyph::OsdSilent:
        ps::osd_icon(dc, cx, cy, size, 3, ink, paper);
        break;
#endif

#if GDI_ENGINE_PREDATOR_OsdEco
    case PredatorGlyph::OsdEco:
        ps::osd_icon(dc, cx, cy, size, 4, ink, paper);
        break;
#endif

#if GDI_ENGINE_PREDATOR_OsdCapsLocked
    case PredatorGlyph::OsdCapsLocked:
        ps::osd_icon(dc, cx, cy, size, 5, ink, paper);
        break;
#endif

#if GDI_ENGINE_PREDATOR_OsdCapsUnlocked
    case PredatorGlyph::OsdCapsUnlocked:
        ps::osd_icon(dc, cx, cy, size, 6, ink, paper);
        break;
#endif

#if GDI_ENGINE_PREDATOR_OsdNumLocked
    case PredatorGlyph::OsdNumLocked:
        ps::osd_icon(dc, cx, cy, size, 7, ink, paper);
        break;
#endif

#if GDI_ENGINE_PREDATOR_OsdNumUnlocked
    case PredatorGlyph::OsdNumUnlocked:
        ps::osd_icon(dc, cx, cy, size, 8, ink, paper);
        break;
#endif

#if GDI_ENGINE_PREDATOR_OsdMicMuted
    case PredatorGlyph::OsdMicMuted:
        ps::osd_icon(dc, cx, cy, size, 9, ink, paper);
        break;
#endif

#if GDI_ENGINE_PREDATOR_OsdMicActive
    case PredatorGlyph::OsdMicActive:
        ps::osd_icon(dc, cx, cy, size, 10, ink, paper);
        break;
#endif

#if GDI_ENGINE_PREDATOR_OsdTouchpadDisabled
    case PredatorGlyph::OsdTouchpadDisabled:
        ps::osd_icon(dc, cx, cy, size, 11, ink, paper);
        break;
#endif

#if GDI_ENGINE_PREDATOR_OsdTouchpadEnabled
    case PredatorGlyph::OsdTouchpadEnabled:
        ps::osd_icon(dc, cx, cy, size, 12, ink, paper);
        break;
#endif

#if GDI_ENGINE_PREDATOR_ExtraEmblem
    case PredatorGlyph::ExtraEmblem:
        ps::emblem(dc, cx, cy, size, ink, paper);
        break;
#endif

#if GDI_ENGINE_PREDATOR_ExtraUsbPd
    case PredatorGlyph::ExtraUsbPd:
        detail::cached_geometry(dc, cx, cy, size,
                                {detail::IconFamily::PredatorExtra, static_cast<unsigned>(glyph)}, ink, paper,
                                [&](GlyphCanvas &c) {
                                    c.rounded(4, 8, 20, 16, 8);
                                    c.line(12, 16, 12, 22);
                                    c.line(8, 12, 16, 12);
                                });
        break;
#endif

#if GDI_ENGINE_PREDATOR_ExtraAcPlug
    case PredatorGlyph::ExtraAcPlug:
        detail::cached_geometry(dc, cx, cy, size,
                                {detail::IconFamily::PredatorExtra, static_cast<unsigned>(glyph)}, ink, paper,
                                [&](GlyphCanvas &c) {
                                    c.rounded(6, 8, 18, 16, 4);
                                    c.line(9, 3, 9, 8);
                                    c.line(15, 3, 15, 8);
                                    c.line(12, 16, 12, 22);
                                });
        break;
#endif

#if GDI_ENGINE_PREDATOR_ExtraBatteryLevel
    case PredatorGlyph::ExtraBatteryLevel:
        detail::cached_geometry(
            dc, cx, cy, size,
            {detail::IconFamily::PredatorExtra,
             1024u + (battery_percent <= 100 ? battery_percent * 14 / 100 : 0u)},
            ink, paper, [&](GlyphCanvas &c) { technical_geometry::battery_level(c, battery_percent); });
        break;
#endif

#if GDI_ENGINE_PREDATOR_ExtraClock
    case PredatorGlyph::ExtraClock:
        detail::cached_geometry(dc, cx, cy, size,
                                {detail::IconFamily::PredatorExtra, static_cast<unsigned>(glyph)}, ink, paper,
                                [&](GlyphCanvas &c) {
                                    c.circle(12, 12, 9);
                                    c.path({{12, 6}, {12, 12}, {16, 15}});
                                });
        break;
#endif

#if GDI_ENGINE_PREDATOR_ExtraChevronDown
    case PredatorGlyph::ExtraChevronDown:
        detail::cached_geometry(dc, cx, cy, size,
                                {detail::IconFamily::PredatorExtra, static_cast<unsigned>(glyph)}, ink, paper,
                                [&](GlyphCanvas &c) { c.path({{4, 8}, {12, 16}, {20, 8}}); });
        break;
#endif

#if GDI_ENGINE_PREDATOR_ExtraChevronUp
    case PredatorGlyph::ExtraChevronUp:
        detail::cached_geometry(dc, cx, cy, size,
                                {detail::IconFamily::PredatorExtra, static_cast<unsigned>(glyph)}, ink, paper,
                                [&](GlyphCanvas &c) { c.path({{5, 15}, {12, 8}, {19, 15}}); });
        break;
#endif

#if GDI_ENGINE_PREDATOR_ExtraClose
    case PredatorGlyph::ExtraClose:
        detail::cached_geometry(dc, cx, cy, size,
                                {detail::IconFamily::PredatorExtra, static_cast<unsigned>(glyph)}, ink, paper,
                                [&](GlyphCanvas &c) {
                                    c.line(6, 6, 18, 18);
                                    c.line(18, 6, 6, 18);
                                });
        break;
#endif

#if GDI_ENGINE_PREDATOR_LevelLowest
    case PredatorGlyph::LevelLowest:
        detail::cached_geometry(dc, cx, cy, size,
                                {detail::IconFamily::PredatorExtra, static_cast<unsigned>(glyph)}, ink, paper,
                                [&](GlyphCanvas &c) {
                                    c.path({{6, 6}, {12, 12}, {18, 6}});
                                    c.path({{6, 12}, {12, 18}, {18, 12}});
                                });
        break;
#endif

#if GDI_ENGINE_PREDATOR_LevelLow
    case PredatorGlyph::LevelLow:
        detail::cached_geometry(dc, cx, cy, size,
                                {detail::IconFamily::PredatorExtra, static_cast<unsigned>(glyph)}, ink, paper,
                                [&](GlyphCanvas &c) {
                                    c.path({{6, 9}, {12, 15}, {18, 9}});
                                });
        break;
#endif

#if GDI_ENGINE_PREDATOR_LevelMedium
    case PredatorGlyph::LevelMedium:
        detail::cached_geometry(dc, cx, cy, size,
                                {detail::IconFamily::PredatorExtra, static_cast<unsigned>(glyph)}, ink, paper,
                                [&](GlyphCanvas &c) {
                                    c.line(6, 9, 18, 9);
                                    c.line(6, 15, 18, 15);
                                });
        break;
#endif

#if GDI_ENGINE_PREDATOR_LevelHigh
    case PredatorGlyph::LevelHigh:
        detail::cached_geometry(dc, cx, cy, size,
                                {detail::IconFamily::PredatorExtra, static_cast<unsigned>(glyph)}, ink, paper,
                                [&](GlyphCanvas &c) {
                                    c.path({{6, 15}, {12, 9}, {18, 15}});
                                });
        break;
#endif

#if GDI_ENGINE_PREDATOR_LevelHighest
    case PredatorGlyph::LevelHighest:
        detail::cached_geometry(dc, cx, cy, size,
                                {detail::IconFamily::PredatorExtra, static_cast<unsigned>(glyph)}, ink, paper,
                                [&](GlyphCanvas &c) {
                                    c.path({{6, 12}, {12, 6}, {18, 12}});
                                    c.path({{6, 18}, {12, 12}, {18, 18}});
                                });
        break;
#endif
    default:
        break;
    }
}
}
