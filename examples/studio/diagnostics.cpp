#include "GDIAction.hpp"
#include "studio.hpp"
#include "GDITheme.hpp"
#include <psapi.h>
#include <sstream>
#include <cwchar>
#include <filesystem>
#include <string>
#include <vector>
using namespace gdi_engine;

namespace {
struct State {
    HWND report{}, measure{}, run{}, stress{}, inspect{}, png_quick{}, png_full{}, png_status{};
};

// Retain the optional child handle across page changes, not across Studio runs.
struct BenchmarkRun {
    HANDLE process{};
    std::wstring csv;

    ~BenchmarkRun() {
        if (process)
            CloseHandle(process);
    }
};

BenchmarkRun png_run;

void layout(HWND h, State &s) {
    auto d = GetDpiForWindow(h);
    auto p = [d](int x) { return scale(x, d); };
    RECT r{};
    GetClientRect(h, &r);
    place(s.measure, p(12), p(12), p(200), p(34));
    place(s.run, p(220), p(12), p(260), p(34));
    place(s.stress, p(12), p(54), p(200), p(34));
    place(s.inspect, p(220), p(54), p(260), p(34));
    place(s.png_quick, p(12), p(96), p(200), p(34));
    place(s.png_full, p(220), p(96), p(260), p(34));
    place(s.png_status, p(12), p(138), p(468), p(34));
    place(s.report, p(12), p(184), std::max(1, static_cast<int>(r.right) - p(24)),
          std::max(1, static_cast<int>(r.bottom) - p(196)));
}

// Optional external test: no PNG decoder is linked into Studio or GDIEngine.
void png_status(State &s) {
    if (!png_run.process) {
        SetWindowTextW(s.report, L"No se ha iniciado una comparación en esta sesión.");
        return;
    }
    DWORD code = 0;
    const auto wait = WaitForSingleObject(png_run.process, 0);
    std::wstring status;
    if (wait == WAIT_TIMEOUT)
        status = L"Comparación en ejecución.";
    else if (wait != WAIT_OBJECT_0 || !GetExitCodeProcess(png_run.process, &code))
        status = L"No se pudo consultar el resultado.";
    else if (code == 0)
        status = L"Comparación completada correctamente. CSV disponible.";
    else
        status =
            L"Comparación fallida. No utilices el CSV parcial. Código de salida: " + std::to_wstring(code);
    status += L"\r\nCSV: " + png_run.csv;
    SetWindowTextW(s.report, status.c_str());
}

void launch_png(State &s, bool quick) {
    if (png_run.process) {
        if (WaitForSingleObject(png_run.process, 0) != WAIT_OBJECT_0) {
            png_status(s);
            return;
        }
    }

    std::vector<wchar_t> module(32768);
    const DWORD n = GetModuleFileNameW(nullptr, module.data(), static_cast<DWORD>(module.size()));
    if (!n || n >= module.size()) {
        SetWindowTextW(s.report, L"No se pudo localizar GDIStudio.exe.");
        return;
    }
    const auto exe =
        std::filesystem::path(std::wstring(module.data(), n)).parent_path() / L"gdi_engine_glyph_vs_png.exe";
    const DWORD attr = GetFileAttributesW(exe.c_str());
    if (attr == INVALID_FILE_ATTRIBUTES || (attr & FILE_ATTRIBUTE_DIRECTORY)) {
        SetWindowTextW(
            s.report,
            L"Comparador opcional no instalado.\r\nDescarga el artefacto benchmark-x64 de GDIEngine audit x64 y extrae ambos ejecutables en la misma carpeta.");
        return;
    }
    // Reserve a unique report beside the portable executable; no common dialog.
    SYSTEMTIME now{};
    GetLocalTime(&now);
    wchar_t stamp[64]{};
    swprintf_s(stamp, 64, L"%04u%02u%02u-%02u%02u%02u-%03u-%lu", static_cast<unsigned>(now.wYear),
               static_cast<unsigned>(now.wMonth), static_cast<unsigned>(now.wDay),
               static_cast<unsigned>(now.wHour), static_cast<unsigned>(now.wMinute),
               static_cast<unsigned>(now.wSecond), static_cast<unsigned>(now.wMilliseconds),
               GetCurrentProcessId());
    std::filesystem::path file;
    for (unsigned attempt = 0; attempt < 100; ++attempt) {
        const auto name = std::wstring(quick ? L"glyph-vs-png-smoke-" : L"glyph-vs-png-") + stamp + L"-" +
                          std::to_wstring(attempt) + L".csv";
        file = exe.parent_path() / name;
        HANDLE reservation =
            CreateFileW(file.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, nullptr);
        if (reservation != INVALID_HANDLE_VALUE) {
            CloseHandle(reservation);
            break;
        }
        const DWORD error = GetLastError();
        file.clear();
        if (error != ERROR_FILE_EXISTS && error != ERROR_ALREADY_EXISTS) {
            const auto message =
                L"No se pudo crear el CSV junto a GDIStudio. Extrae los ejecutables en una carpeta con permisos de escritura. Error Win32: " +
                std::to_wstring(error);
            SetWindowTextW(s.report, message.c_str());
            return;
        }
    }
    if (file.empty()) {
        SetWindowTextW(s.report, L"No se pudo reservar un nombre de CSV único.");
        return;
    }
    std::wstring command = L"\"" + exe.wstring() + L"\" \"" + file.wstring() + L"\"";
    if (quick)
        command += L" --quick";
    STARTUPINFOW startup{};
    startup.cb = sizeof(startup);
    PROCESS_INFORMATION process{};
    if (!CreateProcessW(exe.c_str(), command.data(), nullptr, nullptr, FALSE, CREATE_NEW_CONSOLE, nullptr,
                        nullptr, &startup, &process)) {
        const DWORD code = GetLastError();
        DeleteFileW(file.c_str());
        const auto error = L"No se pudo iniciar el comparador. Error Win32: " + std::to_wstring(code);
        SetWindowTextW(s.report, error.c_str());
        return;
    }
    CloseHandle(process.hThread);
    if (png_run.process)
        CloseHandle(png_run.process);
    png_run.process = process.hProcess;
    png_run.csv = file.wstring();
    const auto status =
        L"Comparación iniciada en un proceso independiente.\r\n" +
        std::wstring(quick ? L"Modo rápido.\r\n" : L"Modo completo (incluye 60 s de reposo).\r\n") +
        L"CSV de destino: " + file.wstring() +
        L"\r\nEl resultado solo será válido si el ejecutable termina correctamente. Evita otras tareas durante la medición.";
    SetWindowTextW(s.report, status.c_str());
}

void snapshot(State &s) {
    PROCESS_MEMORY_COUNTERS_EX m{};
    m.cb = sizeof(m);
    auto proc = GetCurrentProcess();
    wchar_t text[512]{};
    if (GetProcessMemoryInfo(proc, reinterpret_cast<PROCESS_MEMORY_COUNTERS *>(&m), sizeof(m)))
        swprintf_s(
            text, 512,
            L"Proceso Studio (no un consumidor mínimo)\r\nWorking set: %llu KiB\r\nMemoria privada: %llu KiB\r\nGDI: %lu\r\nUSER: %lu\r\nDIB frame/raster/stroke (KiB): %llu / %llu / %llu\r\n",
            static_cast<unsigned long long>(m.WorkingSetSize / 1024),
            static_cast<unsigned long long>(m.PrivateUsage / 1024), GetGuiResources(proc, GR_GDIOBJECTS),
            GetGuiResources(proc, GR_USEROBJECTS),
            static_cast<unsigned long long>(paint_cache_stats().frame / 1024),
            static_cast<unsigned long long>(paint_cache_stats().raster / 1024),
            static_cast<unsigned long long>(paint_cache_stats().stroke / 1024));
    else
        wcscpy_s(text, 512, L"Error leyendo memoria");
    SetWindowTextW(s.report, text);
}

void stress(HWND h, State &s) {
    auto host = CreateWindowW(L"STATIC", L"", WS_CHILD | WS_CLIPCHILDREN, 0, 0, 720, 700, h, nullptr,
                              GetModuleHandleW(nullptr), nullptr);
    if (!host) {
        SetWindowTextW(s.report, L"No se pudo crear el entorno de prueba.");
        return;
    }
    using Factory = studio::PagePtr (*)(HWND);
    const Factory pages[] = {studio::controls,   studio::progress,        studio::extras,    studio::cards,
                             studio::advanced,   studio::graphs,          studio::telemetry, studio::rgb,
                             studio::lists,      studio::actions,         studio::desktop,   studio::icons,
                             studio::scrollbars, studio::next_generation, studio::catalog,   studio::themes,
                             studio::designer};
    auto cycle = [&]() {
        for (auto make : pages) {
            auto page = make(host);
            if (!page)
                return false;
            place(page->hwnd, 0, 0, 720, 700);
            RedrawWindow(page->hwnd, nullptr, nullptr, RDW_INVALIDATE | RDW_ALLCHILDREN | RDW_UPDATENOW);
        }
        GdiFlush();
        return true;
    };
    auto proc = GetCurrentProcess();
    bool ok = cycle();
    auto g = GetGuiResources(proc, GR_GDIOBJECTS), u = GetGuiResources(proc, GR_USEROBJECTS);
    unsigned cycles = 0;
    for (; ok && cycles < 8; ++cycles)
        ok = cycle();
    auto g2 = GetGuiResources(proc, GR_GDIOBJECTS), u2 = GetGuiResources(proc, GR_USEROBJECTS);
    DestroyWindow(host);
    wchar_t b[512]{};
    swprintf_s(
        b, 512,
        L"Estrés bajo demanda (host oculto; no prueba la interacción)\r\nCiclos: %u / 8\r\nGDI: %lu -> %lu\r\nUSER: %lu -> %lu\r\n%s",
        cycles, g, g2, u, u2,
        ok && g == g2 && u == u2 ? L"Recuentos estables"
                                 : L"Revisar resultados: fallo de creación o diferencia de recursos");
    SetWindowTextW(s.report, b);
}

void inventory(State &s) {
    SetWindowTextW(
        s.report,
        L"Cobertura de Studio (18 secciones)\r\nControles / Progreso y variantes / Tarjetas y extras / Tarjetas originales\r\nCurvas y matrices / Gráficos e históricos / Telemetría\r\nRGB / Listas originales / Acciones y diálogos / OSD y bandeja\r\nIconos / Scrollbars / Rendimiento\r\n26 módulos opcionales; catálogo de 70 tipos en 10 categorías; diseñador, editor de temas y componentes v0.9. Las variantes de API y los servicios especializados tienen páginas propias.\r\nDPI: el motor utiliza el DPI real de Windows. Pruebe moviendo la ventana entre pantallas con distintos escalados.\r\nLa prueba de geometría portátil cubre 100, 125, 150 y 200 %.");
}

LRESULT CALLBACK proc(HWND h, UINT m, WPARAM w, LPARAM l) {
    auto s = reinterpret_cast<State *>(GetWindowLongPtrW(h, GWLP_USERDATA));
    if (m == WM_NCCREATE) {
        s = static_cast<State *>(reinterpret_cast<CREATESTRUCTW *>(l)->lpCreateParams);
        SetWindowLongPtrW(h, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(s));
    }
    if (!s)
        return DefWindowProcW(h, m, w, l);
    switch (m) {
    case WM_CREATE: {
        auto add = [&](int id, const wchar_t *cls, const wchar_t *title, DWORD style) {
            return CreateWindowW(cls, title, WS_CHILD | WS_VISIBLE | WS_TABSTOP | style, 0, 0, 1, 1, h,
                                 reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)), GetModuleHandleW(nullptr),
                                 nullptr);
        };
        s->measure = create_action_button(h, 1, L"Medir recursos",
                                          {Action::Refresh, ActionRole::Secondary, true, true});
        s->run = create_action_button(h, 2, L"Ejecutar benchmark (CSV)");
        s->stress = create_action_button(h, 4, L"Estrés de recursos",
                                         {Action::Refresh, ActionRole::Secondary, true, true});
        s->inspect = create_action_button(h, 5, L"Inventario de cobertura");
        s->png_quick = create_action_button(h, 6, L"Glyph vs. PNG (rápido)");
        s->png_full = create_action_button(h, 7, L"Glyph vs. PNG (completo)");
        s->png_status = create_action_button(h, 8, L"Consultar resultado de la comparación");
        s->report =
            add(3, L"EDIT", L"", ES_MULTILINE | ES_READONLY | ES_AUTOVSCROLL | ES_AUTOHSCROLL | WS_BORDER);
        if (!s->measure || !s->run || !s->report || !s->stress || !s->inspect || !s->png_quick ||
            !s->png_full || !s->png_status)
            return -1;
        layout(h, *s);
        snapshot(*s);
        return 0;
    }
    case WM_SIZE:
        layout(h, *s);
        return 0;
    case WM_DPICHANGED_AFTERPARENT:
        layout(h, *s);
        return 0;
    case WM_COMMAND:
        if (HIWORD(w) == BN_CLICKED) {
            if (LOWORD(w) == 1)
                snapshot(*s);
            else if (LOWORD(w) == 4) {
                EnableWindow(s->stress, FALSE);
                stress(h, *s);
                EnableWindow(s->stress, TRUE);
            } else if (LOWORD(w) == 5)
                inventory(*s);
            else if (LOWORD(w) == 8)
                png_status(*s);
            else if (LOWORD(w) == 6 || LOWORD(w) == 7)
                launch_png(*s, LOWORD(w) == 6);
            else if (LOWORD(w) == 2) {
                SetWindowTextW(s->report, L"Ejecutando prueba bajo demanda...");
                UpdateWindow(s->report);
                EnableWindow(s->run, FALSE);
                std::ostringstream out;
                int code = studio::benchmark(out);
                auto result = out.str();
                std::wstring text;
                for (char c : result) {
                    if (c == '\n')
                        text += L'\r';
                    text += static_cast<wchar_t>(static_cast<unsigned char>(c));
                }
                if (code)
                    text += L"\r\nERROR: benchmark incompleto.";
                SetWindowTextW(s->report, text.c_str());
                EnableWindow(s->run, TRUE);
            }
        }
        return 0;
    case WM_PAINT: {
        PaintScope p(h);
        if (p.dc())
            fill(p.dc(), p.dirty(), effective_window_theme(inherited_dark(h).value_or(false)).background);
        return 0;
    }
    case WM_ERASEBKGND:
        return 1;
    }
    return DefWindowProcW(h, m, w, l);
}
}

studio::PagePtr studio::diagnostics(HWND parent) {
    return make_page<State>(parent, L"GDI.Studio.Diagnostics", proc, L"Rendimiento");
}
