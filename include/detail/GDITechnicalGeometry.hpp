#pragma once

// Shared 24-unit paths; no platform dependency or runtime state.
namespace gdi_engine::technical_geometry {
template <class Draw> inline void usb(Draw &c) {
    // The three distinct solid terminals remain legible at 16 px.
    c.line(12, 6, 12, 21);
    c.path({{5, 11}, {5, 13}, {12, 17}});
    c.path({{19, 9}, {19, 10}, {12, 13}});
    c.solid({{12, 2}, {9, 7}, {15, 7}});
    c.filled_circle(5, 10, 2);
    c.solid({{17, 5}, {21, 5}, {21, 9}, {17, 9}});
    c.filled_circle(12, 21, 2);
}

template <class Draw> inline void bluetooth(Draw &c) {
    c.path({{6, 6}, {18, 16}, {12, 21}, {12, 3}, {18, 8}, {6, 18}});
}

template <class Draw> inline void sun(Draw &c) {
    c.circle(12, 12, 5);
    c.line(12, 2, 12, 5);
    c.line(12, 19, 12, 22);
    c.line(2, 12, 5, 12);
    c.line(19, 12, 22, 12);
    c.line(4, 4, 6, 6);
    c.line(18, 18, 20, 20);
    c.line(4, 20, 6, 18);
    c.line(18, 6, 20, 4);
}

template <class Draw> inline void battery_body(Draw &c) {
    c.rounded(2, 6, 20, 18, 3);
    c.solid({{20, 10}, {22, 10}, {22, 14}, {20, 14}});
}

template <class Draw> inline void battery_charge(Draw &c) {
    battery_body(c);
    c.solid({{12, 8}, {8, 13}, {11, 13}, {10, 16}, {15, 11}, {12, 11}});
}

template <class Draw> inline void battery_level(Draw &c, unsigned percent) {
    battery_body(c);
    if (percent <= 100) {
        const int x = 4 + static_cast<int>(percent) * 14 / 100;
        if (x > 4)
            c.solid({{4, 8}, {x, 8}, {x, 16}, {4, 16}});
    }
}

template <class Draw> inline void gpu(Draw &c) {
    c.rounded(3, 5, 22, 18, 3);
    c.line(3, 3, 3, 21);
    c.path({{7, 18}, {7, 21}, {16, 21}, {16, 18}});
    c.circle(8, 11, 3);
    c.circle(17, 11, 3);
    if (c.size_pixels() > 24) {
        c.filled_circle(8, 11, 1);
        c.filled_circle(17, 11, 1);
    }
}

template <class Draw> inline void fan_compact(Draw &c) {
    c.circle(12, 12, 2);
    c.curve(10, 8, {{5, 5}, {8, 2}, {12, 3}, {16, 4}, {16, 7}, {13, 9}});
    c.curve(16, 11, {{20, 8}, {22, 12}, {21, 15}, {20, 19}, {16, 20}, {14, 16}});
    c.curve(11, 16, {{12, 20}, {8, 22}, {5, 19}, {2, 16}, {4, 12}, {8, 12}});
}

template <class Draw> inline void temperature(Draw &c) {
    c.line(9, 15, 9, 6);
    c.curve(9, 6, {{9, 2}, {15, 2}, {15, 6}});
    c.line(15, 6, 15, 15);
    c.curve(15, 15, {{19, 18}, {17, 22}, {12, 22}, {7, 22}, {5, 18}, {9, 15}});
    c.line(12, 9, 12, 18);
    c.filled_circle(12, 18, 2);
}

template <class Draw> inline void lock(Draw &c, bool locked) {
    c.rounded(5, 10, 19, 21, 3);
    c.line(8, 10, 8, 6);
    c.curve(8, 6, {{8, 2}, {16, 2}, {16, 6}});
    if (locked)
        c.line(16, 6, 16, 10);
    c.line(12, 14, 12, 17);
}

template <class Draw> inline void copy(Draw &c) {
    c.rounded(8, 8, 21, 21, 3);
    c.path({{5, 16}, {3, 16}, {3, 3}, {16, 3}, {16, 5}});
}

template <class Draw> inline void paste(Draw &c) {
    c.path({{8, 5}, {5, 5}, {5, 21}, {19, 21}, {19, 5}, {16, 5}});
    c.rounded(8, 3, 16, 7, 2);
    if (c.size_pixels() > 20) {
        c.line(8, 12, 16, 12);
        c.line(8, 16, 14, 16);
    }
}

template <class Draw> inline void terminal(Draw &c) {
    c.rounded(2, 4, 22, 20, 3);
    c.path({{6, 8}, {10, 12}, {6, 16}});
    c.line(13, 16, 18, 16);
}
}
