#pragma once
#include <algorithm>
#include <cstdint>

namespace gdi_engine {
enum class LoadingShape { Ring, Arc, Dots, Segments, DoubleArc, Pulse };

struct LoadingStyle {
    LoadingShape shape = LoadingShape::Ring;
    int thickness = 2;
    unsigned fps = 30, period_ms = 900;
    bool clockwise = true;
};

constexpr unsigned loading_interval(LoadingStyle s) noexcept {
    return (1000u + std::clamp(s.fps, 1u, 60u) - 1) / std::clamp(s.fps, 1u, 60u);
}

constexpr unsigned loading_phase(std::uint64_t now, LoadingStyle s) noexcept {
    const auto period = std::clamp(s.period_ms, 100u, 60000u);
    const auto p = static_cast<unsigned>((now % period) * 1000u / period);
    return s.clockwise ? p : (1000u - p) % 1000u;
}
}
