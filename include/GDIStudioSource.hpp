#pragma once
// Development-only, byte-preserving source assistant. Not a C++ compiler.
#include "GDIStudioModel.hpp"
#include "GDIComponentCatalog.hpp"
#include <array>
#include <charconv>
#include <cctype>
#include <string_view>
#include <set>
#include <map>
#include <cwctype>
#include <stdexcept>

namespace gdi_engine::source_studio {
struct Span {
    size_t begin{}, end{};
};

struct Token {
    std::string_view text;
    Span span;
    unsigned scope{};
    bool conditional = false;
};

inline bool ident(std::string_view s) {
    if (s.empty() || !(std::isalpha(static_cast<unsigned char>(s[0])) || s[0] == '_'))
        return false;
    for (char c : s)
        if (!(std::isalnum(static_cast<unsigned char>(c)) || c == '_'))
            return false;
    return true;
}

inline std::vector<Token> lex(std::string_view s) {
    std::vector<Token> out;
    std::vector<unsigned> scopes{0};
    unsigned next = 1;
    int conditional = 0;
    bool line_start = true;
    size_t i = s.substr(0, 3) == "\xef\xbb\xbf" ? 3 : 0;
    while (i < s.size()) {
        size_t a = i;
        char c = s[i];
        if (c == '\n') {
            line_start = true;
            ++i;
            continue;
        }
        if (std::isspace(static_cast<unsigned char>(c))) {
            ++i;
            continue;
        }
        if (line_start && c == '#') {
            size_t d = i + 1;
            while (d < s.size() && (s[d] == ' ' || s[d] == '\t'))
                ++d;
            size_t e = d;
            while (e < s.size() && std::isalpha(static_cast<unsigned char>(s[e])))
                ++e;
            auto directive = s.substr(d, e - d);
            if (directive == "if" || directive == "ifdef" || directive == "ifndef")
                ++conditional;
            else if (directive == "endif")
                conditional = std::max(0, conditional - 1);
            do {
                auto newline_pos = s.find('\n', i);
                if (newline_pos == s.npos) {
                    i = s.size();
                    break;
                }
                i = newline_pos + 1;
                if (newline_pos && s[newline_pos - 1] == '\r')
                    --newline_pos;
                if (!newline_pos || s[newline_pos - 1] != '\\')
                    break;
            } while (i < s.size());
            line_start = true;
            continue;
        }
        line_start = false;
        if (s.substr(i, 2) == "//") {
            do {
                auto e = s.find('\n', i);
                if (e == s.npos) {
                    i = s.size();
                    break;
                }
                i = e;
                auto k = e;
                if (k && s[k - 1] == '\r')
                    --k;
                if (!k || s[k - 1] != '\\')
                    break;
                ++i;
            } while (i < s.size());
            continue;
        }
        if (s.substr(i, 2) == "/*") {
            auto e = s.find("*/", i + 2);
            if (e == s.npos)
                throw std::runtime_error("comment");
            i = e + 2;
            line_start = false;
            continue;
        }
        size_t quote = i;
        for (auto pre : {std::string_view("u8R"), std::string_view("LR"), std::string_view("uR"),
                         std::string_view("UR"), std::string_view("R"), std::string_view("u8"),
                         std::string_view("L"), std::string_view("u"), std::string_view("U")})
            if (s.substr(i, pre.size()) == pre && i + pre.size() < s.size() &&
                (s[i + pre.size()] == '"' || s[i + pre.size()] == '\'')) {
                quote = i + pre.size();
                break;
            }
        if (s[quote] == '"' || s[quote] == '\'') {
            if (quote > i && s[quote - 1] == 'R' && s[quote] == '"') {
                auto p = s.find('(', quote + 1);
                if (p == s.npos || p - quote > 17)
                    throw std::runtime_error("raw string");
                std::string close = ")" + std::string(s.substr(quote + 1, p - quote - 1)) + "\"";
                auto e = s.find(close, p + 1);
                if (e == s.npos)
                    throw std::runtime_error("raw string");
                i = e + close.size();
            } else {
                char q = s[quote];
                i = quote + 1;
                bool closed = false;
                while (i < s.size()) {
                    if (s[i] == '\\') {
                        i = std::min(i + 2, s.size());
                        continue;
                    }
                    if (s[i++] == q) {
                        closed = true;
                        break;
                    }
                }
                if (!closed)
                    throw std::runtime_error("string");
            }
        } else if (std::isalnum(static_cast<unsigned char>(c)) || c == '_') {
            ++i;
            while (i < s.size() && (std::isalnum(static_cast<unsigned char>(s[i])) || s[i] == '_'))
                ++i;
        } else {
            ++i;
            if (s.substr(a, 2) == "::" || s.substr(a, 2) == "->" || s.substr(a, 2) == "==" ||
                s.substr(a, 2) == "++" || s.substr(a, 2) == "--" || s.substr(a, 2) == "+=" ||
                s.substr(a, 2) == "-=")
                ++i;
        }
        if (c == '}') {
            if (scopes.size() == 1)
                throw std::runtime_error("scope");
            scopes.pop_back();
        }
        out.push_back({s.substr(a, i - a), {a, i}, scopes.back(), conditional > 0});
        if (c == '{')
            scopes.push_back(next++);
    }
    if (scopes.size() != 1)
        throw std::runtime_error("scope");
    return out;
}

using Arg = std::pair<size_t, size_t>;

inline bool args(const std::vector<Token> &t, size_t open, std::vector<Arg> &a, size_t &end) {
    if (open >= t.size() || t[open].text != "(")
        return false;
    std::vector<std::string_view> stack;
    size_t start = open + 1;
    for (size_t j = start; j < t.size(); ++j) {
        auto x = t[j].text;
        if (x == "(" || x == "{" || x == "[")
            stack.push_back(x);
        else if (x == ")" || x == "}" || x == "]") {
            if (stack.empty()) {
                if (x != ")")
                    return false;
                if (j > start)
                    a.push_back({start, j});
                end = j;
                return true;
            }
            if ((x == ")" && stack.back() != "(") || (x == "}" && stack.back() != "{") ||
                (x == "]" && stack.back() != "["))
                return false;
            stack.pop_back();
        } else if (x == "," && stack.empty()) {
            if (j == start)
                return false;
            a.push_back({start, j});
            start = j + 1;
        }
    }
    return false;
}

inline bool integer(const std::vector<Token> &t, Arg a, int &n, Span &sp) {
    auto [i, j] = a;
    if (j != i + 1)
        return false;
    auto x = t[i].text;
    if (x.empty() || (x.size() > 1 && x[0] == '0'))
        return false;
    auto r = std::from_chars(x.data(), x.data() + x.size(), n);
    if (r.ec != std::errc{} || r.ptr != x.data() + x.size() || n < 0 || n > 8192)
        return false;
    sp = t[i].span;
    return true;
}

inline bool coordinate(const std::vector<Token> &t, Arg a, int &n, Span &sp, bool &logical) {
    auto [i, j] = a;
    logical = false;
    if (integer(t, a, n, sp))
        return true;
    if (j == i + 6 && t[i].text == "scale" && t[i + 1].text == "(" && t[i + 3].text == "," &&
        ident(t[i + 4].text) && t[i + 5].text == ")") {
        logical = true;
        return integer(t, {i + 2, i + 3}, n, sp);
    }
    return false;
}

inline std::wstring wide_ascii(std::string_view x) {
    return {x.begin(), x.end()};
}

inline int factory_kind(std::string_view x) {
    static constexpr std::pair<std::string_view, int> map[] = {
        {"create_action_button", 0},   {"create_toggle", 1},        {"create_slider", 2},
        {"create_input", 3},           {"create_progress", 4},      {"create_segmented", 6},
        {"create_radio", 7},           {"create_dropdown", 8},      {"create_rounded_dropdown", 8},
        {"create_range_slider", 9},    {"create_navigation", 10},   {"create_multi_dropdown", 11},
        {"create_shortcut_input", 12}, {"create_search_input", 13}, {"create_password_input", 14},
        {"create_tag_input", 15},      {"create_tabs", 16},         {"create_split_button", 17},
        {"create_toolbar", 18},        {"create_expandable", 20},   {"create_color_palette", 25},
        {"create_grid", 26},           {"create_curve_editor", 27}, {"create_rotary", 58},
        {"create_date_picker", 61},    {"create_time_picker", 62},  {"create_calendar", 68},
        {"create_date_range", 69}};
    for (auto p : map)
        if (p.first == x)
            return p.second;
    return -1;
}

inline int paint_kind(std::string_view x) {
    static constexpr std::pair<std::string_view, int> map[] = {{"area_chart", 28},
                                                               {"circular_chart", 29},
                                                               {"gauge_chart", 31},
                                                               {"radar_chart", 33},
                                                               {"heatmap_chart", 34},
                                                               {"stacked_chart", 35},
                                                               {"histogram_chart", 36},
                                                               {"sparkline", 37},
                                                               {"bar_chart", 38},
                                                               {"series_chart", 40},
                                                               {"temperature_chart", 40},
                                                               {"paint_loading_indicator", 41},
                                                               {"paint_status_badge", 42},
                                                               {"paint_segmented_capacity", 43},
                                                               {"paint_empty_state", 44},
                                                               {"paint_breadcrumb", 45},
                                                               {"paint_timeline", 46},
                                                               {"paint_notification_center", 47},
                                                               {"paint_comparison_bar", 48},
                                                               {"paint_info_card", 49},
                                                               {"paint_card", 50},
                                                               {"paint_active_card", 50},
                                                               {"paint_predator_active_card", 50},
                                                               {"paint_technical_panel", 51},
                                                               {"paint_state_indicator", 52},
                                                               {"paint_notice", 53},
                                                               {"paint_list_row", 54},
                                                               {"scatter_chart", 59},
                                                               {"scientific_chart", 59},
                                                               {"polar_chart", 60}};
    for (auto p : map)
        if (p.first == x)
            return p.second;
    return -1;
}

struct Node {
    std::string name, parent, label, api;
    int kind{}, value = 50;
    Box bounds{};
    std::array<Span, 4> ranges{};
    unsigned scope{};
    bool editable = false, logical = false, rect_edges = false;
    bool estimated = false, source_conditional = false;
    size_t line = 0, source_pos = 0;
};

struct Patch {
    Span span;
    std::string value;
};

inline bool writable_field(const Node &n, int field) {
    return n.editable && field >= 0 && field < 4 && n.ranges[field].end > n.ranges[field].begin;
}

inline std::array<int, 4> source_values(const Node &n, Box b) {
    return {b.x, b.y, b.width + (n.rect_edges ? b.x : 0), b.height + (n.rect_edges ? b.y : 0)};
}

inline bool box_equal(Box a, Box b) {
    return a.x == b.x && a.y == b.y && a.width == b.width && a.height == b.height;
}

inline bool valid_box(Box b) {
    return b.x >= 0 && b.y >= 0 && b.width >= 1 && b.height >= 1 && b.x + b.width <= 8192 &&
           b.y + b.height <= 8192;
}

inline std::string apply_patches(std::string source, std::vector<Patch> p) {
    std::sort(p.begin(), p.end(), [](auto &a, auto &b) { return a.span.begin > b.span.begin; });
    size_t limit = source.size();
    for (auto &x : p) {
        if (x.span.end > limit || x.span.begin > x.span.end)
            throw std::runtime_error("overlapping edit");
        source.replace(x.span.begin, x.span.end - x.span.begin, x.value);
        limit = x.span.begin;
    }
    return source;
}

// Supplement the strict recognizer with source-local layout idioms. Never execute C++.
inline std::string compact(const std::vector<Token> &t, Arg a) {
    std::string s;
    for (size_t i = a.first; i < a.second; ++i)
        s += t[i].text;
    return s;
}

inline bool is_path(const std::vector<Token> &t, Arg a) {
    auto [i, j] = a;
    if (i >= j || !ident(t[i++].text))
        return false;
    while (i < j) {
        if ((t[i].text == "." || t[i].text == "->" || t[i].text == "::") && i + 1 < j &&
            ident(t[i + 1].text)) {
            i += 2;
            continue;
        }
        if (t[i].text == "[" && i + 2 < j && t[i + 2].text == "]" &&
            (ident(t[i + 1].text) || std::isdigit(static_cast<unsigned char>(t[i + 1].text[0])))) {
            i += 3;
            continue;
        }
        return false;
    }
    return true;
}

inline std::string string_label(const std::vector<Token> &t, Arg a) {
    if (a.second != a.first + 1)
        return {};
    auto v = t[a.first].text;
    if (v.size() >= 3 && v.substr(0, 2) == "L\"" && v.back() == '"' && v.find('\\') == v.npos)
        return std::string(v.substr(2, v.size() - 3));
    return {};
}

inline int win_kind(std::string_view x) {
    if (x == "L\"STATIC\"")
        return 5;
    if (x == "L\"BUTTON\"")
        return 0;
    if (x == "L\"EDIT\"")
        return 3;
    if (x == "L\"COMBOBOX\"")
        return 8;
    if (x == "TRACKBAR_CLASSW")
        return 2;
    return -1;
}

inline bool safe_wrapper_signature(
    std::string_view source,
    std::string_view name) { // exact source-local forwarding patterns, not name-only heuristics
    if (name == "label")
        return source.find(
                   "label(constwchar_t*t,intx,inty,intw,inth=20,DWORDstyle=0){returnadd(L\"STATIC\",t,style,x,y,w,h);}") !=
               source.npos;
    if (name == "combo")
        return source.find(
                   "combo(intid,intx,inty,intw){returnadd(L\"COMBOBOX\",L\"\",CBS_DROPDOWNLIST|WS_TABSTOP,x,y,w,30,id);}") !=
               source.npos;
    if (name == "button")
        return source.find("button(constwchar_t*t,intid,intx,inty,intw,") != source.npos &&
               source.find("place(control,px(x),px(y),px(w),px(h));") != source.npos;
    if (name == "progress")
        return source.find("progress(intid,intx,inty,intw,inth,boolgreen=false)") != source.npos &&
               source.find("place(control,px(x),px(y),px(w),px(h));") != source.npos;
    if (name == "add")
        return (source.find(
                    "add(constwchar_t*cls,constwchar_t*t,DWORDstyle,intx,inty,intwidth,intht,intid=0)") !=
                    source.npos &&
                source.find("px(x),px(y),px(width),px(ht),panel") != source.npos) ||
               (source.find(
                    "add(constwchar_t*cls,constwchar_t*txt,DWORDstyle,intx,inty,intw,inth,intid=0)") !=
                    source.npos &&
                source.find("px(x),px(y),px(w),px(h),panel") != source.npos);
    if (name == "control")
        return source.find(
                   "control(constwchar_t*cls,constwchar_t*text,DWORDstyle,intx,inty,intw,intht,intid=0,boolbold=false)") !=
                   source.npos &&
               source.find("px(x),px(top+y),px(w),px(ht),parent") != source.npos;
    if (name == "p")
        return source.find(
                   "autop=[&](intid,intx,inty,intw,inth=24){if(autoc=GetDlgItem(page,id))place(c,px(x),px(y),px(w),px(h));};") !=
               source.npos;
    return false;
}

inline void supplement(const std::vector<Token> &t, std::vector<Node> &nodes, std::string_view original) {
    const auto source = compact(t, {0, t.size()});
    std::map<unsigned, unsigned> parents;
    for (size_t i = 0; i + 1 < t.size(); ++i)
        if (t[i].text == "{" && t[i + 1].scope != t[i].scope)
            parents.emplace(t[i + 1].scope, t[i].scope);
    auto in_scope = [&](unsigned child, unsigned ancestor) {
        for (size_t step = 0; step <= parents.size(); ++step) {
            if (child == ancestor)
                return true;
            auto p = parents.find(child);
            if (p == parents.end())
                break;
            child = p->second;
        }
        return false;
    };
    auto wrapper_here = [&](size_t call) {
        auto name = t[call].text;
        size_t count = 0;
        for (size_t j = 1; j + 1 < t.size(); ++j) {
            if (t[j].text != name || !in_scope(t[call].scope, t[j].scope))
                continue;
            if (name == "p") {
                if (j < call && t[j - 1].text == "auto" && t[j + 1].text == "=")
                    ++count;
            } else if (t[j - 1].text == "HWND" && t[j + 1].text == "(") {
                std::vector<Arg> a;
                size_t e;
                if (args(t, j + 1, a, e) && e + 1 < t.size() && t[e + 1].text == "{")
                    ++count;
            }
        }
        return count == 1;
    };
    const bool px_local = source.find("returnMulDiv(n,dpi,96);") != source.npos ||
                          source.find("returnMulDiv(v,dpi,96);") != source.npos ||
                          source.find("returnscale(n,s.dpi);") != source.npos ||
                          source.find("returnscale(n,dpi);") != source.npos;
    auto seen = [&](size_t pos) {
        return std::any_of(nodes.begin(), nodes.end(), [&](const Node &n) { return n.source_pos == pos; });
    };
    auto add = [&](Node n) {
        if (nodes.size() < 256)
            nodes.push_back(std::move(n));
    };
    auto base = [&](size_t i, int k) {
        Node n;
        n.kind = k;
        n.api = t[i].text;
        n.source_pos = t[i].span.begin;
        n.source_conditional = t[i].conditional;
        n.scope = t[i].scope;
        n.name = n.api + " @" +
                 std::to_string(1 + std::count(original.begin(), original.begin() + n.source_pos, '\n'));
        n.parent = "Distribución local";
        n.bounds = {12, 12 + int(nodes.size() % 12) * 38, 220, design_demo_height(k)};
        n.estimated = true;
        return n;
    };
    auto assign = [&](size_t i) {
        size_t eq = i;
        if (i >= 2 && t[i - 1].text == "::" && t[i - 2].text == "gdi_engine")
            eq = i - 2;
        if (eq == 0 || t[eq - 1].text != "=")
            return std::string{};
        size_t end = eq - 1, start = end;
        while (start > 0) {
            auto x = t[start - 1].text;
            if (ident(x) || x == "." || x == "->" || x == "[" || x == "]" || x == "::" ||
                (!x.empty() && std::isdigit(static_cast<unsigned char>(x[0]))))
                --start;
            else
                break;
        }
        for (size_t a = start; a < end; ++a)
            if (is_path(t, {a, end}))
                return compact(t, {a, end});
        return std::string{};
    };
    auto geom = [&](Node &n, const std::vector<Arg> &a, size_t first, int def, bool raw) {
        int v[4]{};
        bool lg[4]{};
        bool exact = true, all = true;
        for (int j = 0; j < 4; ++j) {
            size_t k = first + j;
            if (k >= a.size()) {
                if (j == 3 && def > 0) {
                    v[j] = def;
                    lg[j] = raw;
                    continue;
                }
                all = false;
                break;
            }
            if (raw) {
                lg[j] = true;
                if (!integer(t, a[k], v[j], n.ranges[j]))
                    all = false;
            } else if (!coordinate(t, a[k], v[j], n.ranges[j], lg[j])) {
                auto [f, l] = a[k];
                if (px_local && l == f + 4 && t[f].text == "px" && t[f + 1].text == "(" &&
                    t[f + 3].text == ")" && integer(t, {f + 2, f + 3}, v[j], n.ranges[j]))
                    lg[j] = true;
                else
                    all = false;
            }
            if (!n.ranges[j].end)
                exact = false;
        }
        Box b{v[0], v[1], v[2], v[3]};
        if (all && valid_box(b) && lg[0] == lg[1] && lg[0] == lg[2] && lg[0] == lg[3]) {
            n.bounds = b;
            n.logical = lg[0];
            n.estimated = false;
            n.editable = exact;
        }
        return all && !n.estimated;
    };
    // Recognize direct factories assigned to fields or arrays. Layout in another scope is a sample only until matched unambiguously.
    for (size_t i = 0; i + 1 < t.size(); ++i) {
        int k = factory_kind(t[i].text);
        if (k < 0 || t[i + 1].text != "(" || seen(t[i].span.begin))
            continue;
        auto name = assign(i);
        if (name.empty())
            continue;
        std::vector<Arg> a;
        size_t end;
        if (!args(t, i + 1, a, end) || a.size() < 2)
            continue;
        Node n = base(i, k);
        n.name = name;
        n.parent = compact(t, a[0]);
        if (a.size() > 2 && (k == 0 || k == 1 || k == 3 || k == 7))
            n.label = string_label(t, a[2]);
        add(std::move(n));
    }
    // Preview a bounded, canonical factory loop (e.g. Predator cooling modes).
    // Multiple samples share a source expression, so never expose it as an individual edit.
    if (px_local) {
        std::vector<Node> expanded;
        for (auto &n : nodes) {
            if (!n.estimated || n.api != "create_action_button")
                continue;
            size_t i = 0;
            while (i < t.size() && t[i].span.begin != n.source_pos)
                ++i;
            if (i == t.size())
                continue;
            size_t body = 0;
            for (size_t j = 0; j < i; ++j)
                if (t[j].text == "{" && j + 1 < t.size() && t[j + 1].scope == n.scope)
                    body = j;
            if (body < 14)
                continue;
            // for ( int i = 0 ; i < N ; ++ i ) has 14 tokens before the body.
            bool found = false;
            int count = 0;
            std::string_view variable;
            for (size_t j = body > 20 ? body - 20 : 0; j < body; ++j) {
                if (t[j].text != "for" || j + 14 != body)
                    continue;
                if (t[j + 1].text != "(" || t[j + 2].text != "int" || !ident(t[j + 3].text) ||
                    t[j + 4].text != "=" || t[j + 5].text != "0" || t[j + 6].text != ";" ||
                    t[j + 7].text != t[j + 3].text || t[j + 8].text != "<" || t[j + 10].text != ";" ||
                    t[j + 11].text != "++" || t[j + 12].text != t[j + 3].text || t[j + 13].text != ")")
                    continue;
                Span sp;
                if (integer(t, {j + 9, j + 10}, count, sp) && count > 0 && count <= 16) {
                    variable = t[j + 3].text;
                    found = true;
                    break;
                }
            }
            if (!found)
                continue;
            // Only a local alias of the form auto c=field[i]=factory(...).
            if (body + 5 >= i || t[body + 1].text != "auto" || !ident(t[body + 2].text) ||
                t[body + 3].text != "=")
                continue;
            auto alias = t[body + 2].text;
            if (n.name.find("[" + std::string(variable) + "]") == n.name.npos)
                continue;
            std::vector<Arg> a;
            bool placed = false;
            for (size_t j = i + 1; j + 1 < t.size() && t[j].scope == n.scope; ++j) {
                if (t[j].text != "place" || t[j + 1].text != "(")
                    continue;
                std::vector<Arg> b;
                size_t close;
                if (args(t, j + 1, b, close) && b.size() == 5 && compact(t, b[0]) == alias) {
                    if (placed) {
                        placed = false;
                        break;
                    }
                    placed = true;
                    a = std::move(b);
                }
            }
            if (!placed)
                continue;
            auto number = [&](Arg x, int index, int &v) {
                auto [l, r] = x;
                if (r < l + 4 || t[l].text != "px" || t[l + 1].text != "(" || t[r - 1].text != ")")
                    return false;
                Span sp;
                if (integer(t, {l + 2, r - 1}, v, sp))
                    return true;
                int base = 0, step = 0;
                if (r == l + 8 && t[l + 3].text == "+" && t[l + 5].text == "*" && t[l + 6].text == variable &&
                    integer(t, {l + 2, l + 3}, base, sp) && integer(t, {l + 4, l + 5}, step, sp)) {
                    v = base + step * index;
                    return v <= 8192;
                }
                return false;
            };
            std::vector<Node> samples;
            for (int k = 0; k < count; ++k) {
                int v[4]{};
                bool ok = true;
                for (int j = 0; j < 4; ++j)
                    ok = number(a[j + 1], k, v[j]) && ok;
                Box b{v[0], v[1], v[2], v[3]};
                if (!ok || !valid_box(b)) {
                    samples.clear();
                    break;
                }
                Node sample = n;
                auto suffix = "[" + std::string(variable) + "]";
                sample.name.replace(sample.name.find(suffix), suffix.size(), "[" + std::to_string(k) + "]");
                sample.label = sample.name;
                std::vector<Arg> factory;
                size_t fe;
                if (args(t, i + 1, factory, fe) && factory.size() > 2) {
                    auto [q, z] = factory[2];
                    if (z == q + 4 && ident(t[q].text) && t[q + 1].text == "[" && t[q + 2].text == variable &&
                        t[q + 3].text == "]") {
                        for (size_t u = 0; u + 4 < body; ++u)
                            if (t[u].text == t[q].text && t[u + 1].text == "[" && t[u + 2].text == "]" &&
                                t[u + 3].text == "=" && t[u + 4].text == "{") {
                                size_t item = u + 5 + size_t(k) * 2;
                                if (item < body) {
                                    auto label = string_label(t, {item, item + 1});
                                    if (!label.empty())
                                        sample.label = std::move(label);
                                }
                                break;
                            }
                    }
                }
                sample.bounds = b;
                sample.logical = true;
                sample.estimated = false;
                sample.editable = false;
                sample.ranges = {};
                sample.parent = "Bucle de componentes (solo lectura)";
                samples.push_back(std::move(sample));
            }
            if (samples.size() == size_t(count) &&
                nodes.size() + expanded.size() + samples.size() - 1 <= 256) {
                n = std::move(samples[0]);
                for (size_t k = 1; k < samples.size(); ++k)
                    expanded.push_back(std::move(samples[k]));
            }
        }
        for (auto &n : expanded)
            nodes.push_back(std::move(n));
    }
    // Match explicit local layout helper calls. Only literal source ranges are writable.
    for (size_t i = 0; i + 1 < t.size(); ++i) {
        auto name = t[i].text;
        if (t[i + 1].text != "(" || seen(t[i].span.begin))
            continue;
        bool place_call = name == "place" || name == "MoveWindow";
        bool wrap = safe_wrapper_signature(source, name) && wrapper_here(i);
        if ((name == "label" || name == "combo") && !safe_wrapper_signature(source, "add"))
            wrap = false;
        if (!place_call && !wrap)
            continue;
        std::vector<Arg> a;
        size_t end;
        if (!args(t, i + 1, a, end) || end + 1 >= t.size() || t[end + 1].text != ";")
            continue;
        if (place_call) {
            if (a.size() != (name == "place" ? 5u : 6u) || !is_path(t, a[0]))
                continue;
            if (i && (t[i - 1].text == "." || t[i - 1].text == "->" ||
                      (t[i - 1].text == "::" && (i < 2 || t[i - 2].text != "gdi_engine"))))
                continue;
            auto target = compact(t, a[0]);
            std::vector<size_t> hits;
            for (size_t j = 0; j < nodes.size(); ++j) {
                auto nn = nodes[j].name;
                auto norm = [](std::string s) {
                    for (size_t p = 0; (p = s.find("->", p)) != s.npos;)
                        s.replace(p, 2, ".");
                    return s;
                };
                if (norm(nn) == norm(target))
                    hits.push_back(j);
            }
            if (hits.size() != 1)
                continue;
            auto &n = nodes[hits[0]];
            if (n.editable || !n.estimated)
                continue;
            Node candidate = n;
            candidate.ranges = {};
            if (!geom(candidate, a, 1, 0, false))
                continue;
            candidate.scope = t[i].scope;
            candidate.parent = "Distribución local";
            candidate.editable = candidate.editable && !t[i].conditional &&
                                 !n.source_conditional; // any duplicate geometry is disabled below
            int count = 0;
            for (size_t j = 0; j + 1 < t.size(); ++j)
                if ((t[j].text == "place" || t[j].text == "MoveWindow") && t[j + 1].text == "(") {
                    std::vector<Arg> b;
                    size_t q;
                    if (args(t, j + 1, b, q) && !b.empty() && compact(t, b[0]) == target)
                        ++count;
                }
            if (count != 1 || (!in_scope(t[i].scope, n.scope) && target.find('.') == target.npos &&
                               target.find("->") == target.npos))
                candidate.editable = false;
            n = std::move(candidate);
            continue;
        }
        size_t first = 0;
        int k = -1, def = 0;
        std::string label;
        if (name == "label" && a.size() >= 4) {
            k = 5;
            first = 1;
            def = 20;
            label = string_label(t, a[0]);
        } else if (name == "combo" && a.size() == 4) {
            k = 8;
            first = 1;
            def = 30;
        } else if (name == "button" && a.size() >= 5) {
            k = 0;
            first = 2;
            def = 30;
            label = string_label(t, a[0]);
        } else if (name == "progress" && a.size() >= 5) {
            k = 4;
            first = 1;
        } else if ((name == "add" || name == "control") && a.size() >= 7) {
            k = win_kind(compact(t, a[0]));
            first = 3;
            label = string_label(t, a[1]);
        } else if (name == "p" && a.size() >= 4 && a.size() <= 5) {
            k = 5;
            first = 1;
            def = 24;
            label = compact(t, a[0]);
        }
        if (k < 0)
            continue;
        Node n = base(i, k);
        auto target = assign(i);
        if (!target.empty())
            n.name = target;
        n.label = std::move(label);
        if (name == "button") { // button helper's explicit height is argument 7, not the glyph
            auto b = std::vector<Arg>{a[2], a[3], a[4]};
            if (a.size() > 7)
                b.push_back(a[7]);
            geom(n, b, 0, 30, true);
        } else
            geom(n, a, first, def, true);
        n.editable = n.editable && !t[i].conditional && px_local;
        if (name == "control")
            n.parent = "Distribución relativa a top"; // y is relative to the external panel origin
        add(std::move(n));
    }
    // Declarative geometry from a known four-int aggregate. Read-only evaluator for
    // earlier constexpr values and Box accessors. Only literal fields are writable.
    if (source.find("structBox{intx,y,w,h;") != source.npos) {
        std::map<std::string, int> values;
        std::map<std::string, Box> declared;
        std::set<unsigned> geometry_scopes;
        for (size_t i = 0; i + 2 < t.size(); ++i)
            if (t[i].text == "struct" && t[i + 1].text == "Box" && t[i + 2].text == "{")
                geometry_scopes.insert(t[i].scope);
        auto evaluate = [&](Arg a, int &result) {
            size_t pos = a.first;
            bool ok = true;
            int depth = 0;
            auto bounded = [&](long long x) {
                if (x < -8192 || x > 8192) {
                    ok = false;
                    return 0;
                }
                return int(x);
            };
            auto expression = [&](auto &&self, int precedence) -> int {
                if (++depth > 32 || pos >= a.second) {
                    ok = false;
                    --depth;
                    return 0;
                }
                int v = 0;
                auto tok = t[pos++].text;
                if (tok == "(") {
                    v = self(self, 0);
                    if (pos >= a.second || t[pos++].text != ")")
                        ok = false;
                } else if (tok == "+" || tok == "-") {
                    v = self(self, 3);
                    if (tok == "-")
                        v = -v;
                } else if (ident(tok)) {
                    auto key = std::string(tok);
                    if (pos + 1 < a.second && t[pos].text == ".") {
                        auto it = declared.find(key);
                        auto member = t[pos + 1].text;
                        pos += 2;
                        if (it == declared.end())
                            ok = false;
                        else {
                            auto b = it->second;
                            if (member == "x")
                                v = b.x;
                            else if (member == "y")
                                v = b.y;
                            else if (member == "w")
                                v = b.width;
                            else if (member == "h")
                                v = b.height;
                            else if ((member == "right" || member == "bottom") && pos + 1 < a.second &&
                                     t[pos].text == "(" && t[pos + 1].text == ")") {
                                pos += 2;
                                v = member == "right" ? b.x + b.width : b.y + b.height;
                            } else
                                ok = false;
                        }
                    } else {
                        auto it = values.find(key);
                        if (it == values.end())
                            ok = false;
                        else
                            v = it->second;
                    }
                } else {
                    Span sp;
                    if (!integer(t, {pos - 1, pos}, v, sp))
                        ok = false;
                }
                while (ok && pos < a.second) {
                    auto op = t[pos].text;
                    int p = op == "+" || op == "-" ? 1 : op == "*" || op == "/" ? 2 : 0;
                    if (!p || p <= precedence)
                        break;
                    ++pos;
                    auto rhs = self(self, p);
                    if (op == "+")
                        v = bounded((long long)v + rhs);
                    else if (op == "-")
                        v = bounded((long long)v - rhs);
                    else if (op == "*")
                        v = bounded((long long)v * rhs);
                    else if (rhs)
                        v = v / rhs;
                    else
                        ok = false;
                }
                --depth;
                return v;
            };
            result = expression(expression, 0);
            return ok && pos == a.second;
        };
        for (size_t i = 0; i + 2 < t.size(); ++i) {
            if (geometry_scopes.size() != 1 || !geometry_scopes.count(t[i].scope))
                continue;
            if (t[i].text == "int" && i > 0 && t[i - 1].text == "constexpr") {
                size_t j = i + 1;
                while (j + 2 < t.size() && ident(t[j].text) && t[j + 1].text == "=") {
                    size_t e = j + 2;
                    while (e < t.size() && t[e].text != ";" && t[e].text != ",")
                        ++e;
                    int v;
                    if (e < t.size() && evaluate({j + 2, e}, v) && !values.count(std::string(t[j].text)))
                        values.emplace(std::string(t[j].text), v);
                    if (e >= t.size() || t[e].text == ";")
                        break;
                    j = e + 1;
                }
            }
            if (t[i].text != "Box" || !ident(t[i + 1].text) || t[i + 2].text != "{" || i == 0 ||
                t[i - 1].text != "constexpr")
                continue;
            size_t j = i + 1;
            while (j + 1 < t.size() && ident(t[j].text) && t[j + 1].text == "{") {
                size_t f = j + 2, e = f;
                std::vector<Arg> a;
                for (; e < t.size() && t[e].text != "}"; ++e)
                    if (t[e].text == ",") {
                        a.push_back({f, e});
                        f = e + 1;
                    }
                if (e >= t.size())
                    break;
                a.push_back({f, e});
                if (a.size() == 4) {
                    Node n = base(j, 50);
                    n.api = "Box";
                    n.name = t[j].text;
                    n.label = n.name;
                    n.parent = "Geometría declarativa";
                    n.logical = true;
                    int v[4]{};
                    bool all = true, any = false;
                    for (int q = 0; q < 4; ++q) {
                        if (integer(t, a[q], v[q], n.ranges[q]))
                            any = true;
                        else if (!evaluate(a[q], v[q]))
                            all = false;
                    }
                    Box b{v[0], v[1], v[2], v[3]};
                    if (all && valid_box(b)) {
                        n.bounds = b;
                        n.estimated = false;
                        n.editable = any && !t[j].conditional;
                        declared.emplace(n.name, b);
                    }
                    add(std::move(n));
                }
                if (e + 1 >= t.size() || t[e + 1].text != ",")
                    break;
                j = e + 2;
            }
        }
    }
    for (auto &n : nodes)
        n.line = 1 + std::count(original.begin(), original.begin() + n.source_pos, '\n');
}

struct Model {
    std::string original;
    std::vector<Node> nodes;
    std::vector<Box> boxes;
    std::vector<std::vector<Box>> undo, redo;
    size_t unresolved = 0;
    bool parsed = false;

    bool load(std::string bytes) {
        Model m;
        m.original = std::move(bytes);
        if (m.original.size() > 2 * 1024 * 1024 || m.original.find('\0') != std::string::npos)
            return false;
        try {
            auto t = lex(m.original);
            for (size_t i = 0; i + 3 < t.size(); ++i) {
                int k = factory_kind(t[i].text);
                bool generic = t[i].text == "create_design_component";
                if (k < 0 && !generic)
                    continue;
                if (t[i + 1].text != "(")
                    continue;
                size_t eq = i;
                if (i >= 2 && t[i - 1].text == "::" && t[i - 2].text == "gdi_engine")
                    eq = i - 2;
                if (eq < 3 ||
                    (eq > 3 && t[eq - 4].text != ";" && t[eq - 4].text != "{" && t[eq - 4].text != "}") ||
                    t[eq - 1].text != "=" || !ident(t[eq - 2].text) ||
                    (t[eq - 3].text != "HWND" && t[eq - 3].text != "auto")) {
                    ++m.unresolved;
                    continue;
                }
                std::vector<Arg> a;
                size_t end = 0;
                if (!args(t, i + 1, a, end) || a.size() < 2 || a[0].second != a[0].first + 1 ||
                    !ident(t[a[0].first].text) || end + 1 >= t.size() || t[end + 1].text != ";") {
                    ++m.unresolved;
                    continue;
                }
                Span temp;
                int v = 0;
                if (generic && (!(a.size() == 5 && integer(t, a[2], k, temp) && k < design_kind_count))) {
                    ++m.unresolved;
                    continue;
                }
                Node n;
                n.name = t[eq - 2].text;
                n.parent = t[a[0].first].text;
                n.scope = t[i].scope;
                n.kind = k;
                n.api = t[i].text;
                n.source_pos = t[i].span.begin;
                n.source_conditional = t[i].conditional;
                size_t li = generic ? 3 : 2;
                bool labeled = generic || k == 0 || k == 1 || k == 3 || k == 7 || k == 13 || k == 14 ||
                               k == 17 || k == 20;
                if (labeled && a.size() > li && a[li].second == a[li].first + 1) {
                    auto l = t[a[li].first].text;
                    if (l.size() >= 3 && l.substr(0, 2) == "L\"" && l.back() == '"' && l.find('\\') == l.npos)
                        n.label = l.substr(2, l.size() - 3);
                }
                if ((generic || k == 2 || k == 4) && a.size() >= 5 && integer(t, a[4], v, temp))
                    n.value = std::clamp(v, 0, 100);
                if (k == 1 && a.size() == 4 && t[a[3].first].text == "false")
                    n.value = 0;
                n.bounds = {12, 12 + int(m.nodes.size() % 12) * 38, 220, design_demo_height(k)};
                n.estimated = true;
                int matches = 0;
                for (size_t j = end + 2; j + 1 < t.size(); ++j) {
                    if (t[j].scope != n.scope)
                        continue;
                    if (t[j].text == n.name && j + 1 < t.size() &&
                        (t[j + 1].text == "=" || t[j + 1].text == "++" || t[j + 1].text == "--")) {
                        matches += 2;
                        continue;
                    }
                    if (t[j].text != "place" && t[j].text != "MoveWindow")
                        continue;
                    if (j && (t[j - 1].text == "." || t[j - 1].text == "->" ||
                              (t[j - 1].text == "::" && (j < 2 || t[j - 2].text != "gdi_engine"))))
                        continue;
                    std::vector<Arg> b;
                    size_t close;
                    if (!args(t, j + 1, b, close) || b.empty() || b[0].second != b[0].first + 1 ||
                        t[b[0].first].text != n.name)
                        continue;
                    ++matches;
                    if (b.size() != (t[j].text == "place" ? 5u : 6u))
                        continue;
                    int vals[4]{};
                    bool lg[4]{};
                    bool ok = true;
                    for (int c = 0; c < 4; ++c)
                        if (!coordinate(t, b[c + 1], vals[c], n.ranges[c], lg[c]))
                            ok = false;
                    Box rect{vals[0], vals[1], vals[2], vals[3]};
                    if (ok && valid_box(rect) && lg[0] == lg[1] && lg[0] == lg[2] && lg[0] == lg[3]) {
                        n.bounds = rect;
                        n.logical = lg[0];
                        n.estimated = false;
                        n.editable = !t[i].conditional && !t[j].conditional;
                    }
                }
                if (matches != 1)
                    n.editable = false;
                if (matches != 1)
                    n.estimated = true;
                if (!n.editable)
                    ++m.unresolved;
                m.nodes.push_back(std::move(n));
                if (m.nodes.size() > 256)
                    return false;
            }
            // Direct RECT literals in known paint calls: edits preserve edge semantics.
            for (size_t i = 0; i + 1 < t.size(); ++i) {
                int k = paint_kind(t[i].text);
                if (k < 0 || t[i + 1].text != "(")
                    continue;
                if (i && (t[i - 1].text == "." || t[i - 1].text == "->" ||
                          (t[i - 1].text == "::" && (i < 2 || t[i - 2].text != "gdi_engine")))) {
                    ++m.unresolved;
                    continue;
                }
                std::vector<Arg> a;
                size_t close = 0;
                if (!args(t, i + 1, a, close) || a.size() < 3) {
                    ++m.unresolved;
                    continue;
                }
                auto [f, l] = a[1];
                Node n;
                n.api = t[i].text;
                n.source_pos = t[i].span.begin;
                n.source_conditional = t[i].conditional;
                n.name = n.api + " @" +
                         std::to_string(
                             1 + std::count(m.original.begin(), m.original.begin() + t[i].span.begin, '\n'));
                n.parent = "HDC";
                n.scope = t[i].scope;
                n.kind = k;
                n.rect_edges = true;
                n.estimated = true;
                n.bounds = {12, 12 + int(m.nodes.size() % 12) * 38, 220, design_demo_height(k)};
                if (l == f + 10 && t[f].text == "RECT" && t[f + 1].text == "{" && t[f + 3].text == "," &&
                    t[f + 5].text == "," && t[f + 7].text == "," && t[f + 9].text == "}") {
                    int v[4]{};
                    bool ok = true;
                    for (int j = 0; j < 4; ++j)
                        if (!integer(t, {f + 2 + size_t(j) * 2, f + 3 + size_t(j) * 2}, v[j], n.ranges[j]))
                            ok = false;
                    Box b{v[0], v[1], v[2] - v[0], v[3] - v[1]};
                    if (ok && valid_box(b)) {
                        n.bounds = b;
                        n.editable = !t[i].conditional;
                        n.estimated = false;
                    }
                }
                if (!n.editable)
                    ++m.unresolved;
                m.nodes.push_back(std::move(n));
                if (m.nodes.size() > 256)
                    return false;
            }
            for (size_t i = 0; i < m.nodes.size(); ++i)
                for (size_t j = i + 1; j < m.nodes.size(); ++j)
                    if (m.nodes[i].scope == m.nodes[j].scope && m.nodes[i].name == m.nodes[j].name)
                        m.nodes[i].editable = m.nodes[j].editable = false;
            for (size_t i = 0; i + 1 < t.size(); ++i)
                if (t[i + 1].text == "(" &&
                    (t[i].text.substr(0, 7) == "create_" || t[i].text.substr(0, 6) == "paint_" ||
                     t[i].text.substr(0, 5) == "draw_") &&
                    factory_kind(t[i].text) < 0 && paint_kind(t[i].text) < 0 &&
                    t[i].text != "create_design_component")
                    ++m.unresolved;
            supplement(t, m.nodes, m.original);
            for (size_t i = 0; i < m.nodes.size(); ++i)
                for (size_t j = i + 1; j < m.nodes.size(); ++j)
                    if (m.nodes[i].editable && m.nodes[j].editable) {
                        bool overlap = false;
                        for (auto a : m.nodes[i].ranges)
                            for (auto b : m.nodes[j].ranges)
                                if (a.end > a.begin && b.end > b.begin && a.begin < b.end && b.begin < a.end)
                                    overlap = true;
                        if (overlap)
                            m.nodes[i].editable = m.nodes[j].editable = false;
                    }
            for (auto &n : m.nodes)
                m.boxes.push_back(n.bounds);
            m.parsed = true;
            *this = std::move(m);
            return true;
        } catch (...) {
            return false;
        }
    }

    bool update(std::vector<Box> candidate) {
        if (candidate.size() != nodes.size())
            return false;
        bool changed = false;
        for (size_t i = 0; i < candidate.size(); ++i)
            if (!box_equal(candidate[i], boxes[i])) {
                if (!nodes[i].editable || !valid_box(candidate[i]))
                    return false;
                auto old = source_values(nodes[i], boxes[i]), next = source_values(nodes[i], candidate[i]);
                for (int j = 0; j < 4; ++j)
                    if (old[j] != next[j] && !writable_field(nodes[i], j))
                        return false;
                changed = true;
            }
        if (!changed)
            return false;
        if (undo.size() == 64)
            undo.erase(undo.begin());
        undo.push_back(boxes);
        redo.clear();
        boxes = std::move(candidate);
        return true;
    }

    bool move(const std::set<size_t> &ids, int dx, int dy) {
        auto c = boxes;
        for (auto i : ids) {
            if (i >= c.size())
                return false;
            c[i].x += dx;
            c[i].y += dy;
        }
        return update(std::move(c));
    }

    bool align(const std::set<size_t> &ids, int mode) {
        if (ids.size() < 2 || *ids.rbegin() >= boxes.size())
            return false;
        auto c = boxes;
        auto ref = c[*ids.begin()];
        for (auto i : ids) {
            if (mode == 0)
                c[i].x = ref.x;
            if (mode == 1)
                c[i].y = ref.y;
            if (mode == 2)
                c[i].x = ref.x + ref.width - c[i].width;
            if (mode == 3)
                c[i].y = ref.y + ref.height - c[i].height;
        }
        return update(std::move(c));
    }

    bool history(bool forward) {
        auto &from = forward ? redo : undo;
        auto &to = forward ? undo : redo;
        if (from.empty())
            return false;
        to.push_back(boxes);
        boxes = std::move(from.back());
        from.pop_back();
        return true;
    }

    std::vector<Patch> patches() const {
        std::vector<Patch> p;
        for (size_t i = 0; i < nodes.size(); ++i) {
            auto a = nodes[i].bounds, b = boxes[i];
            bool edge = nodes[i].rect_edges;
            int av[] = {a.x, a.y, a.width + (edge ? a.x : 0), a.height + (edge ? a.y : 0)},
                bv[] = {b.x, b.y, b.width + (edge ? b.x : 0), b.height + (edge ? b.y : 0)};
            for (int j = 0; j < 4; ++j)
                if (av[j] != bv[j]) {
                    if (!writable_field(nodes[i], j))
                        throw std::runtime_error("read-only source field");
                    p.push_back({nodes[i].ranges[j], std::to_string(bv[j])});
                }
        }
        return p;
    }

    std::string output() const {
        return apply_patches(original, patches());
    }
};

inline bool same_parent(const Node &a, const Node &b) {
    return a.parent == b.parent && a.scope == b.scope && a.logical == b.logical;
}

struct Metric {
    size_t a, b;
    int gap;
    bool overlap;
};

inline std::vector<Metric> metrics(const Model &m) {
    std::vector<Metric> result;
    for (size_t i = 0; i < m.nodes.size(); ++i)
        for (size_t j = i + 1; j < m.nodes.size(); ++j) {
            if (!m.nodes[i].editable || !m.nodes[j].editable || !same_parent(m.nodes[i], m.nodes[j]))
                continue;
            auto a = m.boxes[i], b = m.boxes[j];
            int x = std::max(a.x, b.x) - std::min(a.x + a.width, b.x + b.width),
                y = std::max(a.y, b.y) - std::min(a.y + a.height, b.y + b.height);
            if (x < 0 && y < 0)
                result.push_back({i, j, 0, true});
            else if (x < 0 || y < 0)
                result.push_back({i, j, std::max(x, y), false});
        }
    return result;
}

inline std::vector<int> search(std::wstring query) {
    auto lower = [](std::wstring s) {
        for (auto &c : s)
            c = std::towlower(c);
        return s;
    };
    query = lower(query);
    std::vector<int> out;
    for (int i = 0; i < design_kind_count; ++i) {
        auto &e = component_catalog[i];
        std::wstring hay = std::wstring(e.name) + L" " + e.api + L" " + e.headers + L" " + e.properties +
                           L" " + e.events + L" " + design_groups[i / design_group_size];
        if (lower(hay).find(query) != std::wstring::npos)
            out.push_back(i);
    }
    return out;
}
}
