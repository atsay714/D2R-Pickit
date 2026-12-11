#pragma once
#include "i_hate_tomls_client.h"
#include <string>

namespace IhtFixture {
namespace S = Reimagined::PluginCommunicationSdk;
inline bool communicationAvailable{}, providerAvailable{}, refuseRegistration{}, malformedRequest{};
inline unsigned acquires{}, releases{}, registrations{}, removals{};
inline std::string cleanup;
inline PluginMenu::InterfaceInfo client{};
inline std::uint32_t returnedVersion{1}, returnedSize{48};
inline bool nullTable{}, nullLease{};
inline auto __cdecl Register(const D2RL::PluginContext* caller, const PluginMenu::InterfaceInfo* info) noexcept -> std::uint64_t {
    ++registrations;
    malformedRequest |= !caller || !caller->pluginId || std::string_view(caller->pluginId) != "auto-pickup-anything"
        || !info || info->structSize != 24 || info->flags != 0 || !info->open;
    if (refuseRegistration) return 0;
    client = *info; return 72;
}
inline void __cdecl Remove(std::uint64_t handle) noexcept {
    malformedRequest |= handle != 72;
    ++removals; cleanup += 'U'; client = {};
}
inline PluginMenu::Service menu{};
inline auto __cdecl Acquire(const D2RL::PluginContext*, const S::AcquireRequest* request, S::AcquiredService* out) noexcept -> S::Result {
    ++acquires;
    malformedRequest |= request->structSize != 32 || request->flags != 0
        || std::string_view(request->providerPluginId) != "i-hate-tomls"
        || std::string_view(request->name) != "settings-menu" || request->minimumVersion != 1
        || request->minimumTableSize != 48 || out->structSize != 32;
    if (!providerAvailable) return S::Result::NotFound;
    out->handle = nullLease ? 0 : 91;
    out->table = nullTable ? nullptr : &menu;
    out->serviceVersion = returnedVersion; out->tableSize = returnedSize;
    return S::Result::Success;
}
inline auto __cdecl Release(const D2RL::PluginContext*, std::uint64_t handle) noexcept -> S::Result {
    malformedRequest |= handle != 91;
    ++releases; cleanup += 'R'; return S::Result::Success;
}
// Full public ABI 1 table, independently retaining its unused tail.
struct CommunicationTable {
    std::uint32_t size, version;
    decltype(S::Service::publishService) publish;
    decltype(S::Service::acquireService) acquire;
    decltype(S::Service::releaseService) release;
    void(__cdecl* subscribe)() noexcept;
    void(__cdecl* unsubscribe)() noexcept;
    void(__cdecl* publishEvent)() noexcept;
};
static_assert(sizeof(CommunicationTable) == 56);
inline CommunicationTable communication{};
inline auto Query(std::uint32_t version, const void** out) noexcept -> D2RL::ServiceQueryResult {
    *out = nullptr;
    if (!communicationAvailable || version != 1) return D2RL::ServiceQueryResult::Unavailable;
    *out = &communication; return D2RL::ServiceQueryResult::Success;
}
inline void Reset() {
    communicationAvailable = providerAvailable = refuseRegistration = malformedRequest = nullTable = nullLease = false;
    acquires = releases = registrations = removals = 0; cleanup.clear(); client = {};
    returnedVersion = 1; returnedSize = 48;
    communication = {56, 1, nullptr, Acquire, Release, nullptr, nullptr, nullptr};
    menu = {48, 1, nullptr, Remove, nullptr, nullptr, Register};
}
inline void Open() { if (client.open) client.open(client.user); }
} // namespace IhtFixture
