#pragma once
#include <D2RLPlugin/api.h>
#include <cstddef>
#include <cstdint>

namespace Reimagined::SdkStats {
// Append-only Stat service ABI 1 prefix from official PluginSDK 0.5.0.
// Keep the ABI 3 SDK pinned so D2RLoader 1.3.1 remains supported.
// Result::Success = 0; ValueKind::Effective = 1. Only readUnitStat is used.
using ReadFn = std::uint32_t(__cdecl*)(const D2RL::PluginContext*, void*, std::uint32_t,
    std::uint32_t, std::uint32_t, std::int32_t*) noexcept;
struct Service {
    std::uint32_t size, version;
    void* registerRule;
    void* unregisterRule;
    ReadFn read;
};
static_assert(offsetof(Service, read) == 24 && sizeof(Service) == 32);
inline auto Query(const D2RL::PluginContext* context) noexcept -> const Service* {
    const Service* service{};
    return context->QueryService(static_cast<D2RL::ServiceId>(24), 1, &service) == D2RL::ServiceQueryResult::Success
        && service && service->version == 1 && service->size >= sizeof(Service) && service->read ? service : nullptr;
}
inline auto Read(const Service* service, const D2RL::PluginContext* context, void* player,
    std::uint32_t stat, std::int32_t& value) noexcept -> bool {
    return service && service->read && service->read(context, player, stat, 0, 1, &value) == 0;
}
}
