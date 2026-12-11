#pragma once
#include <D2RLPlugin/api.h>
#include <cstddef>
#include <cstdint>
#include <type_traits>

namespace Reimagined::PluginCommunicationSdk {
// Authored ABI-3 adapter for the public PluginCommunication ABI 1 prefix.
// Official SDK 0.4.0, 03a5af9e0feb3f95f95e148e330e01f6635950df,
// include/D2RLPlugin/plugin_communication.h. The pinned SDK stays unchanged.
enum class Result : std::uint32_t {
    Success = 0, InvalidArgument = 1, Unsupported = 2, Unavailable = 3,
    AlreadyPublished = 4, NotFound = 5, UnsupportedVersion = 6, TableTooSmall = 7,
    DependencyCycle = 8, OwnerInactive = 9, OwnerMismatch = 10,
    CallbackFault = 11, LimitExceeded = 12,
};
struct AcquireRequest {
    std::uint32_t structSize, flags;
    const char* providerPluginId;
    const char* name;
    std::uint32_t minimumVersion, minimumTableSize;
};
struct AcquiredService {
    std::uint32_t structSize, flags;
    std::uint64_t handle;
    const void* table;
    std::uint32_t serviceVersion, tableSize;
};
struct PublishRequest;
struct Service {
    std::uint32_t serviceSize, serviceVersion;
    Result(__cdecl* publishService)(const D2RL::PluginContext*, const PublishRequest*) noexcept;
    Result(__cdecl* acquireService)(const D2RL::PluginContext*, const AcquireRequest*, AcquiredService*) noexcept;
    Result(__cdecl* releaseService)(const D2RL::PluginContext*, std::uint64_t) noexcept;
};
static_assert(sizeof(AcquireRequest) == 32 && offsetof(AcquireRequest, minimumVersion) == 24);
static_assert(sizeof(AcquiredService) == 32 && offsetof(AcquiredService, table) == 16);
static_assert(sizeof(Service) == 32 && offsetof(Service, acquireService) == 16 && offsetof(Service, releaseService) == 24);
static_assert(std::is_standard_layout_v<Service> && std::is_trivially_copyable_v<Service>);
inline auto Query(const D2RL::PluginContext* context) noexcept -> const Service* {
    const Service* service{};
    return context && context->QueryService(static_cast<D2RL::ServiceId>(21), 1, &service) == D2RL::ServiceQueryResult::Success
        && service && service->serviceVersion == 1 && service->serviceSize >= sizeof(Service)
        && service->acquireService && service->releaseService ? service : nullptr;
}
} // namespace Reimagined::PluginCommunicationSdk
