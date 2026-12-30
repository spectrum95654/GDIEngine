#pragma once
#include "GDIUI.hpp"
#include "GDIHistory.hpp"
#include "GDIStrokeModel.hpp"

namespace gdi_engine {
// No sampling or scheduling. Caller owns the data, timestamps, font, and theme.
// Preserves first/last/extrema per pixel and breaks at missing values.
void temperature_chart(HDC dc, RECT bounds, unsigned dpi, HFONT font, const Theme &theme,
                       const TemperatureHistory &data, std::uint64_t now, StrokeStyle stroke = {},
                       unsigned minimum = 20) noexcept; // Lowest axis value; lower readings still extend it.

// Samples share an index axis; missing flags are optional (nonzero = missing).
// Host owns all arrays; no copy, sampling, scheduling or export.
struct ChartSeriesView {
    const int *values;
    const unsigned char *missing;
    std::size_t count;
    COLORREF color;
};

void series_chart(HDC dc, RECT bounds, unsigned dpi, const Theme &theme, const ChartSeriesView *series,
                  std::size_t count, int minimum, int maximum, StrokeStyle stroke = {}) noexcept;
}

namespace gdi_engine {
struct ChartBar {
    const wchar_t *label;
    int value;
    COLORREF color = CLR_INVALID;
};

// Axis uses a zero baseline clipped to [minimum,maximum]. Borrowed data.
void bar_chart(HDC dc, RECT bounds, unsigned dpi, const Theme &theme, HFONT font, const ChartBar *bars,
               int count, int minimum, int maximum, bool horizontal = false) noexcept;
// No axes or background fill; preserves extrema and missing-data gaps.
void sparkline(HDC dc, RECT bounds, unsigned dpi, const ChartSeriesView &series, int minimum, int maximum,
               StrokeStyle stroke = {1, true}) noexcept;
}

#include "GDIVisualModels.hpp"

namespace gdi_engine {
struct ChartSlice {
    double value;
    COLORREF color;
};

// Borrowed data, caller owns interaction and viewport. All painters preserve DC state.
void area_chart(HDC, RECT, unsigned, const Theme &, const ChartSeriesView &, int minimum, int maximum,
                const ChartViewport *viewport = nullptr) noexcept;
void circular_chart(HDC, RECT, unsigned, const Theme &, const ChartSlice *, std::size_t, bool ring = true,
                    double hole = .65) noexcept;
void gauge_chart(HDC, RECT, unsigned, const Theme &, HFONT, double value, double minimum, double maximum,
                 COLORREF ink = CLR_INVALID, bool semicircle = false) noexcept;
void chart_inspection(HDC, RECT, unsigned, const Theme &, HFONT, const ChartSeriesView &, int minimum,
                      int maximum, const ChartViewport &, std::size_t sample) noexcept;
void chart_reference(HDC, RECT, unsigned, const Theme &, int value, int minimum, int maximum,
                     COLORREF color = CLR_INVALID) noexcept;
void radar_chart(HDC, RECT, unsigned, const Theme &, const double *, std::size_t,
                 COLORREF = CLR_INVALID) noexcept;
void heatmap_chart(HDC, RECT, unsigned, const Theme &, const double *, int rows, int columns, double minimum,
                   double maximum, COLORREF cold, COLORREF hot) noexcept;
// Row-major [bar][series]; non-negative values, common maximum. Histogram takes precomputed bins.
void stacked_chart(HDC, RECT, unsigned, const Theme &, const double *, int bars, int series, const COLORREF *,
                   double maximum) noexcept;
void histogram_chart(HDC, RECT, unsigned, const Theme &, const double *, std::size_t, double maximum,
                     COLORREF = CLR_INVALID) noexcept;
}

#include "GDITechnicalModel.hpp"

namespace gdi_engine {
// Independent axes, borrowed XY points, no background work. Values outside axes are omitted.
void scatter_chart(HDC, RECT, unsigned, const Theme &, const TechnicalPoint *, std::size_t,
                   const TechnicalAxis &, const TechnicalAxis &, COLORREF = CLR_INVALID) noexcept;
// x = radians clockwise from east; y = magnitude. Invalid points break the line.
void polar_chart(HDC, RECT, unsigned, const Theme &, const TechnicalPoint *, std::size_t,
                 const TechnicalAxis &, COLORREF = CLR_INVALID) noexcept;
}

#include "GDIScientificModel.hpp"

namespace gdi_engine {
struct ScientificAxis {
    TechnicalAxis range;
    const wchar_t *label = nullptr;
    COLORREF color = CLR_INVALID;
};

struct ScientificSeries {
    const TechnicalPoint *points = nullptr;
    std::size_t count = 0;
    unsigned axis = 0;
    COLORREF color = CLR_INVALID;
    bool connected = true;
    ScientificGeometry *cache = nullptr;
    std::uint64_t revision = 0;
};

struct ScientificArrow {
    ScientificVector vector;
    unsigned axis = 0;
    COLORREF color = CLR_INVALID;
};

struct ScientificBand {
    double minimum = 0, maximum = 0;
    unsigned axis = 0;
    COLORREF color = CLR_INVALID;
};

// Shared X, up to four independent Y axes. Bands drawn behind curves; arrows
// use data-space endpoints. Cached geometry is optional and caller-owned.
void scientific_chart(HDC, RECT, unsigned, const Theme &, HFONT, const ScientificAxis &x,
                      const ScientificAxis *y, unsigned axes, const ScientificSeries *series,
                      std::size_t count, const ScientificArrow *arrows = nullptr, std::size_t arrow_count = 0,
                      const ScientificBand *bands = nullptr, std::size_t band_count = 0) noexcept;
}
