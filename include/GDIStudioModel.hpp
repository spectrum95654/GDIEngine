#pragma once
#include "GDIVisualModels.hpp"
#include "GDIGridModel.hpp"

namespace gdi_engine {
inline constexpr unsigned design_zoom_levels[] = {50, 75, 100, 125, 150, 200};

inline constexpr unsigned design_zoom_dpi(unsigned dpi, unsigned percent) noexcept {
    return std::clamp((std::clamp(dpi, 48u, 768u) * std::clamp(percent, 50u, 200u) + 50u) / 100u, 48u, 768u);
}

struct DesignNode {
    unsigned id = 0;
    int kind = 0;
    Box bounds{};
    std::wstring text;
    int value = 50;
    unsigned group = 0, anchors = AnchorLeft | AnchorTop;
    int glyph = -1;
    unsigned parent = 0;
    int slot = 0;
};

inline constexpr const wchar_t *design_kinds[] = {L"Button",
                                                  L"Toggle",
                                                  L"Slider",
                                                  L"Input",
                                                  L"Progress",
                                                  L"Label",
                                                  L"Segmented",
                                                  L"Radio",
                                                  L"Dropdown",
                                                  L"RangeSlider",
                                                  L"Navigation",
                                                  L"MultiSelect",
                                                  L"Shortcut",
                                                  L"SearchInput",
                                                  L"PasswordInput",
                                                  L"TagInput",
                                                  L"Tabs",
                                                  L"SplitButton",
                                                  L"Toolbar",
                                                  L"NumericInput",
                                                  L"Expandable",
                                                  L"ProgressRing",
                                                  L"ProgressSemi",
                                                  L"ProgressVertical",
                                                  L"ProgressSegments",
                                                  L"ColorPalette",
                                                  L"Grid",
                                                  L"CurveEditor",
                                                  L"AreaChart",
                                                  L"RingChart",
                                                  L"PieChart",
                                                  L"Gauge",
                                                  L"GaugeSemi",
                                                  L"Radar",
                                                  L"Heatmap",
                                                  L"StackedBars",
                                                  L"Histogram",
                                                  L"Sparkline",
                                                  L"BarChart",
                                                  L"HorizontalBars",
                                                  L"SeriesChart",
                                                  L"Loading",
                                                  L"StatusBadge",
                                                  L"CapacitySegments",
                                                  L"EmptyState",
                                                  L"Breadcrumb",
                                                  L"Timeline",
                                                  L"NotificationCenter",
                                                  L"ComparisonBar",
                                                  L"InfoCard",
                                                  L"Card",
                                                  L"TechnicalPanel",
                                                  L"StateIndicator",
                                                  L"Notice",
                                                  L"ListRow",
                                                  L"ListIcon",
                                                  L"TreeView",
                                                  L"PropertyGrid",
                                                  L"RotaryKnob",
                                                  L"ScatterChart",
                                                  L"PolarChart",
                                                  L"DatePicker",
                                                  L"TimePicker",
                                                  L"CheckBox",
                                                  L"GroupBox",
                                                  L"SplitPanel",
                                                  L"ScrollPanel",
                                                  L"Accordion",
                                                  L"Calendar",
                                                  L"DateRange"};
inline constexpr int design_kind_count = sizeof(design_kinds) / sizeof(design_kinds[0]);
inline constexpr int design_group_size = 7,
                     design_group_count = (design_kind_count + design_group_size - 1) / design_group_size;
inline constexpr const wchar_t *design_groups[] = {L"Controles básicos",   L"Selección y navegación",
                                                   L"Entradas y acciones", L"Progreso, color y datos",
                                                   L"Gráficos I",          L"Gráficos II",
                                                   L"Estado e historial",  L"Tarjetas y listas",
                                                   L"Controles técnicos",  L"Contenedores y fechas"};
static_assert(sizeof(design_groups) / sizeof(design_groups[0]) == design_group_count);

// Shared native-resolution preview height, in DIP (not a scaled bitmap).
inline constexpr int design_demo_height(int kind) noexcept {
    if (kind >= 64 && kind <= 68)
        return 120;
    if (kind == 69)
        return 68;
    if (kind == 10 || kind == 21 || kind == 22 || kind == 23 || kind == 27 || (kind >= 28 && kind <= 40) ||
        kind == 56 || kind == 57 || kind == 58 || kind == 59 || kind == 60)
        return 120;
    if (kind == 15 || kind == 20 || kind == 26 || kind == 44 || kind == 46 || kind == 47 || kind == 48 ||
        kind == 49 || kind == 50 || kind == 51 || kind == 53 || kind == 54)
        return 104;
    if (kind == 41 || kind == 55)
        return 64;
    return 32;
}

inline bool design_container_kind(int kind) noexcept {
    return kind >= 64 && kind <= 67;
}

// The initial logical panel extents match the native container layout at 96 DPI.
inline Box design_content_extent(const DesignNode &n, int slot) noexcept {
    if (!design_container_kind(n.kind) || slot < 0 || slot > 1 || (slot && n.kind != 65 && n.kind != 67))
        return {};
    auto w = n.bounds.width, h = n.bounds.height;
    if (w < 16 || h < 16 || w > 4096 || h > 4096)
        return {};
    switch (n.kind) {
    case 64:
        return {0, 0, std::max(1, w - 8), std::max(1, h - 27)};
    case 65: {
        int available = std::max(0, w - 8), a = split_extent(available, 8, 24, 24, 500);
        return {0, 0, slot ? std::max(1, available - 8 - a) : std::max(1, a), std::max(1, h - 8)};
    }
    case 66:
        return {0, 0, std::max(1, w - (h < 260 ? 14 : 0)), std::max(h, 260)};
    case 67:
        return {0, 0, std::max(1, w - 8), std::max(1, h - 72)};
    default:
        return {};
    }
}

struct DesignDocument {
    std::vector<DesignNode> nodes;
    unsigned next = 100;
    int width = 400, height = 300;

    const DesignNode *find(unsigned id) const noexcept {
        for (const auto &n : nodes)
            if (n.id == id)
                return &n;
        return nullptr;
    }

    DesignNode *find(unsigned id) noexcept {
        for (auto &n : nodes)
            if (n.id == id)
                return &n;
        return nullptr;
    }

    Box extent(unsigned parent = 0, int slot = 0) const noexcept {
        if (!parent)
            return slot == 0 ? Box{0, 0, width, height} : Box{};
        auto n = find(parent);
        return n ? design_content_extent(*n, slot) : Box{};
    }

    bool descendant(unsigned id, unsigned ancestor) const noexcept {
        if (!ancestor)
            return false;
        for (std::size_t step = 0; id && step <= nodes.size(); ++step) {
            auto n = find(id);
            if (!n)
                return false;
            if (n->parent == ancestor)
                return true;
            id = n->parent;
        }
        return false;
    }

    bool valid(const DesignNode &n) const noexcept {
        auto area = extent(n.parent, n.slot);
        return n.id >= 100 && n.id <= 65535 && n.kind >= 0 && n.kind < design_kind_count &&
               n.parent != n.id && (!n.parent || !descendant(n.parent, n.id)) && n.bounds.x >= 0 &&
               n.bounds.y >= 0 && n.bounds.width >= 16 && n.bounds.height >= 16 &&
               std::int64_t(n.bounds.x) + n.bounds.width <= area.width &&
               std::int64_t(n.bounds.y) + n.bounds.height <= area.height && n.text.size() <= 512 &&
               n.value >= 0 && n.value <= 100 && n.group <= 65535 && n.anchors <= 15 && n.glyph >= -1 &&
               n.glyph <= 1023;
    }

    bool valid_all() const noexcept {
        if (width < 32 || height < 32 || width > 4096 || height > 4096 || nodes.size() > 256)
            return false;
        for (std::size_t i = 0; i < nodes.size(); ++i) {
            if (!valid(nodes[i]))
                return false;
            for (std::size_t j = 0; j < i; ++j)
                if (nodes[i].id == nodes[j].id)
                    return false;
        }
        return true;
    }

    unsigned add(int kind, Box b, std::wstring text, unsigned parent = 0, int slot = 0) {
        if (nodes.size() >= 256 || next > 65535 || find(next))
            return 0;
        DesignNode n{next, kind, b, std::move(text), 50};
        n.parent = parent;
        n.slot = slot;
        if (!valid(n))
            return 0;
        nodes.push_back(std::move(n));
        return next++;
    }

    bool erase(unsigned id) {
        if (!find(id))
            return false;
        std::vector<unsigned> remove;
        for (auto &n : nodes)
            if (n.id == id || descendant(n.id, id))
                remove.push_back(n.id);
        nodes.erase(std::remove_if(nodes.begin(), nodes.end(),
                                   [&](auto &n) {
                                       return std::find(remove.begin(), remove.end(), n.id) != remove.end();
                                   }),
                    nodes.end());
        return true;
    }

    Box fit(Box b, int snap = 4, unsigned parent = 0, int slot = 0) const noexcept {
        auto area = extent(parent, slot);
        if (area.width < 16 || area.height < 16)
            return {};
        snap = std::clamp(snap, 1, 64);
        auto q = [snap](int v) {
            return int(std::clamp<std::int64_t>((std::int64_t(v) + snap / 2) / snap * snap, 0, 4096));
        };
        b.width = std::clamp(q(b.width), 16, area.width);
        b.height = std::clamp(q(b.height), 16, area.height);
        b.x = std::clamp(q(b.x), 0, area.width - b.width);
        b.y = std::clamp(q(b.y), 0, area.height - b.height);
        return b;
    }

    bool reparent(unsigned id, unsigned parent, int slot = 0) {
        auto n = find(id);
        if (!n || parent == id || descendant(parent, id))
            return false;
        auto candidate = *n;
        candidate.parent = parent;
        candidate.slot = slot;
        auto area = extent(parent, slot);
        if (candidate.bounds.width > area.width || candidate.bounds.height > area.height)
            return false;
        candidate.bounds.x = std::clamp(candidate.bounds.x, 0, area.width - candidate.bounds.width);
        candidate.bounds.y = std::clamp(candidate.bounds.y, 0, area.height - candidate.bounds.height);
        if (!valid(candidate))
            return false;
        *n = std::move(candidate);
        return true;
    }

    unsigned depth(unsigned id) const noexcept {
        unsigned d = 0;
        for (auto n = find(id); n && n->parent && d < nodes.size(); n = find(n->parent))
            ++d;
        return d;
    }

    // Stable traversal: a container always precedes its children, while siblings
    // retain the original Z order. No persisted auxiliary index.
    std::vector<const DesignNode *> ordered() const {
        std::vector<const DesignNode *> result;
        result.reserve(nodes.size());
        auto visit = [&](auto &&self, unsigned parent) -> void {
            for (auto &n : nodes)
                if (n.parent == parent) {
                    result.push_back(&n);
                    self(self, n.id);
                }
        };
        if (valid_all())
            visit(visit, 0);
        return result;
    }
};

inline std::wstring save_design(const DesignDocument &d) {
    std::wostringstream s;
    s.imbue(std::locale::classic());
    s << L"GDI-DESIGN 3 " << d.width << L' ' << d.height << L' ' << d.nodes.size() << L'\n';
    for (const auto &n : d.nodes)
        s << n.id << L' ' << n.kind << L' ' << n.bounds.x << L' ' << n.bounds.y << L' ' << n.bounds.width
          << L' ' << n.bounds.height << L' ' << n.value << L' ' << n.group << L' ' << n.anchors << L' '
          << n.glyph << L' ' << n.parent << L' ' << n.slot << L' ' << std::quoted(n.text) << L'\n';
    return s.str();
}

inline bool load_design(const std::wstring &text, DesignDocument &out) {
    if (text.size() > 200000)
        return false;
    std::wistringstream s(text);
    s.imbue(std::locale::classic());
    std::wstring magic;
    int version;
    std::size_t count;
    DesignDocument d;
    if (!(s >> magic >> version >> d.width >> d.height >> count) || magic != L"GDI-DESIGN" ||
        (version < 1 || version > 3) || d.width < 32 || d.width > 4096 || d.height < 32 || d.height > 4096 ||
        count > 256)
        return false;
    for (std::size_t i = 0; i < count; ++i) {
        DesignNode n;
        if (!(s >> n.id >> n.kind >> n.bounds.x >> n.bounds.y >> n.bounds.width >> n.bounds.height >>
              n.value))
            return false;
        if (version >= 2 && !(s >> n.group >> n.anchors >> n.glyph))
            return false;
        if (version >= 3 && !(s >> n.parent >> n.slot))
            return false;
        if (!(s >> std::quoted(n.text)) || n.id > 65535 || d.find(n.id))
            return false;
        d.next = std::max(d.next, n.id + 1);
        d.nodes.push_back(std::move(n));
    }
    s >> std::ws;
    if (!s.eof() || !d.valid_all())
        return false;
    out = std::move(d);
    return true;
}

class DesignHistory {
    std::vector<DesignDocument> undo_, redo_;

public:
    void record(const DesignDocument &d) {
        if (undo_.size() >= 64)
            undo_.erase(undo_.begin());
        undo_.push_back(d);
        redo_.clear();
    }

    bool undo(DesignDocument &d) {
        if (undo_.empty())
            return false;
        redo_.push_back(d);
        d = std::move(undo_.back());
        undo_.pop_back();
        return true;
    }

    bool redo(DesignDocument &d) {
        if (redo_.empty())
            return false;
        undo_.push_back(d);
        d = std::move(redo_.back());
        redo_.pop_back();
        return true;
    }
};

inline std::wstring cpp_literal(const std::wstring &text) {
    std::wstring r = L"L\"";
    for (wchar_t c : text) {
        if (c == L'\\' || c == L'"') {
            r += L'\\';
            r += c;
        } else if (c == L'\n')
            r += L"\\n";
        else if (c == L'\r')
            r += L"\\r";
        else if (c == L'\t')
            r += L"\\t";
        else if (c < 32)
            r += L' ';
        else
            r += c;
    }
    return r + L'"';
}

inline std::wstring export_design_cpp(const DesignDocument &d) {
    std::wostringstream s;
    s << L"// Generated by GDIStudio. Save as UTF-8, compile with /utf-8.\n#include \"GDIControls.hpp\"\n#include \"GDIWidgets.hpp\"\n#include \"GDIAction.hpp\"\n#include \"GDIInput.hpp\"\n#include \"GDIPopup.hpp\"\n";
    if (std::any_of(d.nodes.begin(), d.nodes.end(), [](const auto &n) { return n.kind >= 14; }))
        s << L"#include \"GDIStudioComponents.hpp\"\n";
    s << L"using namespace gdi_engine;\nvoid build_interface(HWND root, HFONT font=nullptr) {\n const auto dpi=window_dpi(root);\n HWND h=nullptr;\n";
    for (auto node : d.ordered()) {
        const auto &n = *node;
        auto t = cpp_literal(n.text);
        s << L" HWND node_" << n.id << L"=nullptr; { HWND parent=";
        if (n.parent)
            s << L"studio_container_content(node_" << n.parent << L"," << n.slot << L")";
        else
            s << L"root";
        s << L"; if(parent) { h=";
        switch (n.kind) {
        case 0:
            s << L"create_action_button(parent," << n.id << L"," << t << L")";
            break;
        case 1:
            s << L"create_toggle(parent," << n.id << L"," << t << L"," << (n.value >= 50 ? L"true" : L"false")
              << L")";
            break;
        case 2:
            s << L"create_slider(parent," << n.id << L",0,100," << n.value << L")";
            break;
        case 3:
            s << L"create_input(parent," << n.id << L"," << t << L")";
            break;
        case 4:
            s << L"create_progress(parent," << n.id << L",0,100," << n.value << L")";
            break;
        case 5:
            s << L"CreateWindowW(L\"STATIC\"," << t << L",WS_CHILD|WS_VISIBLE,0,0,1,1,parent,(HMENU)(INT_PTR)"
              << n.id << L",GetModuleHandleW(nullptr),nullptr)";
            break;
        case 7:
            s << L"create_radio(parent," << n.id << L"," << t << L",true,"
              << (n.value >= 50 ? L"true" : L"false") << L")";
            break;
        case 9:
            s << L"create_range_slider(parent," << n.id << L",{0,100," << n.value << L",100,1})";
            break;
        case 12:
            s << L"create_shortcut_input(parent," << n.id << L",{0,0})";
            break;
        case 13:
            s << L"create_search_input(parent," << n.id << L"," << t << L")";
            break;
        case 64:
        case 65:
        case 66:
        case 67:
            s << L"create_studio_container(parent," << n.id << L",static_cast<StudioContainer>("
              << (n.kind - 64) << L")," << t << L")";
            break;
        default:
            if (n.kind >= 14)
                s << L"create_design_component(parent," << n.id << L"," << n.kind << L"," << t << L","
                  << n.value << L")";
            else
                s << L"nullptr";
            break;
        }
        s << L";\n";
        if (n.kind == 6 || n.kind == 8 || n.kind == 10 || n.kind == 11) {
            const wchar_t *factory = n.kind == 6    ? L"create_segmented"
                                     : n.kind == 8  ? L"create_dropdown"
                                     : n.kind == 10 ? L"create_navigation"
                                                    : L"create_multi_dropdown";
            s << L" { const wchar_t* items[]={" << t << L",L\"B\",L\"C\"}; h=" << factory << L"(parent,"
              << n.id << L",items,3";
            if (n.kind != 11)
                s << L",0";
            s << L"); }\n";
        }
        if (n.kind == 0 && n.glyph >= 0)
            s << L" if(h && " << n.glyph
              << L" < static_cast<int>(Glyph::Count)){ ActionPresentation p; p.custom_glyph=static_cast<Glyph>("
              << n.glyph << L"); set_action_presentation(h,p); }\n";
        s << L" if(h && font) SendMessageW(h,WM_SETFONT,(WPARAM)font,FALSE);\n";
        s << L" if(h) SetWindowPos(h,HWND_TOP,0,0,0,0,SWP_NOMOVE|SWP_NOSIZE|SWP_NOACTIVATE);\n";
        s << L" if(h) place(h,scale(" << n.bounds.x << L",dpi),scale(" << n.bounds.y << L",dpi),scale("
          << n.bounds.width << L",dpi),scale(" << n.bounds.height << L",dpi));\n";
        if (n.parent) {
            auto area = d.extent(n.parent, n.slot);
            s << L" if(h) studio_container_anchor(node_" << n.parent << L"," << n.slot << L",h,{"
              << n.bounds.x << L"," << n.bounds.y << L"," << n.bounds.width << L"," << n.bounds.height
              << L"},{0,0," << area.width << L"," << area.height << L"}," << n.anchors << L");\n";
        }
        s << L" node_" << n.id << L"=h; } }\n";
    }
    s << L"}\n";
    return s.str();
}
}
