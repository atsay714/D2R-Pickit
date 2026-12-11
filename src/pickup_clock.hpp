#pragma once
#include <Windows.h>
#include <cstdint>

namespace Reimagined::PickupTiming {
using ClockFn = std::uint64_t(*)() noexcept;
inline auto SystemNow() noexcept -> std::uint64_t { return GetTickCount64(); }
// One monotonic clock for hooks, bridge calls and scheduled item scans.
inline ClockFn Clock = SystemNow;
inline auto Now() noexcept -> std::uint64_t { return Clock(); }
}
