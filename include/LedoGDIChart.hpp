#pragma once
#include "LedoGDIUI.hpp"
#include "LedoGDIHistory.hpp"
#include "LedoGDIStrokeModel.hpp"
namespace ledo_gdi {
// No sampling or scheduling. Caller owns the data, timestamps, font, and theme.
// Preserves first/last/extrema per pixel and breaks at missing values.
void temperature_chart(HDC dc,RECT bounds,unsigned dpi,HFONT font,const Theme& theme,
                       const TemperatureHistory& data,std::uint64_t now,StrokeStyle stroke={})noexcept;
// Samples share an index axis; missing flags are optional (nonzero = missing).
// Host owns all arrays; no copy, sampling, scheduling or export.
struct ChartSeriesView {const int* values;const unsigned char* missing;std::size_t count;COLORREF color;};
void series_chart(HDC dc,RECT bounds,unsigned dpi,const Theme& theme,const ChartSeriesView* series,std::size_t count,int minimum,int maximum,StrokeStyle stroke={}) noexcept;
}

namespace ledo_gdi {
struct ChartBar {const wchar_t* label;int value;COLORREF color=CLR_INVALID;};
// Axis uses a zero baseline clipped to [minimum,maximum]. Borrowed data.
void bar_chart(HDC dc,RECT bounds,unsigned dpi,const Theme& theme,HFONT font,const ChartBar* bars,int count,int minimum,int maximum,bool horizontal=false) noexcept;
// No axes or background fill; preserves extrema and missing-data gaps.
void sparkline(HDC dc,RECT bounds,unsigned dpi,const ChartSeriesView& series,int minimum,int maximum,StrokeStyle stroke={1,true}) noexcept;
}
