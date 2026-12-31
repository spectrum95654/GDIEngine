#include "studio.hpp"
#include "GDIStudioSource.hpp"
#include "GDIStudioComponents.hpp"
#include "GDIDialog.hpp"
#include "GDIPredator.hpp"
#include "GDIPredatorActiveCard.hpp"
#include "GDIPopup.hpp"
#include "GDIScrollBar.hpp"
#include "detail/GDIClipboard.hpp"
#include <windowsx.h>
#include <commdlg.h>
#include <filesystem>
#include <fstream>
#include <iterator>
using namespace gdi_engine;

namespace studio {
namespace {
namespace ss = source_studio;

enum {
    Open = 500,
    Save,
    SaveAs,
    Diff,
    Undo,
    Redo,
    Mode,
    Compare,
    Align,
    Apply,
    SelectAll,
    Library,
    CopySample,
    IconLibrary,
    Group,
    Pick,
    Dpi,
    Search,
    Palette,
    Field = 540
};

struct SourcePage {
    ss::Model model;
    std::filesystem::path path;
    HWND page{}, viewport{}, canvas{}, group{}, pick{}, dpi{}, search{}, palette{}, sample{};
    std::array<HWND, 14> actions{};
    std::array<HWND, 4> fields{};
    std::vector<HWND> previews, old_previews;
    std::vector<size_t> groups, visible;
    std::vector<int> matches;
    std::set<size_t> selected;
    ScrollBar vertical, horizontal;
    GdiOwner<HFONT> font, preview_font;
    bool interactive = false, compare = false, drag = false, resize = false;
    POINT start{};
    size_t primary = 0;
    int category = 0;
    unsigned simulated = 96;
    std::vector<Box> drag_boxes;
    std::wstring status = L"Abre un archivo CPP/HPP. No se ejecuta ni se compila el código.";
    int offset = 0, guide_x = -1, guide_y = -1;
};

std::wstring wide(std::string_view s) {
    if (s.empty())
        return {};
    int n = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, s.data(), int(s.size()), nullptr, 0);
    if (!n)
        return ss::wide_ascii(s);
    std::wstring out(n, L'\0');
    MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, s.data(), int(s.size()), out.data(), n);
    return out;
}

std::wstring window_text(HWND h) {
    int n = GetWindowTextLengthW(h);
    std::wstring s(size_t(n) + 1, L'\0');
    int got = GetWindowTextW(h, s.data(), n + 1);
    s.resize(size_t(std::max(0, got)));
    return s;
}

void report(SourcePage &s, std::wstring msg) {
    s.status = std::move(msg);
    InvalidateRect(s.page, nullptr, FALSE);
}

void dlg(SourcePage &s, const wchar_t *title, const std::wstring &message) {
    DialogConfig c;
    c.title = title;
    c.message = message.c_str();
    show_dialog(s.page, c);
}

bool discard(SourcePage &s) {
    if (s.model.patches().empty())
        return true;
    DialogConfig c;
    c.title = L"Cambios sin guardar";
    c.message = L"¿Descartar los cambios visuales de este archivo?";
    c.kind = DialogKind::Confirmation;
    c.accept = L"Descartar";
    return show_dialog(s.page, c) == DialogResult::Accepted;
}

std::string read_file(const std::filesystem::path &p) {
    if (std::filesystem::file_size(p) > 2 * 1024 * 1024)
        throw std::runtime_error("size");
    std::ifstream f(p, std::ios::binary);
    if (!f)
        throw std::runtime_error("open");
    std::string b((std::istreambuf_iterator<char>(f)), {});
    if (!f.eof() && f.fail())
        throw std::runtime_error("read");
    return b;
}

std::filesystem::path choose(SourcePage &s, bool save) {
    wchar_t name[32768]{};
    if (save && !s.path.empty()) {
        auto n = s.path.filename().wstring();
        if (n.size() < std::size(name))
            wcscpy_s(name, std::size(name), n.c_str());
    }
    OPENFILENAMEW o{};
    o.lStructSize = sizeof(o);
    o.hwndOwner = s.page;
    o.lpstrFilter = L"Código C++ (*.cpp;*.hpp;*.h;*.cxx)\0*.cpp;*.hpp;*.h;*.cxx\0\0";
    o.lpstrFile = name;
    o.nMaxFile = DWORD(std::size(name));
    auto ext = s.path.extension().wstring();
    o.lpstrDefExt = save && !ext.empty() ? ext.c_str() + 1 : L"cpp";
    o.Flags = OFN_NOCHANGEDIR | OFN_PATHMUSTEXIST | (save ? OFN_OVERWRITEPROMPT : OFN_FILEMUSTEXIST);
    if (!(save ? GetSaveFileNameW(&o) : GetOpenFileNameW(&o)))
        return {};
    return name;
}

bool supported(const std::filesystem::path &p) {
    auto e = p.extension().wstring();
    for (auto &c : e)
        c = std::towlower(c);
    return e == L".cpp" || e == L".hpp" || e == L".h" || e == L".cxx";
}

void dropdown(HWND h, const std::vector<std::wstring> &labels, int sel = 0) {
    std::vector<const wchar_t *> ptr;
    for (auto &a : labels)
        ptr.push_back(a.c_str());
    if (ptr.empty())
        ptr.push_back(L"Sin resultados");
    replace_dropdown_items(h, ptr.data(), int(ptr.size()), std::clamp(sel, 0, int(ptr.size()) - 1));
}

void sync_fields(SourcePage &s) {
    bool ok = !s.selected.empty() && s.primary < s.model.boxes.size() && !s.interactive;
    for (int i = 0; i < 4; ++i)
        EnableWindow(s.fields[i], ok && ss::writable_field(s.model.nodes[s.primary], i));
    if (ok) {
        auto b = s.model.boxes[s.primary];
        int a[] = {b.x, b.y, b.width, b.height};
        for (int i = 0; i < 4; ++i)
            set_numeric_input(s.fields[i], a[i]);
    } else
        for (auto h : s.fields)
            SetWindowTextW(h, L"");
    InvalidateRect(s.page, nullptr, FALSE);
    InvalidateRect(s.canvas, nullptr, FALSE);
}

void select_one(SourcePage &s, size_t id, bool extend) {
    if (!extend)
        s.selected.clear();
    if (extend && s.selected.count(id))
        s.selected.erase(id);
    else
        s.selected.insert(id);
    s.primary = s.selected.count(id) ? id : s.selected.empty() ? 0 : *s.selected.begin();
    for (size_t i = 0; i < s.visible.size(); ++i)
        if (s.visible[i] == s.primary)
            set_dropdown(s.pick, int(i));
    sync_fields(s);
}

void destroy_preview(SourcePage &s) {
    for (auto h : s.previews)
        if (h)
            DestroyWindow(h);
    for (auto h : s.old_previews)
        if (h)
            DestroyWindow(h);
    s.previews.clear();
    s.old_previews.clear();
}

int to_pixels(const SourcePage &s, size_t i, int x) {
    return s.model.nodes[i].logical ? scale(x, s.simulated) : x;
}

int from_pixels(const SourcePage &s, size_t i, int x) {
    return s.model.nodes[i].logical ? MulDiv(x, 96, int(s.simulated)) : x;
}

int origin(const SourcePage &s) {
    return scale(32, window_dpi(s.page));
}

RECT rect_for(const SourcePage &s, size_t i, bool old) {
    auto b = old ? s.model.nodes[i].bounds : s.model.boxes[i];
    int x = origin(s) + (old ? 0 : s.offset) + to_pixels(s, i, b.x), y = origin(s) + to_pixels(s, i, b.y);
    return {x, y, x + to_pixels(s, i, b.width), y + to_pixels(s, i, b.height)};
}

void layout(SourcePage &s);

void place_previews(SourcePage &s) {
    LiveLayoutScope live;
    for (size_t j = 0; j < s.visible.size(); ++j) {
        auto i = s.visible[j];
        auto r = rect_for(s, i, false);
        if (j < s.previews.size() && s.previews[j])
            place(s.previews[j], r.left, r.top, r.right - r.left, r.bottom - r.top);
        if (j < s.old_previews.size() && s.old_previews[j]) {
            r = rect_for(s, i, true);
            place(s.old_previews[j], r.left, r.top, r.right - r.left, r.bottom - r.top);
        }
    }
    InvalidateRect(s.canvas, nullptr, FALSE);
    layout(s);
}

void update_offset(SourcePage &s) {
    int maxw = 0;
    for (auto i : s.visible)
        maxw = std::max(maxw, to_pixels(s, i, s.model.nodes[i].bounds.x + s.model.nodes[i].bounds.width));
    s.offset = s.compare ? std::max(scale(300, window_dpi(s.page)), maxw + origin(s) * 2) : 0;
}

size_t control_index(SourcePage &s, HWND h) {
    for (auto p = h; p && p != s.canvas; p = GetParent(p))
        for (size_t j = 0; j < s.previews.size(); ++j)
            if (s.previews[j] == p)
                return s.visible[j];
    return size_t(-1);
}

LRESULT CALLBACK preview_sub(HWND h, UINT m, WPARAM w, LPARAM l, UINT_PTR id, DWORD_PTR ref) {
    auto &s = *reinterpret_cast<SourcePage *>(ref);
    if (m == WM_NCDESTROY) {
        RemoveWindowSubclass(h, preview_sub, id);
        return DefSubclassProc(h, m, w, l);
    }
    if (control_index(s, h) == size_t(-1)) {
        if (m == WM_LBUTTONDOWN || m == WM_LBUTTONUP || m == WM_LBUTTONDBLCLK || m == WM_RBUTTONDOWN ||
            m == WM_RBUTTONUP || m == WM_KEYDOWN || m == WM_MOUSEWHEEL || m == WM_CHAR)
            return 0;
    } else if (!s.interactive) {
        if (m == WM_LBUTTONDOWN || m == WM_LBUTTONDBLCLK) {
            auto i = control_index(s, h);
            if (i == size_t(-1))
                return 0;
            bool ctrl = GetKeyState(VK_CONTROL) < 0;
            if (ctrl || !s.selected.count(i))
                select_one(s, i, ctrl);
            if (ctrl || !s.model.nodes[i].editable)
                return 0;
            for (auto j : s.selected)
                if (!s.model.nodes[j].editable)
                    return 0;
            POINT p{GET_X_LPARAM(l), GET_Y_LPARAM(l)};
            MapWindowPoints(h, s.canvas, &p, 1);
            auto r = rect_for(s, i, false);
            s.resize = s.selected.size() == 1 && p.x >= r.right - 10 && p.y >= r.bottom - 10;
            s.start = p;
            s.primary = i;
            s.drag_boxes = s.model.boxes;
            s.drag = true;
            SetFocus(s.canvas);
            SetCapture(s.canvas);
            if (GetCapture() != s.canvas)
                s.drag = false;
            return 0;
        }
        if (m == WM_LBUTTONUP || m == WM_MOUSEMOVE || m == WM_RBUTTONDOWN || m == WM_RBUTTONUP)
            return 0;
    }
    return DefSubclassProc(h, m, w, l);
}

LRESULT CALLBACK predator_sample_proc(HWND h, UINT m, WPARAM w, LPARAM l) {
    switch (m) {
    case WM_SETFONT:
        SetWindowLongPtrW(h, GWLP_USERDATA, static_cast<LONG_PTR>(w));
        if (l)
            InvalidateRect(h, nullptr, FALSE);
        return 0;
    case WM_ERASEBKGND:
        return 1;
    case WM_PAINT: {
        PaintScope p(h);
        paint_frame(h, p.dc(), [&](HDC dc) {
            RECT r{};
            GetClientRect(h, &r);
            auto t = theme_for_window(h);
            auto d = window_dpi(h);
            auto f = reinterpret_cast<HFONT>(GetWindowLongPtrW(h, GWLP_USERDATA));
            GdiOwner<HFONT> value(create_font(d, 22));
            fill(dc, r, t.background);
            PredatorActiveCardData sample;
            sample.profile = 2;
            sample.source = CardPowerSource::AC;
            sample.battery_percent = 75;
            sample.pl1 = L"65 W";
            sample.pl2 = L"115 W";
            sample.gpu_reference = L"100 W";
            paint_predator_active_card(dc, r, d, t, f, value.get(), f, sample);
        });
        return 0;
    }
    default:
        if (m == gdi_engine_theme_changed()) {
            InvalidateRect(h, nullptr, FALSE);
            return 0;
        }
        break;
    }
    return DefWindowProcW(h, m, w, l);
}

HWND predator_sample(HWND parent, int id) {
    auto instance = GetModuleHandleW(nullptr);
    WNDCLASSW wc{};
    wc.lpfnWndProc = predator_sample_proc;
    wc.hInstance = instance;
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.lpszClassName = L"GDI.Studio.Source.PredatorCard";
    if (!RegisterClassW(&wc) && GetLastError() != ERROR_CLASS_ALREADY_EXISTS)
        return nullptr;
    return CreateWindowExW(0, wc.lpszClassName, L"", WS_CHILD | WS_VISIBLE, 0, 0, 1, 1, parent,
                           reinterpret_cast<HMENU>(INT_PTR(id)), instance, nullptr);
}

LRESULT CALLBACK geometry_sample_proc(HWND h, UINT m, WPARAM w, LPARAM l) {
    switch (m) {
    case WM_SETFONT:
        SetWindowLongPtrW(h, GWLP_USERDATA, static_cast<LONG_PTR>(w));
        if (l)
            InvalidateRect(h, nullptr, FALSE);
        return 0;
    case WM_ERASEBKGND:
        return 1;
    case WM_PAINT: {
        PaintScope p(h);
        paint_frame(h, p.dc(), [&](HDC dc) {
            RECT r{};
            GetClientRect(h, &r);
            auto t = theme_for_window(h);
            auto f = reinterpret_cast<HFONT>(GetWindowLongPtrW(h, GWLP_USERDATA));
            fill(dc, r, t.surface);
            if (r.right > 1 && r.bottom > 1) {
                fill(dc, {0, 0, r.right, 1}, t.border);
                fill(dc, {0, r.bottom - 1, r.right, r.bottom}, t.border);
                fill(dc, {0, 0, 1, r.bottom}, t.border);
                fill(dc, {r.right - 1, 0, r.right, r.bottom}, t.border);
            }
            DrawContext c(dc, window_dpi(h), t);
            auto label = window_text(h);
            c.text(r, label.c_str(), f, t.text,
                   DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS | DT_NOPREFIX);
        });
        return 0;
    }
    default:
        if (m == gdi_engine_theme_changed()) {
            InvalidateRect(h, nullptr, FALSE);
            return 0;
        }
        break;
    }
    return DefWindowProcW(h, m, w, l);
}

HWND geometry_sample(HWND parent, int id, const wchar_t *label) {
    auto instance = GetModuleHandleW(nullptr);
    WNDCLASSW wc{};
    wc.lpfnWndProc = geometry_sample_proc;
    wc.hInstance = instance;
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.lpszClassName = L"GDI.Studio.Source.Geometry";
    if (!RegisterClassW(&wc) && GetLastError() != ERROR_CLASS_ALREADY_EXISTS)
        return nullptr;
    return CreateWindowExW(0, wc.lpszClassName, label, WS_CHILD | WS_VISIBLE, 0, 0, 1, 1, parent,
                           reinterpret_cast<HMENU>(INT_PTR(id)), instance, nullptr);
}

HWND make_sample(SourcePage &s, size_t i, bool old) {
    auto &n = s.model.nodes[i];
    auto text = n.label.empty() ? std::wstring(design_kinds[n.kind]) : wide(n.label);
    auto id = int((old ? 4000 : 3000) + i);
    auto h = (n.api == "Box" || n.api == "p") ? geometry_sample(s.canvas, id, text.c_str())
             : n.api == "paint_predator_active_card"
                 ? predator_sample(s.canvas, id)
                 : create_design_component(s.canvas, id, n.kind, text.c_str(), n.value);
    if (!h)
        return nullptr;
    SendMessageW(h, WM_SETFONT, reinterpret_cast<WPARAM>(s.preview_font.get()), FALSE);
    if (old) {
        SetWindowSubclass(h, preview_sub, 0x5913, reinterpret_cast<DWORD_PTR>(&s));
        EnumChildWindows(
            h,
            [](HWND child, LPARAM ref) -> BOOL {
                SetWindowSubclass(child, preview_sub, 0x5913, DWORD_PTR(ref));
                return TRUE;
            },
            reinterpret_cast<LPARAM>(&s));
    } else {
        SetWindowSubclass(h, preview_sub, 0x5913, reinterpret_cast<DWORD_PTR>(&s));
        EnumChildWindows(
            h,
            [](HWND child, LPARAM ref) -> BOOL {
                SetWindowSubclass(child, preview_sub, 0x5913, DWORD_PTR(ref));
                return TRUE;
            },
            reinterpret_cast<LPARAM>(&s));
    }
    return h;
}

void rebuild(SourcePage &s) {
    destroy_preview(s);
    detail::set_preview_dpi(s.canvas, s.simulated);
    s.preview_font.reset(create_font(s.simulated));
    update_offset(s);
    for (auto i : s.visible) {
        s.previews.push_back(make_sample(s, i, false));
        if (s.compare)
            s.old_previews.push_back(make_sample(s, i, true));
    }
    place_previews(s);
    sync_fields(s);
}

void choose_group(SourcePage &s, int group) {
    s.horizontal.set_position(0);
    s.vertical.set_position(0);
    s.visible.clear();
    s.selected.clear();
    if (group >= 0 && group < int(s.groups.size())) {
        auto i = s.groups[size_t(group)];
        for (size_t j = 0; j < s.model.nodes.size(); ++j)
            if (ss::same_parent(s.model.nodes[i], s.model.nodes[j]))
                s.visible.push_back(j);
    }
    std::vector<std::wstring> names;
    for (auto i : s.visible) {
        auto &n = s.model.nodes[i];
        names.push_back(wide(n.name) + L" · L" + std::to_wstring(n.line) + L" · " +
                        (n.api == "Box" || n.api == "p" ? L"Geometría" : design_kinds[n.kind]) +
                        (n.estimated  ? L" [muestra]"
                         : n.editable ? L""
                                      : L" [solo lectura]"));
    }
    dropdown(s.pick, names);
    if (!s.visible.empty()) {
        s.primary = s.visible[0];
        s.selected.insert(s.primary);
    }
    rebuild(s);
}

void sync_groups(SourcePage &s) {
    s.groups.clear();
    std::vector<std::wstring> names;
    for (size_t i = 0; i < s.model.nodes.size(); ++i) {
        auto &n = s.model.nodes[i];
        bool found = false;
        for (auto j : s.groups)
            if (ss::same_parent(n, s.model.nodes[j]))
                found = true;
        if (!found) {
            s.groups.push_back(i);
            names.push_back(wide(n.parent) + L" · bloque " + std::to_wstring(n.scope) +
                            (n.logical ? L" · DIP" : L" · px"));
        }
    }
    dropdown(s.group, names);
    int preferred = 0;
    size_t best = 0;
    for (size_t g = 0; g < s.groups.size(); ++g) {
        size_t score = 0;
        for (auto &n : s.model.nodes)
            if (ss::same_parent(n, s.model.nodes[s.groups[g]]))
                score += n.editable ? 3 : n.estimated ? 0 : 1;
        if (score > best) {
            best = score;
            preferred = int(g);
        }
    }
    if (!s.groups.empty())
        set_dropdown(s.group, preferred);
    choose_group(s, preferred);
}

void open_file(SourcePage &s) {
    if (!discard(s))
        return;
    auto p = choose(s, false);
    if (p.empty())
        return;
    try {
        ss::Model m;
        if (!supported(p) || !m.load(read_file(p)))
            throw std::runtime_error("parse");
        s.model = std::move(m);
        s.path = p;
        sync_groups(s);
        size_t editable = 0;
        for (auto &n : s.model.nodes)
            editable += n.editable;
        if (s.model.nodes.empty())
            report(s, L"Archivo abierto, sin componentes reconocidos. El código permanece intacto.");
        else
            report(s, std::to_wstring(s.model.nodes.size()) + L" elementos; " + std::to_wstring(editable) +
                          L" con campos editables. [Muestra] = geometría desconocida; no se guarda.");
    } catch (...) {
        report(s, L"Archivo no compatible, mayor de 2 MiB o sintaxis no reconocida. No se modificó nada.");
    }
}

std::wstring diff_text(const SourcePage &s) {
    auto p = s.model.patches();
    std::wstring out = L"Cambios exactos: " + std::to_wstring(p.size()) + L" literales.\n";
    for (auto &a : p) {
        auto line = 1 + std::count(s.model.original.begin(), s.model.original.begin() + a.span.begin, '\n');
        out += L"\nLínea " + std::to_wstring(line) + L" · " +
               wide(std::string_view(s.model.original).substr(a.span.begin, a.span.end - a.span.begin)) +
               L" → " + wide(a.value);
    }
    return out;
}

void save_file(SourcePage &s, bool as) {
    if (!s.model.parsed)
        return;
    auto p = as ? choose(s, true) : s.path;
    if (p.empty())
        return;
    try {
        if (!supported(p) || p.extension() != s.path.extension())
            throw std::runtime_error("ext");
        auto bytes = s.model.output();
        ss::Model next;
        if (!next.load(bytes))
            throw std::runtime_error("reparse");
        bool same = std::filesystem::exists(p) && std::filesystem::equivalent(p, s.path);
        if (same && read_file(p) != s.model.original) {
            report(s, L"El archivo cambió fuera de Studio. No se sobrescribió.");
            return;
        }
        DialogConfig c;
        c.title = L"Guardar cambios C++";
        auto msg = diff_text(s);
        c.message = msg.c_str();
        c.kind = DialogKind::Confirmation;
        c.accept = L"Guardar";
        if (show_dialog(s.page, c) != DialogResult::Accepted)
            return;
        wchar_t temp[MAX_PATH]{};
        auto parent = p.parent_path().wstring();
        if (!GetTempFileNameW(parent.c_str(), L"gdi", 0, temp))
            throw std::runtime_error("temp");
        bool ok = false;
        {
            std::ofstream f(std::filesystem::path(temp), std::ios::binary | std::ios::trunc);
            f.write(bytes.data(), std::streamsize(bytes.size()));
            f.close();
            ok = bool(f);
        }
        if (ok && same)
            ok = read_file(p) == s.model.original;
        if (ok)
            ok = MoveFileExW(temp, p.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH) != FALSE;
        if (!ok) {
            DeleteFileW(temp);
            throw std::runtime_error("save");
        }
        s.model = std::move(next);
        s.path = p;
        sync_groups(s);
        report(s, L"Guardado. Solo se sustituyeron los literales confirmados.");
    } catch (...) {
        report(s, L"No se pudo guardar; el destino original no se reemplazó.");
    }
}

void update_palette(SourcePage &s) {
    s.matches = ss::search(window_text(s.search));
    std::vector<std::wstring> names;
    for (auto k : s.matches)
        names.push_back(design_kinds[k]);
    dropdown(s.palette, names);
    if (s.sample) {
        DestroyWindow(s.sample);
        s.sample = nullptr;
    }
    if (!s.matches.empty()) {
        auto k = s.matches[0];
        s.sample = create_design_component(s.page, 4900, k, design_kinds[k], 65);
        if (s.sample)
            SendMessageW(s.sample, WM_SETFONT, reinterpret_cast<WPARAM>(s.font.get()), FALSE);
    }
}

void palette_sample(SourcePage &s) {
    if (s.sample) {
        DestroyWindow(s.sample);
        s.sample = nullptr;
    }
    int i = dropdown_value(s.palette);
    if (i < 0 || i >= int(s.matches.size()))
        return;
    int k = s.matches[i];
    s.sample = create_design_component(s.page, 4900, k, design_kinds[k], 65);
    if (s.sample)
        SendMessageW(s.sample, WM_SETFONT, reinterpret_cast<WPARAM>(s.font.get()), FALSE);
    InvalidateRect(s.page, nullptr, FALSE);
}

void layout(SourcePage &s) {
    if (!s.canvas || !s.viewport || !s.group || !s.pick || !s.dpi || !s.palette)
        return;
    auto d = window_dpi(s.page);
    auto q = [d](int x) { return scale(x, d); };
    RECT r{};
    GetClientRect(s.page, &r);
    int w = int(r.right), ht = int(r.bottom), right = w - q(280);
    for (int i = 0; i < int(s.actions.size()); ++i)
        if (s.actions[i])
            place(s.actions[i], q(8 + i % 7 * 142), q(8 + i / 7 * 32), q(136), q(28));
    place(s.group, q(8), q(76), q(280), q(30));
    place(s.pick, q(294), q(76), q(300), q(30));
    place(s.dpi, q(600), q(76), q(150), q(30));
    for (int i = 0; i < 4; ++i)
        place(s.fields[i], q(8 + i * 100), q(128), q(94), q(28));
    int vw = std::max(q(100), right - q(30)), vh = std::max(q(180), ht - q(244)), cw = vw, ch = vh;
    for (auto i : s.visible) {
        auto item_rect = rect_for(s, i, false);
        cw = std::max(cw, int(item_rect.right) + origin(s));
        ch = std::max(ch, int(item_rect.bottom) + origin(s));
        if (s.compare) {
            auto a = rect_for(s, i, true);
            cw = std::max(cw, int(a.right) + origin(s));
            ch = std::max(ch, int(a.bottom) + origin(s));
        }
    }
    place(s.viewport, q(8), q(170), vw, vh);
    s.vertical.place(q(8) + vw, q(170), vh, d);
    s.horizontal.place(q(8), q(170) + vh, vw, d);
    s.vertical.set_range(ch, vh, q(24));
    s.horizontal.set_range(cw, vw, q(24));
    place(s.canvas, -s.horizontal.position(), -s.vertical.position(), cw, ch);
    place(s.search, right, q(76), q(270), q(30));
    place(s.palette, right, q(112), q(270), q(30));
    if (s.sample)
        place(s.sample, right + q(8), q(166), q(252), q(132));
    InvalidateRect(s.page, nullptr, FALSE);
}

void metric_text(SourcePage &s, std::wstring &out) {
    auto m = ss::metrics(s.model);
    std::set<int> gaps;
    int overlaps = 0;
    for (auto &p : m)
        if (std::find(s.visible.begin(), s.visible.end(), p.a) != s.visible.end()) {
            if (p.overlap)
                ++overlaps;
            else
                gaps.insert(p.gap);
        }
    out = L"Superposiciones: " + std::to_wstring(overlaps) + L" · separaciones: ";
    for (int g : gaps) {
        out += std::to_wstring(g) + L", ";
        if (out.size() > 100)
            break;
    }
    if (gaps.size() > 1)
        out += L"(revisar uniformidad)";
    if (!s.selected.empty() && s.primary < s.model.nodes.size()) {
        auto &n = s.model.nodes[s.primary];
        auto b = s.model.boxes[s.primary];
        out += L"\n" + wide(n.name) + L" · " + std::to_wstring(b.x) + L", " + std::to_wstring(b.y) + L" · " +
               std::to_wstring(b.width) + L" × " + std::to_wstring(b.height) + (n.logical ? L" DIP" : L" px");
        if (!n.label.empty()) {
            HDC dc = GetDC(s.canvas);
            if (dc) {
                auto old = SelectObject(dc, s.preview_font.get());
                SIZE sz{};
                auto text = wide(n.label);
                GetTextExtentPoint32W(dc, text.c_str(), int(text.size()), &sz);
                SelectObject(dc, old);
                ReleaseDC(s.canvas, dc);
                if (sz.cx + scale(20, s.simulated) > to_pixels(s, s.primary, b.width) ||
                    sz.cy > to_pixels(s, s.primary, b.height))
                    out += L" · posible texto recortado";
            }
        }
    }
}

struct LibraryHost {
    PagePtr page;
    ScrollBar vertical, horizontal;
    HWND viewport{};
    int width = 800, height = 1020;
};

void library_layout(HWND h, LibraryHost &s) {
    if (!s.viewport || !s.page)
        return;
    RECT r{};
    GetClientRect(h, &r);
    auto d = window_dpi(h);
    int bar = scale(14, d), w = std::max(1, int(r.right) - bar), ht = std::max(1, int(r.bottom) - bar),
        cw = std::max(w, scale(s.width, d)), ch = std::max(ht, scale(s.height, d));
    place(s.viewport, 0, 0, w, ht);
    s.vertical.place(w, 0, ht, d);
    s.horizontal.place(0, ht, w, d);
    s.vertical.set_range(ch, ht, scale(32, d));
    s.horizontal.set_range(cw, w, scale(32, d));
    place(s.page->hwnd, -s.horizontal.position(), -s.vertical.position(), cw, ch);
}

LRESULT CALLBACK library_proc(HWND h, UINT m, WPARAM w, LPARAM l) {
    auto s = reinterpret_cast<LibraryHost *>(GetWindowLongPtrW(h, GWLP_USERDATA));
    if (m == WM_NCCREATE) {
        s = static_cast<LibraryHost *>(reinterpret_cast<CREATESTRUCTW *>(l)->lpCreateParams);
        SetWindowLongPtrW(h, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(s));
    }
    if (!s)
        return DefWindowProcW(h, m, w, l);
    switch (m) {
    case WM_SIZE:
        library_layout(h, *s);
        return 0;
    case WM_NOTIFY:
        if (l && reinterpret_cast<NMHDR *>(l)->code == GDI_ENGINE_SCROLL_CHANGED) {
            library_layout(h, *s);
            return 0;
        }
        break;
    case WM_MOUSEWHEEL:
        s->vertical.wheel(GET_WHEEL_DELTA_WPARAM(w));
        return 0;
    case WM_MOUSEHWHEEL:
        s->horizontal.wheel(GET_WHEEL_DELTA_WPARAM(w), true);
        return 0;
    case WM_DPICHANGED: {
        auto r = reinterpret_cast<RECT *>(l);
        SetWindowPos(h, nullptr, r->left, r->top, r->right - r->left, r->bottom - r->top,
                     SWP_NOZORDER | SWP_NOACTIVATE);
        library_layout(h, *s);
        return 0;
    }
    case WM_ERASEBKGND:
        return 1;
    case WM_PAINT: {
        PaintScope p(h);
        if (p.dc())
            fill(p.dc(), p.dirty(), theme_for_window(h).background);
        return 0;
    }
    case WM_CLOSE:
        DestroyWindow(h);
        return 0;
    }
    return DefWindowProcW(h, m, w, l);
}

void show_library(SourcePage &s, bool icons) {
    PopupItem items[] = {{1, L"Tarjetas Predator"},
                         {2, L"Telemetría / gráficos"},
                         {3, L"RGB"},
                         {4, L"Controles avanzados"},
                         {5, L"Listas"},
                         {6, L"Catálogo de 70 controles"},
                         {7, L"Acciones y los 213 iconos"},
                         {8, L"OSD y bandeja"},
                         {9, L"Gráficos e históricos"},
                         {10, L"Progresos y variantes"},
                         {11, L"Tarjetas y extras"}};
    unsigned result = icons ? 7 : popup_menu(s.actions[11], items, int(std::size(items)));
    if (!result)
        return;
    auto create = result == 1    ? cards
                  : result == 2  ? telemetry
                  : result == 3  ? rgb
                  : result == 4  ? advanced
                  : result == 5  ? lists
                  : result == 6  ? catalog
                  : result == 7  ? actions
                  : result == 8  ? desktop
                  : result == 9  ? graphs
                  : result == 10 ? progress
                                 : extras;
    // Use the existing native demo pages, including their full icon catalog and real Predator painters.
    LibraryHost library;
    const int heights[] = {1020, 585, 635, 1595, 570, 918, 530, 1180, 600, 780, 690};
    library.height = heights[result - 1];
    auto instance = GetModuleHandleW(nullptr);
    WNDCLASSW wc{};
    wc.lpfnWndProc = library_proc;
    wc.hInstance = instance;
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.lpszClassName = L"GDI.Studio.Source.Library";
    if (!RegisterClassW(&wc) && GetLastError() != ERROR_CLASS_ALREADY_EXISTS)
        return;
    auto owner = GetAncestor(s.page, GA_ROOT);
    auto host = CreateWindowExW(WS_EX_TOOLWINDOW, wc.lpszClassName, L"Biblioteca GDIEngine · muestras reales",
                                WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN, CW_USEDEFAULT, CW_USEDEFAULT, 900, 780,
                                owner, nullptr, instance, &library);
    if (!host)
        return;
    library.viewport =
        CreateWindowExW(WS_EX_CONTROLPARENT, L"STATIC", L"", WS_CHILD | WS_VISIBLE | WS_CLIPCHILDREN, 0, 0, 1,
                        1, host, nullptr, instance, nullptr);
    if (!library.viewport || !library.vertical.create(host, 1, Axis::Vertical) ||
        !library.horizontal.create(host, 2, Axis::Horizontal)) {
        DestroyWindow(host);
        return;
    }
    library.page = create(library.viewport);
    if (!library.page) {
        DestroyWindow(host);
        return;
    }
    set_window_theme(host, inherited_dark(s.page).value_or(false));
    library_layout(host, library);
    ShowWindow(library.page->hwnd, SW_SHOW);
    ShowWindow(host, SW_SHOW);
    EnableWindow(owner, FALSE);
    MSG msg{};
    while (IsWindow(host)) {
        int r = GetMessageW(&msg, nullptr, 0, 0);
        if (r <= 0) {
            if (r == 0)
                PostQuitMessage(int(msg.wParam));
            break;
        }
        if (msg.message == WM_MOUSEWHEEL && GetAncestor(msg.hwnd, GA_ROOT) == host &&
            (GetKeyState(VK_CONTROL) < 0)) {
            library.vertical.wheel(GET_WHEEL_DELTA_WPARAM(msg.wParam));
            library_layout(host, library);
            continue;
        }
        if (!IsDialogMessageW(host, &msg)) {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
    }
    library.page.reset();
    if (IsWindow(host))
        DestroyWindow(host);
    EnableWindow(owner, TRUE);
    SetActiveWindow(owner);
}

LRESULT CALLBACK canvas_proc(HWND h, UINT m, WPARAM w, LPARAM l) {
    auto s = reinterpret_cast<SourcePage *>(GetWindowLongPtrW(h, GWLP_USERDATA));
    if (m == WM_NCCREATE) {
        s = static_cast<SourcePage *>(reinterpret_cast<CREATESTRUCTW *>(l)->lpCreateParams);
        SetWindowLongPtrW(h, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(s));
    }
    if (!s)
        return DefWindowProcW(h, m, w, l);
    switch (m) {
    case WM_NCDESTROY:
        detail::clear_preview_dpi(h);
        break;
    case WM_ERASEBKGND:
        return 1;
    case WM_PAINT: {
        PaintScope p(h);
        paint_frame(h, p.dc(), [&](HDC dc) {
            RECT r{};
            GetClientRect(h, &r);
            auto t = theme_for_window(h);
            fill(dc, r, t.surface);
            DrawContext c(dc, window_dpi(s->page), t);
            int o = origin(*s);
            auto ruler = [&](int start, const wchar_t *title) {
                c.text({start, 0, r.right, o / 2}, title, s->font.get(), t.text);
                bool logical = s->visible.empty() || s->model.nodes[s->visible[0]].logical;
                int unit = logical ? std::max(1, scale(10, s->simulated)) : 10;
                for (int x = start + o, n = 0; x < r.right && n < 8192; x += unit, n += 10) {
                    if (s->compare && start == 0 && x >= s->offset)
                        break;
                    int tick = n % 50 ? 3 : 7;
                    fill(dc, {x, o - tick, x + 1, o}, t.muted);
                    if (n % 50 == 0) {
                        auto a = std::to_wstring(n);
                        c.text({x + 1, o / 2, x + 42, o - 6}, a.c_str(), s->font.get(), t.muted);
                    }
                }
                for (int y = o, n = 0; y < r.bottom && n < 8192; y += unit, n += 10) {
                    fill(dc, {start + o - (n % 50 ? 3 : 7), y, start + o, y + 1}, t.muted);
                    if (n % 50 == 0) {
                        auto a = std::to_wstring(n);
                        c.text({start, y, start + o - 8, y + 18}, a.c_str(), s->font.get(), t.muted);
                    }
                }
            };
            if (s->compare) {
                ruler(0, L"Original");
                fill(dc, {s->offset, 0, s->offset + 1, r.bottom}, t.border);
            }
            ruler(s->offset, L"Edición");
            if (!s->interactive) {
                int step = std::max(4, scale(8, s->simulated));
                auto dirty = p.dirty();
                int y0 = o + std::max(0, int((dirty.top - o + step - 1) / step)) * step,
                    x0 = o + s->offset +
                         std::max(0, int((dirty.left - o - s->offset + step - 1) / step)) * step;
                for (int y = y0; y < std::min(r.bottom, dirty.bottom); y += step)
                    for (int x = x0; x < std::min(r.right, dirty.right); x += step)
                        SetPixelV(dc, x, y, t.border);
                for (auto i : s->selected) {
                    auto b = rect_for(*s, i, false);
                    InflateRect(&b, 2, 2);
                    fill(dc, {b.left, b.top, b.right, b.top + 1}, t.accent);
                    fill(dc, {b.left, b.bottom - 1, b.right, b.bottom}, t.accent);
                    fill(dc, {b.left, b.top, b.left + 1, b.bottom}, t.accent);
                    fill(dc, {b.right - 1, b.top, b.right, b.bottom}, t.accent);
                    fill(dc, {b.right - 5, b.bottom - 5, b.right, b.bottom}, t.accent);
                }
                if (s->guide_x >= 0)
                    fill(dc, {s->guide_x, 0, s->guide_x + 1, r.bottom}, t.accent);
                if (s->guide_y >= 0)
                    fill(dc, {0, s->guide_y, r.right, s->guide_y + 1}, t.accent);
            }
        });
        return 0;
    }
    case WM_MOUSEMOVE:
        if (s->drag) {
            int dx = from_pixels(*s, s->primary, GET_X_LPARAM(l) - s->start.x),
                dy = from_pixels(*s, s->primary, GET_Y_LPARAM(l) - s->start.y);
            auto b = s->drag_boxes;
            bool ok = true;
            for (auto i : s->selected) {
                if (s->resize) {
                    b[i].width += dx;
                    b[i].height += dy;
                } else {
                    b[i].x += dx;
                    b[i].y += dy;
                }
                if (!ss::valid_box(b[i]))
                    ok = false;
            }
            if (ok) {
                s->model.boxes = std::move(b);
                auto r = rect_for(*s, s->primary, false);
                s->guide_x = s->guide_y = -1;
                for (auto i : s->visible)
                    if (!s->selected.count(i)) {
                        auto other = rect_for(*s, i, false);
                        for (int x : {int(other.left), int(other.right)})
                            if (x == r.left || x == r.right)
                                s->guide_x = x;
                        for (int y : {int(other.top), int(other.bottom)})
                            if (y == r.top || y == r.bottom)
                                s->guide_y = y;
                    }
                place_previews(*s);
                sync_fields(*s);
            }
            return 0;
        }
        break;
    case WM_LBUTTONUP:
        if (s->drag) {
            auto after = s->model.boxes;
            s->model.boxes = s->drag_boxes;
            s->drag = false;
            s->guide_x = s->guide_y = -1;
            s->model.update(std::move(after));
            ReleaseCapture();
            place_previews(*s);
            sync_fields(*s);
            return 0;
        }
        break;
    case WM_CAPTURECHANGED:
    case WM_CANCELMODE:
        if (s->drag) {
            s->drag = false;
            s->model.boxes = s->drag_boxes;
            s->guide_x = s->guide_y = -1;
            place_previews(*s);
            sync_fields(*s);
        }
        break;
    case WM_MOUSEWHEEL:
        s->vertical.wheel(GET_WHEEL_DELTA_WPARAM(w));
        return 0;
    case WM_MOUSEHWHEEL:
        s->horizontal.wheel(GET_WHEEL_DELTA_WPARAM(w), true);
        return 0;
    case WM_KEYDOWN:
        if (!s->interactive && (w == VK_LEFT || w == VK_RIGHT || w == VK_UP || w == VK_DOWN)) {
            s->model.move(s->selected,
                          w == VK_LEFT    ? -1
                          : w == VK_RIGHT ? 1
                                          : 0,
                          w == VK_UP     ? -1
                          : w == VK_DOWN ? 1
                                         : 0);
            place_previews(*s);
            sync_fields(*s);
            return 0;
        }
        break;
    }
    return DefWindowProcW(h, m, w, l);
}

LRESULT CALLBACK proc(HWND h, UINT m, WPARAM w, LPARAM l) {
    auto s = reinterpret_cast<SourcePage *>(GetWindowLongPtrW(h, GWLP_USERDATA));
    if (m == WM_NCCREATE) {
        s = static_cast<SourcePage *>(reinterpret_cast<CREATESTRUCTW *>(l)->lpCreateParams);
        SetWindowLongPtrW(h, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(s));
        s->page = h;
    }
    if (!s)
        return DefWindowProcW(h, m, w, l);
    switch (m) {
    case WM_CREATE: {
        WNDCLASSW wc{};
        wc.lpfnWndProc = canvas_proc;
        wc.hInstance = GetModuleHandleW(nullptr);
        wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
        wc.lpszClassName = L"GDI.Studio.Source.Canvas";
        if (!RegisterClassW(&wc) && GetLastError() != ERROR_CLASS_ALREADY_EXISTS)
            return -1;
        s->viewport =
            CreateWindowExW(WS_EX_CONTROLPARENT, L"STATIC", L"", WS_CHILD | WS_VISIBLE | WS_CLIPCHILDREN, 0,
                            0, 1, 1, h, nullptr, wc.hInstance, nullptr);
        if (!s->viewport || !s->vertical.create(h, 580, Axis::Vertical) ||
            !s->horizontal.create(h, 581, Axis::Horizontal))
            return -1;
        s->canvas = CreateWindowExW(WS_EX_CONTROLPARENT, wc.lpszClassName, L"Vista C++",
                                    WS_CHILD | WS_VISIBLE | WS_CLIPCHILDREN | WS_TABSTOP, 0, 0, 1, 1,
                                    s->viewport, nullptr, wc.hInstance, s);
        if (!s->canvas)
            return -1;
        const wchar_t *labels[] = {L"Abrir CPP/HPP",
                                   L"Guardar",
                                   L"Guardar como",
                                   L"Comparar código",
                                   L"Deshacer",
                                   L"Rehacer",
                                   L"Modo interactivo",
                                   L"Original / edición",
                                   L"Alinear",
                                   L"Aplicar X/Y/W/H",
                                   L"Seleccionar todo",
                                   L"Biblioteca Predator",
                                   L"Copiar ejemplo C++",
                                   L"Iconografía"};
        for (int i = 0; i < 14; ++i) {
            s->actions[i] = create_action_button(h, Open + i, labels[i]);
            if (!s->actions[i])
                return -1;
        }
        const wchar_t *empty[] = {L"Sin archivo"};
        const wchar_t *dpi[] = {L"96 DPI · 100 %", L"120 DPI · 125 %", L"144 DPI · 150 %",
                                L"192 DPI · 200 %"};
        s->group = create_dropdown(h, Group, empty, 1, 0);
        s->pick = create_dropdown(h, Pick, empty, 1, 0);
        s->dpi = create_dropdown(h, Dpi, dpi, 4, 0);
        s->search = create_search_input(h, Search);
        s->palette = create_dropdown(h, Palette, empty, 1, 0);
        for (int i = 0; i < 4; ++i)
            s->fields[i] = create_input(h, Field + i, L"", true);
        if (!s->group || !s->pick || !s->dpi || !s->search || !s->palette)
            return -1;
        for (auto a : s->fields)
            if (!a)
                return -1;
        s->font.reset(create_font(window_dpi(h)));
        for (auto a : s->actions)
            SendMessageW(a, WM_SETFONT, reinterpret_cast<WPARAM>(s->font.get()), FALSE);
        for (auto a : s->fields)
            SendMessageW(a, WM_SETFONT, reinterpret_cast<WPARAM>(s->font.get()), FALSE);
        for (auto a : {s->group, s->pick, s->dpi, s->search, s->palette})
            SendMessageW(a, WM_SETFONT, reinterpret_cast<WPARAM>(s->font.get()), FALSE);
        update_palette(*s);
        sync_groups(*s);
        layout(*s);
        return 0;
    }
    case WM_SIZE:
        layout(*s);
        return 0;
    case WM_NOTIFY:
        if (l && reinterpret_cast<NMHDR *>(l)->code == GDI_ENGINE_SCROLL_CHANGED) {
            layout(*s);
            return 0;
        }
        break;
    case WM_DPICHANGED_AFTERPARENT: {
        auto f = GdiOwner<HFONT>(create_font(window_dpi(h)));
        if (f) {
            for (auto a : s->actions)
                SendMessageW(a, WM_SETFONT, reinterpret_cast<WPARAM>(f.get()), FALSE);
            for (auto a : s->fields)
                SendMessageW(a, WM_SETFONT, reinterpret_cast<WPARAM>(f.get()), FALSE);
            for (auto a : {s->group, s->pick, s->dpi, s->search, s->palette, s->sample})
                if (a)
                    SendMessageW(a, WM_SETFONT, reinterpret_cast<WPARAM>(f.get()), FALSE);
            s->font = std::move(f);
        }
        layout(*s);
        return 0;
    }
    case WM_COMMAND: {
        int id = LOWORD(w), code = HIWORD(w);
        if (id == Search && code == EN_CHANGE && s->search && s->palette) {
            update_palette(*s);
            layout(*s);
            return 0;
        }
        if (code == CBN_SELCHANGE) {
            if (id == Group)
                choose_group(*s, dropdown_value(s->group));
            if (id == Pick) {
                int i = dropdown_value(s->pick);
                if (i >= 0 && i < int(s->visible.size()))
                    select_one(*s, s->visible[i], GetKeyState(VK_CONTROL) < 0);
            }
            if (id == Dpi) {
                unsigned d[] = {96, 120, 144, 192};
                s->simulated = d[std::clamp(dropdown_value(s->dpi), 0, 3)];
                rebuild(*s);
            }
            if (id == Palette) {
                palette_sample(*s);
                layout(*s);
            }
            return 0;
        }
        if (code != BN_CLICKED)
            return 0;
        switch (id) {
        case Open:
            open_file(*s);
            break;
        case Save:
            save_file(*s, false);
            break;
        case SaveAs:
            save_file(*s, true);
            break;
        case Diff:
            dlg(*s, L"Comparación diferencial", diff_text(*s));
            break;
        case Undo:
        case Redo:
            if (s->model.history(id == Redo)) {
                place_previews(*s);
                sync_fields(*s);
            }
            break;
        case Mode:
            s->interactive = !s->interactive;
            SetWindowTextW(s->actions[6], s->interactive ? L"Modo diseño" : L"Modo interactivo");
            rebuild(*s);
            break;
        case Compare:
            s->compare = !s->compare;
            rebuild(*s);
            break;
        case Align:
            if (!s->interactive) {
                PopupItem items[] = {{1, L"Izquierda"}, {2, L"Arriba"}, {3, L"Derecha"}, {4, L"Abajo"}};
                auto a = popup_menu(s->actions[8], items, 4);
                if (a && s->model.align(s->selected, int(a) - 1)) {
                    place_previews(*s);
                    sync_fields(*s);
                }
            }
            break;
        case Apply:
            if (!s->interactive && !s->selected.empty()) {
                int v[4]{};
                bool ok = true;
                for (int i = 0; i < 4; ++i)
                    ok = read_numeric_input(s->fields[i], i < 2 ? 0 : 1, 8192, v[i]) && ok;
                if (ok) {
                    auto b = s->model.boxes;
                    b[s->primary] = {v[0], v[1], v[2], v[3]};
                    if (s->model.update(std::move(b))) {
                        place_previews(*s);
                        sync_fields(*s);
                    }
                }
            }
            break;
        case SelectAll:
            if (!s->interactive) {
                s->selected.clear();
                for (auto i : s->visible)
                    if (s->model.nodes[i].editable)
                        s->selected.insert(i);
                if (!s->selected.empty())
                    s->primary = *s->selected.begin();
                sync_fields(*s);
            }
            break;
        case Library:
            show_library(*s, false);
            break;
        case IconLibrary:
            show_library(*s, true);
            break;
        case CopySample: {
            int i = dropdown_value(s->palette);
            if (i >= 0 && i < int(s->matches.size())) {
                int k = s->matches[i];
                auto &e = component_catalog[k];
                DesignDocument d;
                d.width = 480;
                d.height = 340;
                d.add(k, {12, 12, 220, design_demo_height(k)}, e.name);
                auto sample_code = export_design_cpp(d);
                detail::copy_clipboard_text(h, sample_code);
                dlg(*s, L"Ejemplo C++ copiado",
                    std::wstring(e.headers) + L"\n" + e.api + L"\n" + e.dimensions + L"\n" + e.events +
                        L"\n" + e.properties +
                        L"\nEjemplo independiente; adapta parent, ID y datos antes de insertarlo.");
            }
        } break;
        }
        return 0;
    }
    case WM_ERASEBKGND:
        return 1;
    case WM_PAINT: {
        PaintScope p(h);
        paint_frame(h, p.dc(), [&](HDC dc) {
            RECT r{};
            GetClientRect(h, &r);
            auto t = theme_for_window(h);
            auto d = window_dpi(h);
            auto q = [d](int x) { return scale(x, d); };
            fill(dc, r, t.background);
            DrawContext c(dc, d, t);
            const wchar_t *fields[] = {L"X", L"Y", L"Ancho", L"Alto"};
            for (int i = 0; i < 4; ++i)
                c.text({q(8 + i * 100), q(107), q(102 + i * 100), q(127)}, fields[i], s->font.get(), t.muted);
            auto name = s->path.empty() ? std::wstring(L"Sin archivo") : s->path.filename().wstring();
            name += L" · paso 1 px/DIP";
            c.text({q(420), q(116), r.right - q(290), q(160)}, name.c_str(), s->font.get(), t.text);
            std::wstring metrics;
            metric_text(*s, metrics);
            c.text({q(8), r.bottom - q(58), r.right - q(10), r.bottom - q(30)}, metrics.c_str(),
                   s->font.get(), t.text, DT_WORDBREAK | DT_NOPREFIX);
            c.text({q(8), r.bottom - q(30), r.right - q(10), r.bottom - q(4)}, s->status.c_str(),
                   s->font.get(), t.muted);
            int i = dropdown_value(s->palette);
            if (i >= 0 && i < int(s->matches.size())) {
                auto &e = component_catalog[s->matches[i]];
                std::wstring desc = std::wstring(e.name) + L"\n\n" + e.headers + L"\n\n" + e.api + L"\n\n" +
                                    e.dimensions + L"\n\n" + e.events + L"\n\n" + e.properties;
                c.text({r.right - q(270), q(312), r.right - q(12), r.bottom - q(65)}, desc.c_str(),
                       s->font.get(), t.text, DT_WORDBREAK | DT_NOPREFIX);
            }
        });
        return 0;
    }
    default:
        if (m == gdi_engine_theme_changed()) {
            InvalidateRect(h, nullptr, FALSE);
            InvalidateRect(s->canvas, nullptr, FALSE);
            return 0;
        }
        break;
    }
    return DefWindowProcW(h, m, w, l);
}
}

PagePtr source_editor(HWND h) {
    return make_page<SourcePage>(h, L"GDI.Studio.Source", proc, L"Asistencia visual C++");
}

bool smoke_source_editor(HWND h) {
    auto s = reinterpret_cast<SourcePage *>(GetWindowLongPtrW(h, GWLP_USERDATA));
    if (!s ||
        !s->model.load(
            "void f(){auto a=create_action_button(parent,1,L\"Test\");place(a,scale(12,dpi),scale(20,dpi),scale(120,dpi),scale(32,dpi));auto b=create_slider(parent,2,0,100,50);place(b,scale(12,dpi),scale(60,dpi),scale(120,dpi),scale(32,dpi));}"))
        return false;
    sync_groups(*s);
    bool ok = s->visible.size() == 2 && s->previews.size() == 2 && s->previews[0] && s->previews[1];
    s->selected = {0, 1};
    ok = s->model.move(s->selected, 1, 1) && ok;
    s->simulated = 144;
    s->compare = true;
    rebuild(*s);
    ok = s->old_previews.size() == 2 && s->old_previews[0] && window_dpi(s->previews[0]) == 144 && ok;
    ok = s->model.history(false) && s->model.output() == s->model.original && ok;
    s->compare = false;
    s->simulated = 96;
    s->model = ss::Model{};
    sync_groups(*s);
    return ok;
}

bool source_can_leave(HWND h) {
    auto s = reinterpret_cast<SourcePage *>(GetWindowLongPtrW(h, GWLP_USERDATA));
    return !s || discard(*s);
}
}
