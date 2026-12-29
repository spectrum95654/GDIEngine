#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <initializer_list>
#include <new>
#include <utility>

namespace gdi_engine::detail {
// UI-thread-owned, exact-size allocations. The budget counts coverage payload only.
// Invalid/pending entries are never returned as hits.
// Family + geometry parameters isolate different renderers, even when IDs coincide.
enum class IconFamily : std::uint8_t {
    Basic,
    Module,
    Emblem,
    Cooling,
    RgbDevice,
    RgbLabel,
    Power,
    Profile,
    Osd,
    PredatorExtra,
    Action,
    List,
    Caption,
    UiDetail,
    Notice
};
inline constexpr int uniform_icon_scale = 20;

constexpr bool uniform_icon_stroke(IconFamily family) noexcept {
    return family != IconFamily::Osd && family != IconFamily::Emblem;
}

struct IconKey {
    IconFamily family{};
    unsigned variant = 0;
    int grid = 24, stroke = 2;

    constexpr bool operator==(const IconKey &o) const noexcept {
        return family == o.family && variant == o.variant && grid == o.grid && stroke == o.stroke;
    }
};

// Color arguments are canonical 0x00RRGGBB. Exactly the existing 4x4 blend.
class CoveragePalette {
    std::array<std::uint32_t, 17> colors_{};
    std::uint32_t ink_ = 0, paper_ = 0;
    bool valid_ = false;

public:
    const std::array<std::uint32_t, 17> &get(std::uint32_t ink, std::uint32_t paper) noexcept {
        if (valid_ && ink_ == ink && paper_ == paper)
            return colors_;
        ink_ = ink;
        paper_ = paper;
        valid_ = true;
        for (unsigned w = 0; w < colors_.size(); ++w) {
            std::uint32_t color = 0;
            for (unsigned shift : {0u, 8u, 16u})
                color |= ((((ink >> shift) & 255u) * w + ((paper >> shift) & 255u) * (16 - w) + 8) / 16)
                         << shift;
            colors_[w] = color;
        }
        return colors_;
    }

    void clear() noexcept {
        valid_ = false;
    }
};

template <class Key, int Slots = 8> class IconCache {
public:
    static constexpr int max_icon = 256, slots = Slots;
    static constexpr std::size_t default_budget = 128u * 1024u;

    struct Entry {
        Key key{};
        int size = 0;
        bool ready = false;
        std::uint64_t age = 0;
        std::unique_ptr<std::uint8_t[]> coverage;
    };

private:
    std::array<Entry, slots> entries_{};
    std::size_t budget_ = default_budget, bytes_ = 0;
    std::uint64_t clock_ = 0;

    static std::size_t payload(int size) noexcept {
        return static_cast<std::size_t>(size) * size;
    }

    void touch(Entry &e) noexcept {
        e.age = ++clock_;
    }

    Entry *oldest() noexcept {
        Entry *oldest_cache_entry = nullptr;
        for (auto &e : entries_)
            if (e.coverage && (!oldest_cache_entry || e.age < oldest_cache_entry->age))
                oldest_cache_entry = &e;
        return oldest_cache_entry;
    }

public:
    explicit IconCache(std::size_t budget = default_budget) noexcept : budget_(budget) {}

    IconCache(const IconCache &) = delete;
    IconCache &operator=(const IconCache &) = delete;

    std::size_t bytes() const noexcept {
        return bytes_;
    }

    std::size_t budget() const noexcept {
        return budget_;
    }

    bool can_cache(int size) const noexcept {
        return size > 0 && size <= max_icon && payload(size) <= budget_;
    }

    void discard(Entry &e) noexcept {
        if (e.coverage) {
            bytes_ -= payload(e.size);
            e.coverage.reset();
        }
        e.size = 0;
        e.ready = false;
        e.age = 0;
    }

    void clear() noexcept {
        for (auto &e : entries_)
            discard(e);
        clock_ = 0;
    }

    void set_budget(std::size_t n) noexcept {
        budget_ = n;
        while (bytes_ > budget_)
            discard(*oldest());
    }

    const Entry *find(Key key, int size) noexcept {
        for (auto &e : entries_)
            if (e.ready && e.size == size && e.key == key) {
                touch(e);
                return &e;
            }
        return nullptr;
    }

    Entry *prepare(Key key, int size) noexcept {
        if (!can_cache(size))
            return nullptr;
        const auto n = payload(size);
        while (bytes_ > budget_ - n)
            discard(*oldest());
        Entry *slot = nullptr;
        for (auto &e : entries_)
            if (!e.coverage) {
                slot = &e;
                break;
            }
        if (!slot) {
            slot = oldest();
            discard(*slot);
        }
        std::unique_ptr<std::uint8_t[]> p(new (std::nothrow) std::uint8_t[n]);
        if (!p)
            return nullptr;
        slot->coverage = std::move(p);
        slot->key = key;
        slot->size = size;
        slot->ready = false;
        touch(*slot);
        bytes_ += n;
        return slot;
    }

    void commit(Entry &e) noexcept {
        e.ready = true;
    }
};
}
