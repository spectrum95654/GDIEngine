#include "../studio/studio.hpp"
#include "GDIPredator.hpp"
#include "GDITheme.hpp"
#include "GDIList.hpp"
#include "GDIColorPicker.hpp"
#include "GDIControls.hpp"
#include "GDIInput.hpp"
#include "detail/GDIClipboard.hpp"
#include "GDIAction.hpp"
#include "GDIVisualMetrics.hpp"
#include "icon_catalog_layout.hpp"
#include "icon_catalog_names.hpp"
#include <algorithm>
#include <cwchar>
#include <cwctype>
#include <string>
using namespace gdi_engine;
using namespace studio::icon_catalog;

namespace {
constexpr const wchar_t *categories[] = {
    L"Hardware", L"Acciones", L"Navegación",     L"Conectividad", L"Periféricos",
    L"Gráficos", L"Estados",  L"PredatorNative", L"Listas",       L"Botones semánticos"};
constexpr const wchar_t *states[] = {L"Normal", L"Seleccionado", L"Deshabilitado"};
constexpr const wchar_t *modes[] = {L"Cuadrícula · 32 px", L"Comparar tamaños"};

struct State {
    bool dark = false, compare = false, custom_ink = false;
    COLORREF ink = RGB(35, 35, 35);
    HWND category{}, mode{}, picker{}, theme{}, prev{}, next{}, search{}, preview{}, copy{};
    unsigned category_index = 1, page = 0, selected = ~0u;
    int preview_state = 0;
    std::wstring query;
};

constexpr const wchar_t *predator_ids[] = {L"PredatorGlyph::ModuleLighting",
                                           L"PredatorGlyph::ModuleCooling",
                                           L"PredatorGlyph::ModuleSettings",
                                           L"PredatorGlyph::ModuleProfiles",
                                           L"PredatorGlyph::ModuleCpuPower",
                                           L"PredatorGlyph::CoolingAuto",
                                           L"PredatorGlyph::CoolingMax",
                                           L"PredatorGlyph::CoolingManual",
                                           L"PredatorGlyph::CoolingThermal",
                                           L"PredatorGlyph::RgbDeviceKeyboard",
                                           L"PredatorGlyph::RgbDeviceModeButton",
                                           L"PredatorGlyph::RgbDeviceLid",
                                           L"PredatorGlyph::RgbLabelEffects",
                                           L"PredatorGlyph::RgbLabelBrightness",
                                           L"PredatorGlyph::RgbLabelSpeed",
                                           L"PredatorGlyph::RgbLabelDirection",
                                           L"PredatorGlyph::PowerCpu",
                                           L"PredatorGlyph::PowerCpuBoost",
                                           L"PredatorGlyph::PowerGpu",
                                           L"PredatorGlyph::ActionSave",
                                           L"PredatorGlyph::ActionReset",
                                           L"PredatorGlyph::ActionCheck",
                                           L"PredatorGlyph::ActionBattery",
                                           L"PredatorGlyph::ActionStop",
                                           L"PredatorGlyph::ActionCancel",
                                           L"PredatorGlyph::ActionExport",
                                           L"PredatorGlyph::ActionImport",
                                           L"PredatorGlyph::ActionRepeat",
                                           L"PredatorGlyph::ActionGear",
                                           L"PredatorGlyph::ActionInfo",
                                           L"PredatorGlyph::ProfileEco",
                                           L"PredatorGlyph::ProfileSilent",
                                           L"PredatorGlyph::ProfileBalanced",
                                           L"PredatorGlyph::ProfilePerformance",
                                           L"PredatorGlyph::ProfileTurbo",
                                           L"PredatorGlyph::OsdTurbo",
                                           L"PredatorGlyph::OsdPerformance",
                                           L"PredatorGlyph::OsdBalanced",
                                           L"PredatorGlyph::OsdSilent",
                                           L"PredatorGlyph::OsdEco",
                                           L"PredatorGlyph::OsdCapsLocked",
                                           L"PredatorGlyph::OsdCapsUnlocked",
                                           L"PredatorGlyph::OsdNumLocked",
                                           L"PredatorGlyph::OsdNumUnlocked",
                                           L"PredatorGlyph::OsdMicMuted",
                                           L"PredatorGlyph::OsdMicActive",
                                           L"PredatorGlyph::OsdTouchpadDisabled",
                                           L"PredatorGlyph::OsdTouchpadEnabled",
                                           L"PredatorGlyph::ExtraEmblem",
                                           L"PredatorGlyph::ExtraUsbPd",
                                           L"PredatorGlyph::ExtraAcPlug",
                                           L"PredatorGlyph::ExtraBatteryLevel",
                                           L"PredatorGlyph::ExtraClock",
                                           L"PredatorGlyph::ExtraChevronDown",
                                           L"PredatorGlyph::ExtraChevronUp",
                                           L"PredatorGlyph::ExtraClose",
                                           L"PredatorGlyph::LevelLowest", L"PredatorGlyph::LevelLow", L"PredatorGlyph::LevelMedium", L"PredatorGlyph::LevelHigh", L"PredatorGlyph::LevelHighest"};
constexpr const wchar_t *list_ids[] = {
    L"ListGlyph::Refresh",     L"ListGlyph::Sun",         L"ListGlyph::Moon",    L"ListGlyph::Close",
    L"ListGlyph::FolderMinus", L"ListGlyph::Drive",       L"ListGlyph::Eye",     L"ListGlyph::EyeOff",
    L"ListGlyph::Down",        L"ListGlyph::Up",          L"ListGlyph::Check",   L"ListGlyph::Square",
    L"ListGlyph::Circle",      L"ListGlyph::CircleCheck", L"ListGlyph::Partial", L"ListGlyph::Stop",
    L"ListGlyph::Info"};
constexpr const wchar_t *action_ids[] = {L"Action::Accept", L"Action::Cancel",  L"Action::Yes",
                                         L"Action::No",     L"Action::Apply",   L"Action::Close",
                                         L"Action::Save",   L"Action::Restore", L"Action::Refresh",
                                         L"Action::Import", L"Action::Export",  L"Action::Delete"};
static_assert(sizeof(predator_ids) / sizeof(*predator_ids) == static_cast<unsigned>(PredatorGlyph::Count));
static_assert(sizeof(list_ids) / sizeof(*list_ids) == static_cast<unsigned>(ListGlyph::Count));
static_assert(sizeof(action_ids) / sizeof(*action_ids) == 12);
const wchar_t *label(const State &s, unsigned i);

std::wstring identifier(const State &s, unsigned i) {
    if (s.category_index < 7)
        return std::wstring(L"Glyph::") + glyph_name(static_cast<Glyph>(i));
    if (s.category_index == 7)
        return predator_ids[i];
    if (s.category_index == 8)
        return list_ids[i];
    return action_ids[i];
}

std::wstring lower(std::wstring value) {
    for (auto &ch : value)
        ch = static_cast<wchar_t>(std::towlower(ch));
    return value;
}

unsigned collect(const State &s, unsigned (&ids)[128]) {
    unsigned n = 0;
    if (s.category_index < 7) {
        for (unsigned i = 0; i < static_cast<unsigned>(Glyph::Count); ++i) {
            auto g = static_cast<Glyph>(i);
            if (basic_glyph_available(g) && static_cast<unsigned>(glyph_category(g)) == s.category_index)
                ids[n++] = i;
        }
    } else if (s.category_index == 7) {
        for (unsigned i = 0; i < static_cast<unsigned>(PredatorGlyph::Count); ++i)
            if (*predator_glyph_name(static_cast<PredatorGlyph>(i)))
                ids[n++] = i;
    } else if (s.category_index == 8) {
        for (unsigned i = 0; i < static_cast<unsigned>(ListGlyph::Count); ++i)
            if (*list_glyph_name(static_cast<ListGlyph>(i)))
                ids[n++] = i;
    } else
        for (unsigned i = 0; i < 12; ++i)
            if (action_available(static_cast<Action>(i)))
                ids[n++] = i;
    if (!s.query.empty()) {
        unsigned kept = 0;
        for (unsigned j = 0; j < n; ++j) {
            const auto i = ids[j];
            if (lower(label(s, i)).find(s.query) != std::wstring::npos ||
                lower(identifier(s, i)).find(s.query) != std::wstring::npos)
                ids[kept++] = i;
        }
        n = kept;
    }
    return n;
}

const wchar_t *label(const State &s, unsigned i) {
    return s.category_index < 7    ? basic_names[i]
           : s.category_index == 7 ? predator_names[i]
           : s.category_index == 8 ? list_names[i]
                                   : action_spec(static_cast<Action>(i)).label;
}

void icon(const State &s, HDC dc, int x, int y, int size, unsigned i, COLORREF ink, COLORREF paper) {
    if (s.category_index < 7)
        draw_ui_glyph(dc, x, y, size, static_cast<Glyph>(i), ink, paper);
    else if (s.category_index == 7)
        draw_predator(dc, x, y, size, static_cast<PredatorGlyph>(i), ink, paper, 75);
    else if (s.category_index == 8)
        draw_list_glyph(dc, static_cast<ListGlyph>(i),
                        {x - size / 2, y - size / 2, x - size / 2 + size, y - size / 2 + size}, ink, paper);
    else {
        const auto icon = action_spec(static_cast<Action>(i)).icon;
        detail::cached_geometry(dc, x, y, size, {detail::IconFamily::Action, static_cast<unsigned>(icon)},
                                ink, paper, [&](GlyphCanvas &c) { action_geometry::action_glyph(c, icon); });
    }
}

void refresh(HWND h, State &s) {
    unsigned ids[128]{};
    auto n = collect(s, ids);
    auto limit = studio::icon_catalog::page_count(n, s.compare);
    s.page = std::min(s.page, limit - 1);
    EnableWindow(s.prev, s.page > 0);
    EnableWindow(s.next, s.page + 1 < limit);
    const auto first = s.page * capacity(s.compare), last = std::min(n, first + capacity(s.compare));
    if (std::find(ids + first, ids + last, s.selected) == ids + last)
        s.selected = first < last ? ids[first] : ~0u;
    EnableWindow(s.copy, s.selected != ~0u);
    InvalidateRect(h, nullptr, FALSE);
}

void layout(HWND h, State &s) {
    auto d = GetDpiForWindow(h);
    auto p = [d](int x) { return scale(x, d ? d : 96); };
    place(s.category, p(8), p(8), p(200), p(32));
    place(s.mode, p(214), p(8), p(166), p(32));
    place(s.picker, p(386), p(8), p(140), p(32));
    place(s.theme, p(532), p(8), p(160), p(32));
    place(s.prev, p(8), p(46), p(100), p(30));
    place(s.next, p(114), p(46), p(100), p(30));
    place(s.search, p(224), p(46), p(222), p(30));
    place(s.preview, p(452), p(46), p(132), p(30));
    place(s.copy, p(590), p(46), p(102), p(30));
}

LRESULT CALLBACK proc(HWND h, UINT m, WPARAM w, LPARAM l) {
    auto s = reinterpret_cast<State *>(GetWindowLongPtrW(h, GWLP_USERDATA));
    if (m == WM_NCCREATE) {
        s = static_cast<State *>(reinterpret_cast<CREATESTRUCTW *>(l)->lpCreateParams);
        SetWindowLongPtrW(h, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(s));
    }
    if (!s)
        return DefWindowProcW(h, m, w, l);
    if (m == gdi_engine_theme_changed() && m) {
        s->dark = w != 0;
        InvalidateRect(h, nullptr, FALSE);
        return 0;
    }
    const auto dpi = GetDpiForWindow(h);
    auto px = [dpi](int a) { return scale(a, dpi ? dpi : 96); };
    switch (m) {
    case WM_CREATE: {
        s->dark = inherited_dark(h).value_or(false);
        s->category = create_dropdown(h, 1, categories, 10, 1);
        s->mode = create_dropdown(h, 2, modes, 2, 0);
        s->picker = create_action_button(h, 3, L"Elegir color");
        s->theme = create_action_button(h, 4, L"Tema claro / oscuro");
        s->prev = create_action_button(h, 5, L"Anterior");
        s->next = create_action_button(h, 6, L"Siguiente");
        s->search = create_search_input(h, 7, L"");
        s->preview = create_dropdown(h, 8, states, 3, 0);
        s->copy = create_action_button(h, 9, L"Copiar ID");
        if (!s->category || !s->mode || !s->picker || !s->theme || !s->prev || !s->next || !s->search ||
            !s->preview || !s->copy)
            return -1;
        layout(h, *s);
        refresh(h, *s);
        return 0;
    }
    case WM_COMMAND: {
        auto id = LOWORD(w), code = HIWORD(w);
        if (id == 7 && code == EN_CHANGE) {
            wchar_t query[256]{};
            GetWindowTextW(s->search, query, 256);
            s->query = lower(query);
            s->page = 0;
            s->selected = ~0u;
        } else if (code == CBN_SELCHANGE) {
            if (id == 1) {
                s->category_index = static_cast<unsigned>(std::clamp(dropdown_value(s->category), 0, 9));
                s->page = 0;
            }
            if (id == 2) {
                s->compare = dropdown_value(s->mode) == 1;
                s->page = 0;
            }
            if (id == 8)
                s->preview_state = std::clamp(dropdown_value(s->preview), 0, 2);
        } else if (code == BN_CLICKED) {
            if (id == 3) {
                if (auto c = choose_color(h, {GetRValue(s->ink), GetGValue(s->ink), GetBValue(s->ink)})) {
                    s->ink = RGB(c->r, c->g, c->b);
                    s->custom_ink = true;
                }
            }
            if (id == 4) {
                s->dark = !s->dark;
                s->custom_ink = false;
                set_window_theme(h, s->dark);
            }
            if (id == 5 && s->page)
                --s->page;
            if (id == 6)
                ++s->page;
            if (id == 9 && s->selected != ~0u)
                detail::copy_clipboard_text(h, identifier(*s, s->selected));
        }
        refresh(h, *s);
        return 0;
    }
    case WM_DPICHANGED_AFTERPARENT:
    case WM_DPICHANGED:
        layout(h, *s);
        InvalidateRect(h, nullptr, FALSE);
        return 0;
    case WM_LBUTTONDOWN: {
        RECT r{};
        GetClientRect(h, &r);
        const int x = static_cast<short>(LOWORD(l)), y = static_cast<short>(HIWORD(l));
        unsigned ids[128]{}, n = collect(*s, ids);
        const auto cap = capacity(s->compare), first = s->page * cap;
        int k = -1;
        if (s->compare) {
            if (y >= px(138) && y < px(138 + 5 * 70) && x >= px(8) && x < r.right - px(8))
                k = (y - px(138)) / px(70);
        } else {
            const int cw = std::max(px(100), (static_cast<int>(r.right) - px(16)) / 6);
            if (x >= px(8) && x < px(8) + cw * 6 && y >= px(118) && y < px(118 + 4 * 88))
                k = (y - px(118)) / px(88) * 6 + (x - px(8)) / cw;
        }
        if (k >= 0 && static_cast<unsigned>(k) < cap && first + static_cast<unsigned>(k) < n) {
            s->selected = ids[first + k];
            refresh(h, *s);
        }
        return 0;
    }
    case WM_SIZE:
        InvalidateRect(h, nullptr, FALSE);
        return 0;
    case WM_PAINT: {
        PaintScope paint(h);
        if (!paint.dc())
            return 0;
        paint_frame(h, paint.dc(), [&](HDC dc) {
            RECT r{};
            GetClientRect(h, &r);
            auto t = s->dark ? dark_theme() : light_theme();
            DrawContext c(dc, dpi, t);
            c.background(paint.dirty());
            GdiOwner<HFONT> font(create_font(dpi, standard_visual_metrics.text_size, default_font_face));
            auto ink = s->preview_state == 2   ? t.muted
                       : s->preview_state == 1 ? t.accent
                       : s->custom_ink         ? s->ink
                                               : t.text;
            unsigned ids[128]{}, n = collect(*s, ids);
            auto cap = studio::icon_catalog::capacity(s->compare), first = s->page * cap,
                 last = std::min(n, first + cap);
            wchar_t status[128]{};
            swprintf_s(status, 128, L"%ls · %u iconos · Página %u de %u", categories[s->category_index], n,
                       s->page + 1, studio::icon_catalog::page_count(n, s->compare));
            c.text({px(8), px(78), px(400), px(104)}, status, font.get(), t.text);
            if (s->selected != ~0u)
                c.text({px(400), px(78), r.right - px(8), px(104)}, identifier(*s, s->selected).c_str(),
                       font.get(), t.muted,
                       DT_RIGHT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS | DT_NOPREFIX);
            if (s->compare) {
                int labelw = px(166),
                    cw = std::max(px(48), (static_cast<int>(r.right) - labelw - px(16)) / 8);
                int x0 = px(8) + labelw;
                for (int j = 0; j < 8; ++j) {
                    wchar_t size_label[20]{};
                    swprintf_s(size_label, 20, L"%d px", studio::icon_catalog::sizes[j]);
                    c.text({x0 + j * cw, px(110), x0 + (j + 1) * cw, px(136)}, size_label, font.get(),
                           t.muted, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
                }
                for (unsigned j = first; j < last; ++j) {
                    int y = px(138 + static_cast<int>(j - first) * 70);
                    if (ids[j] == s->selected)
                        fill(dc, {px(8), y, r.right - px(8), y + px(66)}, t.selected);
                    c.text({px(8), y, x0 - px(4), y + px(66)}, label(*s, ids[j]), font.get(), t.text,
                           DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS | DT_NOPREFIX);
                    for (int k = 0; k < 8; ++k)
                        icon(*s, dc, x0 + k * cw + cw / 2, y + px(33), px(studio::icon_catalog::sizes[k]),
                             ids[j], ink, ids[j] == s->selected ? t.selected : t.background);
                    fill(dc, {px(8), y + px(67), r.right - px(8), y + px(67) + 1}, t.border);
                }
            } else {
                int cw = std::max(px(100), (static_cast<int>(r.right) - px(16)) / 6);
                for (unsigned j = first; j < last; ++j) {
                    unsigned k = j - first;
                    int x = px(8) + static_cast<int>(k % 6) * cw, y = px(118 + static_cast<int>(k / 6) * 88);
                    if (ids[j] == s->selected)
                        fill(dc, {x + 1, y, x + cw - 1, y + px(85)}, t.selected);
                    icon(*s, dc, x + cw / 2, y + px(22), px(32), ids[j], ink,
                         ids[j] == s->selected ? t.selected : t.background);
                    c.text({x + px(3), y + px(44), x + cw - px(3), y + px(84)}, label(*s, ids[j]), font.get(),
                           t.text, DT_CENTER | DT_WORDBREAK | DT_NOPREFIX);
                }
            }
        });
        return 0;
    }
    case WM_ERASEBKGND:
        return 1;
    case WM_DESTROY:
        return 0;
    }
    return DefWindowProcW(h, m, w, l);
}
}

studio::PagePtr studio::icons(HWND parent) {
    return make_page<State>(parent, L"GDIEngine.Catalog", proc, L"Iconos");
}
