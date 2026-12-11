#pragma once
#include "plugin_communication_sdk.hpp"

// Blue-mode subset of the documented header-only PluginMenu client protocol:
// wild-healer/D2R-Tools at 074266ce5e494556768f8987ba32c6d39a14aca1,
// plugins/i-hate-tomls/include/i_hate_tomls_client.h (copying explicitly allowed).
// Uses the ABI-3 SDK adapter, validates optional tables and owns its retry listener.
namespace PluginMenu {
inline constexpr const char* MenuPluginId = "i-hate-tomls";
inline constexpr const char* ServiceName = "settings-menu";
using OpenFn = void(__cdecl*)(void*) noexcept;
struct ClientInfo;
struct InterfaceInfo {
    std::uint32_t structSize, flags;
    OpenFn open;
    void* user;
};
struct Service {
    std::uint32_t serviceSize, serviceVersion;
    std::uint64_t(__cdecl* registerClient)(const D2RL::PluginContext*, const ClientInfo*) noexcept;
    void(__cdecl* unregisterClient)(std::uint64_t) noexcept;
    void(__cdecl* valueChanged)(std::uint64_t, const char*) noexcept;
    void(__cdecl* open)(std::uint64_t) noexcept;
    std::uint64_t(__cdecl* registerInterface)(const D2RL::PluginContext*, const InterfaceInfo*) noexcept;
};
static_assert(sizeof(InterfaceInfo) == 24 && offsetof(InterfaceInfo, open) == 8);
static_assert(sizeof(Service) == 48 && offsetof(Service, registerInterface) == 40);

class Connection {
public:
    Connection() noexcept = default;
    Connection(const Connection&) = delete;
    auto operator=(const Connection&) -> Connection& = delete;
    ~Connection() { Stop(); }

    // False also means registration is deferred, or the optional provider is absent.
    auto StartInterface(const D2RL::PluginContext* context, OpenFn open, void* user) noexcept -> bool {
        Stop();
        if (!context || !open) return false;
        context_ = context;
        interface_ = {sizeof(InterfaceInfo), 0, open, user};
        comm_ = Reimagined::PluginCommunicationSdk::Query(context);
        if (!comm_) { Stop(); return false; }
        if (TryRegister()) return true;
        if (context->QueryService(D2RL::ServiceId::Lifecycle, 1, &lifecycle_) != D2RL::ServiceQueryResult::Success
            || !D2RL::HasLifecycleServiceV1Field(lifecycle_, D2RL::LifecycleServiceV1RequiredSize)
            || !lifecycle_->registerDataTablesLoadedListener || !lifecycle_->unregisterDataTablesLoadedListener) {
            Stop(); return false;
        }
        const D2RL::Lifecycle::DataTablesLoadedListener listener{sizeof(listener), 0, AfterLoad, this};
        if (lifecycle_->registerDataTablesLoadedListener(context, &listener, &listener_) != D2RL::Lifecycle::Result::Success
            || !listener_) Stop();
        return false;
    }
    auto Registered() const noexcept -> bool { return handle_ != 0; }
    void Stop() noexcept {
        // Remove external entry points before releasing their backing context/UI.
        if (listener_ && lifecycle_) lifecycle_->unregisterDataTablesLoadedListener(context_, listener_);
        listener_ = 0;
        if (handle_ && service_) service_->unregisterClient(handle_);
        handle_ = 0;
        Release();
        context_ = nullptr; comm_ = nullptr; lifecycle_ = nullptr;
        interface_ = {}; tried_ = false;
    }
private:
    void Release() noexcept {
        if (lease_ && comm_) (void)comm_->releaseService(context_, lease_);
        lease_ = 0; service_ = nullptr;
    }
    auto TryRegister() noexcept -> bool {
        namespace S = Reimagined::PluginCommunicationSdk;
        if (handle_) return true;
        if (!context_ || !comm_) return false;
        const S::AcquireRequest request{sizeof(request), 0, MenuPluginId, ServiceName, 1, sizeof(Service)};
        S::AcquiredService acquired{sizeof(acquired), 0, 0, nullptr, 0, 0};
        if (comm_->acquireService(context_, &request, &acquired) != S::Result::Success) return false;
        lease_ = acquired.handle;
        if (!lease_ || !acquired.table || acquired.serviceVersion < 1 || acquired.tableSize < sizeof(Service)) {
            Release(); return false;
        }
        service_ = static_cast<const Service*>(acquired.table);
        if (service_->serviceSize < sizeof(Service) || service_->serviceVersion < 1
            || !service_->registerInterface || !service_->unregisterClient) {
            Release(); return false;
        }
        handle_ = service_->registerInterface(context_, &interface_);
        if (!handle_) Release();
        return Registered();
    }
    static void __cdecl AfterLoad(const D2RL::PluginContext* context, const D2RL::Lifecycle::DataTablesLoadedEvent* event, void* user) noexcept {
        auto* self = static_cast<Connection*>(user);
        if (!self->context_ || context != self->context_ || self->tried_
            || !D2RL::Lifecycle::HasDataTablesLoadedEventField(event, D2RL::Lifecycle::DataTablesLoadedEventRequiredSize)) return;
        self->tried_ = true;
        (void)self->TryRegister();
    }
    const D2RL::PluginContext* context_{};
    const Reimagined::PluginCommunicationSdk::Service* comm_{};
    const Service* service_{};
    const D2RL::LifecycleServiceV1* lifecycle_{};
    D2RL::Lifecycle::ListenerHandle listener_{};
    InterfaceInfo interface_{};
    std::uint64_t handle_{}, lease_{};
    bool tried_{};
};
} // namespace PluginMenu
