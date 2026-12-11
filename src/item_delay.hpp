#pragma once
#include "item_retry.hpp"
#include <algorithm>

namespace RuffnecKk::AutoPickup {
// Identity-only observation history. Call under the collector-state mutex.
// A completed enumeration retires absent/replaced items; partial scans do not.
class ItemVisibilityDelay {
public:
    static constexpr std::size_t Capacity = 1024;
    static constexpr std::uint32_t MaximumMs = 10000;
    static auto Add(std::uint64_t now, std::uint64_t duration) noexcept -> std::uint64_t {
        const auto maximum = (std::numeric_limits<std::uint64_t>::max)();
        return duration > maximum - now ? maximum : now + duration;
    }
    void Reset() noexcept { entries_ = {}; lastNow_ = serial_ = 0; }
    auto Begin(std::uint64_t now) noexcept -> std::uint64_t {
        if (now < lastNow_ || serial_ == UINT64_MAX) Reset();
        lastNow_ = now;
        return ++serial_;
    }
    void Touch(PickupIdentity key, std::uint64_t serial) noexcept {
        for (auto& entry : entries_) if (entry.used && entry.key == key) entry.seen = serial;
    }
    auto Ready(PickupIdentity key, std::uint64_t now, std::uint32_t delay,
               std::uint64_t serial, bool discover) noexcept -> bool {
        if (!key.Valid()) return false;
        Entry* available{};
        for (auto& entry : entries_) {
            if (entry.used && entry.key == key) {
                entry.seen = entry.eligible = serial;
                return (discover || !entry.attempted) && now >= Add(entry.firstSeen, delay);
            }
            if (!entry.used && !available) available = &entry;
        }
        // Never evict a live timer under pressure, or allow untracked items through.
        if (!delay) return discover; // A tail never starts collecting unrelated new loot.
        if (!discover || !available) return false;
        *available = {true, false, key, now, serial, serial};
        return false;
    }
    void Attempted(PickupIdentity key) noexcept {
        for (auto& entry : entries_) if (entry.used && entry.key == key) entry.attempted = true;
    }
    // Nonzero means known items still need revalidation; the timestamp may be overdue.
    auto Complete(std::uint32_t player, std::uint64_t serial, std::uint64_t now,
                  std::uint32_t delay) noexcept -> std::uint64_t {
        std::uint64_t pending{};
        for (auto& entry : entries_) {
            if (!entry.used || entry.key.player != player) continue;
            if (entry.seen != serial) { entry = {}; continue; }
            if (!entry.attempted && entry.eligible == serial)
                pending = (std::max)(pending, Add((std::max)(now, Add(entry.firstSeen, delay)), 1));
        }
        return pending;
    }
private:
    struct Entry {
        bool used{}, attempted{};
        PickupIdentity key{};
        std::uint64_t firstSeen{}, seen{}, eligible{};
    };
    std::array<Entry, Capacity> entries_{};
    std::uint64_t lastNow_{}, serial_{};
};
}
