#include "studio.hpp"
#include "GDIUI.hpp"
#include "GDIPredator.hpp"
#include "GDIChart.hpp"
#include <psapi.h>
#include <iostream>
#include <cstdint>
using namespace gdi_engine;

namespace {

struct Sample {
    std::uint64_t cpu = 0;
    SIZE_T working = 0, private_bytes = 0;
    DWORD gdi = 0, user = 0;
    LARGE_INTEGER time{};
    bool valid = false;
};

Sample sample() {
    Sample s;
    GdiFlush();
    FILETIME c{}, e{}, k{}, u{};
    PROCESS_MEMORY_COUNTERS_EX m{};
    m.cb = sizeof(m);
    auto proc = GetCurrentProcess();
    if (!GetProcessTimes(proc, &c, &e, &k, &u) ||
        !GetProcessMemoryInfo(proc, reinterpret_cast<PROCESS_MEMORY_COUNTERS *>(&m), sizeof(m)) ||
        !QueryPerformanceCounter(&s.time))
        return s;
    auto ticks = [](FILETIME t) {
        return (static_cast<std::uint64_t>(t.dwHighDateTime) << 32) | t.dwLowDateTime;
    };
    s.cpu = ticks(k) + ticks(u);
    s.working = m.WorkingSetSize;
    s.private_bytes = m.PrivateUsage;
    s.gdi = GetGuiResources(proc, GR_GDIOBJECTS);
    s.user = GetGuiResources(proc, GR_USEROBJECTS);
    s.valid = true;
    return s;
}

template <class Work>
void measure(std::ostream &out, bool &failed, const char *mode, unsigned dpi, int iterations, Work work) {
    LARGE_INTEGER f{};
    if (!QueryPerformanceFrequency(&f)) {
        failed = true;
        return;
    }
    auto a = sample();
    for (int i = 0; i < iterations; ++i)
        work(i);
    auto b = sample();
    if (!a.valid || !b.valid) {
        out << "Metric collection failed\n";
        failed = true;
        return;
    }
    out << mode << ',' << dpi << ',' << iterations << ','
        << 1000.0 * (b.time.QuadPart - a.time.QuadPart) / f.QuadPart << ',' << (b.cpu - a.cpu) / 10000.0
        << ',' << a.working << ',' << b.working << ',' << a.private_bytes << ',' << b.private_bytes << ','
        << a.gdi << ',' << b.gdi << ',' << a.user << ',' << b.user << '\n';
}
}

int studio::benchmark(std::ostream &out) {
    bool failed = false;
    DibSurface target;
    if (!target.ensure(nullptr, 512))
        return 1;
    auto dc = target.dc();
    out << "mode,dpi,iterations,wall_ms,cpu_ms,ws_before,ws_after,private_before,private_after,gdi_before,gdi_after,user_before,user_after\n";
    for (unsigned dpi : {96u, 144u, 192u}) {
        int size = scale(16, dpi);
        IconWorkspace cache;
        auto icons = [&](int i, IconWorkspace *c) {
            for (int j = 0; j < 6; ++j)
                draw(dc, 28 + j * 60, 30, size, static_cast<Glyph>(j),
                     i % 2 ? RGB(0, 100, 180) : RGB(40, 40, 40), RGB(255, 255, 255), c);
        };
        measure(out, failed, "uncached", dpi, 2000, [&](int i) { icons(i, nullptr); });
        measure(out, failed, "cache_cold_and_warm", dpi, 2000, [&](int i) { icons(i, &cache); });
        cache.release_scratch();
        measure(out, failed, "cache_warm", dpi, 2000, [&](int i) { icons(i, &cache); });
        Theme theme;
        GdiOwner<HFONT> font(create_font(dpi));
        DrawContext canvas(dc, dpi, theme, &cache);
        auto frame = [&](int i) {
            for (int j = 0; j < 8; ++j)
                canvas.button({10, 10 + j * 40, 260, 46 + j * 40}, L"Control", font.get(), Glyph::Memory,
                              {i % 2 != 0, false, false, false});
        };
        measure(out, failed, "full_repaint", dpi, 1000, frame);
        measure(out, failed, "region_repaint", dpi, 1000, [&](int i) {
            DcState state(dc);
            if (state) {
                IntersectClipRect(dc, 10, 90, 260, 126);
                frame(i);
            }
        });
        cache.clear();
        // Actual advanced chart workload, full and dirty-region repaint. Same inputs
        // in scalar/SSE2 builds; compare CSVs with the existing A/B option.
        auto charts = [&](int i) {
            auto t = i % 2 ? dark_theme() : light_theme();
            int samples[] = {10, 60, 30, 95, 20, 72, 50, 85};
            ChartSeriesView v{samples, nullptr, 8, t.accent};
            ChartSlice slices[] = {{40, t.accent}, {30, t.muted}, {30, t.border}};
            double radar[] = {.4, .7, .9, .3, .8};
            area_chart(dc, {0, 0, 320, 180}, dpi, t, v, 0, 100);
            circular_chart(dc, {320, 0, 512, 180}, dpi, t, slices, 3);
            gauge_chart(dc, {0, 180, 180, 360}, dpi, t, font.get(), 68, 0, 100);
            radar_chart(dc, {180, 180, 360, 360}, dpi, t, radar, 5);
        };
        charts(0);
        charts(1);
        measure(out, failed, "advanced_charts_full", dpi, 100, charts);
        measure(out, failed, "advanced_charts_region", dpi, 100, [&](int i) {
            DcState state(dc);
            if (state) {
                IntersectClipRect(dc, 80, 40, 160, 120);
                charts(i);
            }
        });
        release_paint_surfaces();
        // A realistic mixture of navigation and profile glyphs, at the original icon sizes.
        auto &shared = shared_icon_workspace();
        const auto saved_budget = shared.cache_budget();
        shared.clear();
        const auto specialized = [&](int i) {
            const auto ink = i % 2 ? RGB(0, 100, 180) : RGB(40, 40, 40);
            const auto paper = RGB(255, 255, 255);
            for (int j = 0; j < 5; ++j) {
                draw_predator(
                    dc, 50 + j * 95, 65, scale(40, dpi),
                    static_cast<PredatorGlyph>(static_cast<unsigned>(PredatorGlyph::ModuleLighting) + j), ink,
                    paper);
                draw_predator(
                    dc, 50 + j * 95, 180, scale(34, dpi),
                    static_cast<PredatorGlyph>(static_cast<unsigned>(PredatorGlyph::ProfileEco) + j), ink,
                    paper);
            }
        };
        shared.set_cache_budget(0);
        measure(out, failed, "specialized_uncached", dpi, 2000, specialized);
        shared.set_cache_budget(saved_budget);
        shared.clear();
        specialized(0);
        const auto before = shared.stats();
        measure(out, failed, "specialized_cache_warm", dpi, 2000, specialized);
        const auto after = shared.stats();
        if (after.hits - before.hits != 20000 || after.misses != before.misses ||
            after.coverage_bytes > saved_budget)
            failed = true;
        shared.clear();
        // Compare a complete walk of the old and expanded basic catalogues with equal pass counts.
        for (unsigned count : {37u, static_cast<unsigned>(Glyph::Count)}) {
            IconWorkspace catalog_cache;
            const auto walk = [&](int i) {
                for (unsigned j = 0; j < count; ++j) {
                    draw(dc, 32, 32, size, static_cast<Glyph>(j), i % 2 ? RGB(0, 100, 180) : RGB(40, 40, 40),
                         RGB(255, 255, 255), &catalog_cache);
                }
            };
            measure(out, failed, count == 37 ? "catalog_37" : "catalog_113", dpi, 100, walk);
            if (catalog_cache.coverage_bytes() > catalog_cache.cache_budget())
                failed = true;
        }
    }
    measure(out, failed, "idle_harness", 96, 1, [](int) { Sleep(1000); });
    return failed ? 2 : 0;
}
