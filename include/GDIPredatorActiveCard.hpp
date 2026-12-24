#pragma once
#include "GDIPredator.hpp"
#include "GDIWidgets.hpp"
#include <cwchar>

namespace gdi_engine {
// Optional header-only visual adapter; link widgets + predator_icons and select
// the corresponding profile, power and extra glyphs. No Predator hardware logic.
enum class CardPowerSource { Unknown, AC, Battery, UsbPd };

struct PredatorActiveCardData {
    int profile = -1; // Eco=0, Silent=1, Balanced=2, Performance=3, Turbo=4.
    CardPowerSource source = CardPowerSource::Unknown;
    unsigned battery_percent = 101; // >100 means unknown
    const wchar_t *profile_name = nullptr;
    const wchar_t *source_name = nullptr;
    const wchar_t *pl1 = nullptr;
    const wchar_t *pl2 = nullptr;
    const wchar_t *gpu_reference = nullptr;
};

constexpr Theme predator_active_card_light_theme() noexcept {
    return {RGB(255, 255, 255), RGB(243, 243, 243), RGB(218, 218, 218), RGB(35, 35, 35),
            RGB(105, 105, 105), RGB(0, 120, 215),   RGB(231, 242, 251), RGB(243, 243, 243)};
}

inline void predator_active_card_icon(HDC dc, RECT r, COLORREF ink, COLORREF paper, ActiveCardSlot slot,
                                      const void *context) noexcept {
    if (!context)
        return;
    const auto &d = *static_cast<const PredatorActiveCardData *>(context);
    PredatorGlyph glyph;
    switch (slot) {
    case ActiveCardSlot::Primary:
        if (d.profile < 0 || d.profile >= 5)
            return;
        glyph = static_cast<PredatorGlyph>(static_cast<unsigned>(PredatorGlyph::ProfileEco) + d.profile);
        break;
    case ActiveCardSlot::Source:
        switch (d.source) {
        case CardPowerSource::AC:
            glyph = PredatorGlyph::ExtraAcPlug;
            break;
        case CardPowerSource::Battery:
            glyph = PredatorGlyph::ActionBattery;
            break;
        case CardPowerSource::UsbPd:
            glyph = PredatorGlyph::ExtraUsbPd;
            break;
        default:
            return;
        }
        break;
    case ActiveCardSlot::Level:
        glyph = PredatorGlyph::ExtraBatteryLevel;
        break;
    case ActiveCardSlot::Metric0:
        glyph = PredatorGlyph::PowerCpu;
        break;
    case ActiveCardSlot::Metric1:
        glyph = PredatorGlyph::PowerCpuBoost;
        break;
    case ActiveCardSlot::Metric2:
        glyph = PredatorGlyph::PowerGpu;
        break;
    default:
        return;
    }
    try {
        draw_predator(dc, (r.left + r.right) / 2, (r.top + r.bottom) / 2, static_cast<int>(r.right - r.left),
                      glyph, ink, paper, d.battery_percent);
    } catch (...) {}
}

inline void paint_predator_active_card(HDC dc, RECT bounds, unsigned dpi, const Theme &theme, HFONT font,
                                       HFONT value_font, HFONT battery_font,
                                       const PredatorActiveCardData &data) noexcept {
    const wchar_t *names[] = {L"Eco", L"Silencioso", L"Equilibrado", L"Rendimiento", L"Turbo"};
    const bool known = data.profile >= 0 && data.profile < 5;
    wchar_t battery[8] = L"—";
    if (data.battery_percent <= 100)
        std::swprintf(battery, 8, L"%u %%", data.battery_percent);
    ActiveCardData card;
    card.available = known;
    card.primary = data.profile_name ? data.profile_name : known ? names[data.profile] : nullptr;
    card.secondary = L"Activo";
    const wchar_t *source = L"—";
    switch (data.source) {
    case CardPowerSource::AC:
        source = L"Cargador CA";
        break;
    case CardPowerSource::Battery:
        source = L"Batería";
        break;
    case CardPowerSource::UsbPd:
        source = L"USB-C PD";
        break;
    default:
        break;
    }
    card.source = data.source_name ? data.source_name : source;
    card.level = battery;
    card.metrics = {
        {{L"CPU · PL1", data.pl1}, {L"CPU · PL2", data.pl2}, {L"GPU · límite ref.", data.gpu_reference}}};
    card.icon = predator_active_card_icon;
    card.icon_context = &data;
    const auto divider = theme.background == RGB(255, 255, 255) && theme.selected == RGB(231, 242, 251)
                             ? RGB(189, 212, 229)
                             : CLR_INVALID;
    auto visual = theme;
    if (visual.selected_text == CLR_INVALID) {
        const bool dark = GetRValue(visual.background) < 128;
        visual.selected = dark ? RGB(32, 32, 32) : RGB(255, 255, 255);
        visual.accent = dark ? RGB(96, 184, 244) : RGB(0, 120, 212);
    }
    paint_active_card(dc, bounds, dpi, visual, font, value_font, battery_font, card, divider);
}
}
