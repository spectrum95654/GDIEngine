#pragma once
// Editing transactions for Studio. No HWNDs, timers or graphics resources.
#include "GDIStudioModel.hpp"

namespace gdi_engine {
class DesignSelection {
    std::vector<unsigned> ids_;

public:
    const std::vector<unsigned> &ids() const noexcept {
        return ids_;
    }

    bool contains(unsigned id) const noexcept {
        return std::find(ids_.begin(), ids_.end(), id) != ids_.end();
    }

    void clear() noexcept {
        ids_.clear();
    }

    void set(unsigned id) {
        ids_.clear();
        if (id)
            ids_.push_back(id);
    }

    void toggle(unsigned id) {
        if (!id)
            return;
        auto p = std::find(ids_.begin(), ids_.end(), id);
        if (p == ids_.end())
            ids_.push_back(id);
        else
            ids_.erase(p);
    }

    void all(const DesignDocument &d) {
        clear();
        for (auto &n : d.nodes)
            ids_.push_back(n.id);
    }

    void prune(const DesignDocument &d) {
        ids_.erase(std::remove_if(ids_.begin(), ids_.end(),
                                  [&](unsigned id) {
                                      return std::none_of(d.nodes.begin(), d.nodes.end(),
                                                          [&](const auto &n) { return n.id == id; });
                                  }),
                   ids_.end());
    }

    unsigned primary() const noexcept {
        return ids_.empty() ? 0 : ids_.back();
    }
};

inline unsigned design_free_group(const DesignDocument &d) noexcept {
    for (unsigned g = 1; g <= 257; ++g)
        if (std::none_of(d.nodes.begin(), d.nodes.end(), [&](const auto &n) { return n.group == g; }))
            return g;
    return 0;
}

inline void design_expand_groups(const DesignDocument &d, DesignSelection &s) {
    auto original = s.ids();
    for (auto id : original)
        for (auto &n : d.nodes)
            if (n.id == id && n.group)
                for (auto &member : d.nodes)
                    if (member.group == n.group && !s.contains(member.id))
                        s.toggle(member.id);
}

inline bool design_group(DesignDocument &d, const DesignSelection &s, bool grouped) {
    if (grouped && s.ids().size() < 2)
        return false;
    unsigned group = grouped ? design_free_group(d) : 0;
    if (grouped && !group)
        return false;
    bool changed = false;
    for (auto &n : d.nodes)
        if (s.contains(n.id) && n.group != group) {
            n.group = group;
            changed = true;
        }
    return changed;
}

inline bool design_anchors(DesignDocument &d, const DesignSelection &s, unsigned anchors) {
    if (anchors > 15)
        return false;
    bool changed = false;
    for (auto &n : d.nodes)
        if (s.contains(n.id) && n.anchors != anchors) {
            n.anchors = anchors;
            changed = true;
        }
    return changed;
}
enum class DesignAlign { Left, Right, Top, Bottom, CenterX, CenterY, DistributeX, DistributeY };

inline bool design_same_panel(const DesignDocument &d, const DesignSelection &s, unsigned &parent,
                              int &slot) noexcept {
    bool found = false;
    for (auto &n : d.nodes)
        if (s.contains(n.id)) {
            if (!found) {
                parent = n.parent;
                slot = n.slot;
                found = true;
            } else if (parent != n.parent || slot != n.slot)
                return false;
        }
    return found;
}

inline std::vector<DesignNode> design_copy(const DesignDocument &d, const DesignSelection &s) {
    std::vector<DesignNode> result;
    for (const auto &n : d.nodes) {
        bool copy = s.contains(n.id);
        for (auto id : s.ids())
            copy = copy || d.descendant(n.id, id);
        if (copy)
            result.push_back(n);
    }
    for (auto &n : result)
        if (n.parent &&
            std::none_of(result.begin(), result.end(), [&](auto &p) { return p.id == n.parent; })) {
            n.parent = 0;
            n.slot = 0;
        }
    return result;
}

// Transactional paste with fresh identifiers for the entire subtree. Children
// keep local coordinates; only roots receive the clipboard offset.
inline bool design_paste(DesignDocument &d, DesignSelection &selection, const std::vector<DesignNode> &nodes,
                         int offset = 12) {
    if (nodes.empty() || nodes.size() > 256 - d.nodes.size() || d.next > 65535 ||
        nodes.size() > 65536u - d.next)
        return false;
    DesignDocument clipboard;
    clipboard.width = d.width;
    clipboard.height = d.height;
    clipboard.nodes = nodes;
    if (!clipboard.valid_all())
        return false;
    int left = d.width, top = d.height, right = 0, bottom = 0;
    for (auto &n : nodes)
        if (!n.parent) {
            left = std::min(left, n.bounds.x);
            top = std::min(top, n.bounds.y);
            right = std::max(right, n.bounds.x + n.bounds.width);
            bottom = std::max(bottom, n.bounds.y + n.bounds.height);
        }
    const int dx = std::clamp(offset, -left, d.width - right),
              dy = std::clamp(offset, -top, d.height - bottom);
    DesignDocument next = d;
    DesignSelection result;
    std::vector<std::pair<unsigned, unsigned>> groups, ids;
    for (auto &n : nodes)
        ids.push_back({n.id, next.next++});
    auto map = [&](unsigned id) {
        for (auto p : ids)
            if (p.first == id)
                return p.second;
        return 0u;
    };
    for (auto n : nodes) {
        if (n.group) {
            auto it =
                std::find_if(groups.begin(), groups.end(), [&](auto pair) { return pair.first == n.group; });
            if (it == groups.end()) {
                auto group = design_free_group(next);
                if (!group)
                    return false;
                groups.push_back({n.group, group});
                n.group = group;
            } else
                n.group = it->second;
        }
        n.id = map(n.id);
        if (n.parent)
            n.parent = map(n.parent);
        else {
            n.bounds.x += dx;
            n.bounds.y += dy;
            result.toggle(n.id);
        }
        next.nodes.push_back(n);
    }
    if (!next.valid_all())
        return false;
    d = std::move(next);
    selection = std::move(result);
    return true;
}

inline bool design_delete(DesignDocument &d, const DesignSelection &s) {
    bool changed = false;
    for (auto id : s.ids())
        changed = d.erase(id) || changed;
    return changed;
}

inline bool design_order(DesignDocument &d, const DesignSelection &s, bool front) {
    auto before = d.nodes;
    std::stable_partition(d.nodes.begin(), d.nodes.end(),
                          [&](const auto &n) { return front ? !s.contains(n.id) : s.contains(n.id); });
    for (std::size_t i = 0; i < before.size(); ++i)
        if (before[i].id != d.nodes[i].id)
            return true;
    return false;
}

inline bool design_align(DesignDocument &d, const DesignSelection &s, DesignAlign action) {
    unsigned parent = 0;
    int slot = 0;
    if (!design_same_panel(d, s, parent, slot))
        return false;
    auto area = d.extent(parent, slot);
    std::vector<DesignNode *> nodes;
    for (auto &n : d.nodes)
        if (s.contains(n.id))
            nodes.push_back(&n);
    if (nodes.size() < 2)
        return false;
    int left = area.width, top = area.height, right = 0, bottom = 0;
    for (auto n : nodes) {
        auto b = n->bounds;
        left = std::min(left, b.x);
        top = std::min(top, b.y);
        right = std::max(right, b.x + b.width);
        bottom = std::max(bottom, b.y + b.height);
    }
    bool changed = false;
    if (action == DesignAlign::DistributeX || action == DesignAlign::DistributeY) {
        if (nodes.size() < 3)
            return false;
        bool x = action == DesignAlign::DistributeX;
        auto pos = [x](auto n) { return x ? n->bounds.x : n->bounds.y; };
        auto size = [x](auto n) { return x ? n->bounds.width : n->bounds.height; };
        std::stable_sort(nodes.begin(), nodes.end(), [&](auto a, auto b) { return pos(a) < pos(b); });
        int start = x ? left : top, end = x ? right : bottom, total = 0;
        for (auto n : nodes)
            total += size(n);
        if (total > end - start)
            return false;
        int used = 0, gap = end - start - total;
        for (std::size_t i = 0; i < nodes.size(); ++i) {
            auto n = nodes[i];
            int at = start + used + int(std::int64_t(gap) * i / (nodes.size() - 1));
            int &v = x ? n->bounds.x : n->bounds.y;
            changed |= v != at;
            v = at;
            used += size(n);
        }
        return changed;
    }
    for (auto n : nodes) {
        auto b = n->bounds;
        switch (action) {
        case DesignAlign::Left:
            b.x = left;
            break;
        case DesignAlign::Right:
            b.x = right - b.width;
            break;
        case DesignAlign::Top:
            b.y = top;
            break;
        case DesignAlign::Bottom:
            b.y = bottom - b.height;
            break;
        case DesignAlign::CenterX:
            b.x = (left + right - b.width) / 2;
            break;
        case DesignAlign::CenterY:
            b.y = (top + bottom - b.height) / 2;
            break;
        default:
            break;
        }
        changed |= !(b == n->bounds);
        n->bounds = b;
    }
    return changed;
}

// Translate the selection as a single unit, clamped to the canvas.
inline bool design_move(DesignDocument &d, const DesignSelection &s, int dx, int dy) {
    unsigned parent = 0;
    int slot = 0;
    if (!design_same_panel(d, s, parent, slot))
        return false;
    auto area = d.extent(parent, slot);
    int l = area.width, t = area.height, r = 0, b = 0;
    bool found = false;
    for (auto &n : d.nodes)
        if (s.contains(n.id)) {
            found = true;
            l = std::min(l, n.bounds.x);
            t = std::min(t, n.bounds.y);
            r = std::max(r, n.bounds.x + n.bounds.width);
            b = std::max(b, n.bounds.y + n.bounds.height);
        }
    if (!found)
        return false;
    dx = std::clamp(dx, -l, area.width - r);
    dy = std::clamp(dy, -t, area.height - b);
    if (!dx && !dy)
        return false;
    for (auto &n : d.nodes)
        if (s.contains(n.id)) {
            n.bounds.x += dx;
            n.bounds.y += dy;
        }
    return true;
}

// Snap only to the nearest edge/center of a non-selected sibling. The existing
// 4-DIP grid remains the fallback; no persistent constraint or extra HWND.
struct DesignSnap {
    Box bounds{};
    int vertical = -1, horizontal = -1;
};

inline DesignSnap design_snap(const DesignDocument &d, const DesignSelection &sel, Box desired,
                              int threshold = 4) noexcept {
    unsigned parent = 0;
    int slot = 0;
    design_same_panel(d, sel, parent, slot);
    auto area = d.extent(parent, slot);
    if (area.width < 16 || area.height < 16)
        return {};
    DesignSnap r{d.fit(desired, 4, parent, slot)};
    r.bounds.width = std::clamp(desired.width, 16, area.width);
    r.bounds.height = std::clamp(desired.height, 16, area.height);
    r.bounds.x = std::clamp(r.bounds.x, 0, area.width - r.bounds.width);
    r.bounds.y = std::clamp(r.bounds.y, 0, area.height - r.bounds.height);
    threshold = std::clamp(threshold, 0, 16);
    int bestx = threshold + 1, besty = threshold + 1, dx = 0, dy = 0;
    const int xs[] = {desired.x, desired.x + desired.width / 2, desired.x + desired.width},
              ys[] = {desired.y, desired.y + desired.height / 2, desired.y + desired.height};
    for (const auto &n : d.nodes) {
        if (sel.contains(n.id) || n.parent != parent || n.slot != slot)
            continue;
        auto b = n.bounds;
        const int tx[] = {b.x, b.x + b.width / 2, b.x + b.width},
                  ty[] = {b.y, b.y + b.height / 2, b.y + b.height};
        for (int a : xs)
            for (int v : tx) {
                int distance = std::abs(v - a);
                if (distance < bestx && desired.x + v - a >= 0 &&
                    desired.x + v - a + desired.width <= area.width) {
                    bestx = distance;
                    dx = v - a;
                    r.vertical = v;
                }
            }
        for (int a : ys)
            for (int v : ty) {
                int distance = std::abs(v - a);
                if (distance < besty && desired.y + v - a >= 0 &&
                    desired.y + v - a + desired.height <= area.height) {
                    besty = distance;
                    dy = v - a;
                    r.horizontal = v;
                }
            }
    }
    if (r.vertical >= 0)
        r.bounds.x = desired.x + dx;
    if (r.horizontal >= 0)
        r.bounds.y = desired.y + dy;
    return r;
}
enum class DesignTemplate { Settings, Telemetry, Inventory };

inline DesignDocument design_template(DesignTemplate t) {
    DesignDocument d;
    d.width = 640;
    d.height = 480;
    switch (t) {
    case DesignTemplate::Settings:
        d.add(5, {16, 16, 400, 32}, L"Configuración");
        d.add(1, {16, 68, 300, 32}, L"Activar función");
        d.add(2, {16, 116, 300, 32}, L"Nivel");
        d.add(8, {16, 164, 300, 32}, L"Perfil");
        d.add(0, {492, 428, 132, 36}, L"Aplicar");
        break;
    case DesignTemplate::Telemetry:
        d.add(5, {16, 16, 400, 32}, L"Telemetría");
        d.add(28, {16, 56, 392, 192}, L"Histórico");
        d.add(31, {424, 56, 200, 192}, L"Uso");
        d.add(26, {16, 264, 608, 200}, L"Sensores");
        break;
    case DesignTemplate::Inventory:
        d.add(5, {16, 16, 400, 32}, L"Inventario");
        d.add(13, {16, 56, 420, 32}, L"Buscar");
        d.add(0, {452, 56, 172, 32}, L"Actualizar");
        d.add(26, {16, 104, 608, 300}, L"Dispositivos");
        d.add(0, {492, 428, 132, 36}, L"Aplicar");
        break;
    }
    return d;
}

}
