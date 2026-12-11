#include "loader_fixture.hpp"
#include "iht_fixture.hpp"
#include <iostream>
#include <type_traits>

namespace {
namespace F = IhtFixture;
int failures{};
#define CHECK(x) do { if (!(x)) { std::cerr << "Failed line " << __LINE__ << ": " #x "\n"; ++failures; } } while (false)
static_assert(D2RL_PLUGIN_API_VERSION == 3);
static_assert(!std::is_copy_constructible_v<PluginMenu::Connection>);
D2RL::Lifecycle::DataTablesLoadedListener listener{};
unsigned subscribed{}, unsubscribed{}, opened{};
bool failListener{}, lifecycleAvailable{};
auto __cdecl Subscribe(const D2RL::PluginContext*, const D2RL::Lifecycle::DataTablesLoadedListener* value,
    D2RL::Lifecycle::ListenerHandle* handle) noexcept -> D2RL::Lifecycle::Result {
    ++subscribed;
    if (failListener) return D2RL::Lifecycle::Result::Unavailable;
    listener = *value; *handle = 31; return D2RL::Lifecycle::Result::Success;
}
auto __cdecl Unsubscribe(const D2RL::PluginContext*, D2RL::Lifecycle::ListenerHandle handle) noexcept -> D2RL::Lifecycle::Result {
    CHECK(handle == 31); ++unsubscribed; listener = {}; return D2RL::Lifecycle::Result::Success;
}
D2RL::LifecycleServiceV1 lifecycle{};
auto __cdecl Query(const D2RL::PluginContext*, D2RL::ServiceId id, std::uint32_t version, const void** out) noexcept -> D2RL::ServiceQueryResult {
    if (static_cast<std::uint32_t>(id) == 21) return F::Query(version, out);
    if (id == D2RL::ServiceId::Lifecycle && lifecycleAvailable) { *out = &lifecycle; return D2RL::ServiceQueryResult::Success; }
    *out = nullptr; return D2RL::ServiceQueryResult::Unavailable;
}
void __cdecl Open(void* data) noexcept { CHECK(data == &opened); ++opened; }
auto Setup() -> const D2RL::PluginContext* {
    auto* context = LoaderFixture::Setup("", true);
    LoaderFixture::Api.queryService = Query;
    LoaderFixture::Context.pluginId = "auto-pickup-anything";
    F::Reset(); subscribed = unsubscribed = opened = 0; listener = {};
    failListener = false; lifecycleAvailable = true;
    lifecycle = {sizeof(lifecycle), 1, Subscribe, Unsubscribe, nullptr, nullptr};
    return context;
}
void Loaded(const D2RL::PluginContext* context) {
    const D2RL::Lifecycle::DataTablesLoadedEvent event{sizeof(event), 0, 1};
    if (listener.callback) listener.callback(context, &event, listener.userData);
}
}

int main() {
    PluginMenu::Connection connection;
    auto* context = Setup();
    CHECK(!connection.StartInterface(nullptr, Open, &opened));
    CHECK(!connection.StartInterface(context, nullptr, &opened));
    CHECK(!connection.StartInterface(context, Open, &opened)); // Older loader: no communication service.
    CHECK(!connection.Registered() && !F::acquires && !subscribed);
    connection.Stop(); connection.Stop();

    // IHT already active: register once, keep the provider leased until unregister completes.
    F::communicationAvailable = F::providerAvailable = true;
    CHECK(connection.StartInterface(context, Open, &opened));
    CHECK(connection.Registered() && F::registrations == 1 && F::releases == 0 && subscribed == 0);
    F::Open(); CHECK(opened == 1);
    connection.Stop(); CHECK(!connection.Registered() && !F::client.open && F::cleanup == "UR");
    F::Open(); CHECK(opened == 1);
    connection.Stop(); CHECK(F::removals == 1 && F::releases == 1 && !F::malformedRequest);

    // Pickit first: a normal deferred return, then register on the first valid tables event.
    context = Setup(); F::communicationAvailable = true;
    CHECK(!connection.StartInterface(context, Open, &opened));
    CHECK(subscribed == 1 && F::acquires == 1 && !connection.Registered());
    const auto retry = listener;
    listener.callback(context, nullptr, listener.userData); CHECK(F::acquires == 1);
    F::providerAvailable = true; Loaded(context);
    CHECK(connection.Registered() && F::registrations == 1 && F::acquires == 2);
    Loaded(context); CHECK(F::registrations == 1 && F::acquires == 2);
    connection.Stop(); CHECK(unsubscribed == 1 && !listener.callback && F::cleanup == "UR");
    const D2RL::Lifecycle::DataTablesLoadedEvent event{sizeof(event), 0, 2};
    retry.callback(context, &event, retry.userData); CHECK(F::acquires == 2); // Stopped callback is inert.

    // Missing provider remains optional and is not repeatedly polled on later games.
    context = Setup(); F::communicationAvailable = true;
    CHECK(!connection.StartInterface(context, Open, &opened));
    Loaded(context); Loaded(context); CHECK(F::acquires == 2 && !connection.Registered());
    connection.Stop(); CHECK(unsubscribed == 1 && F::releases == 0);
    // Restart resets the retry state, including Stop before the initial deferred event.
    CHECK(!connection.StartInterface(context, Open, &opened)); connection.Stop();
    CHECK(unsubscribed == 2);
    CHECK(!connection.StartInterface(context, Open, &opened)); F::providerAvailable = true; Loaded(context);
    CHECK(connection.Registered()); connection.Stop(); CHECK(unsubscribed == 3);

    // Missing/truncated/wrong-version communication tables and absent functions are ignored.
    for (unsigned bad = 0; bad < 4; ++bad) {
        context = Setup(); F::communicationAvailable = F::providerAvailable = true;
        if (bad == 0) F::communication.size = 24;
        if (bad == 1) F::communication.version = 2;
        if (bad == 2) F::communication.acquire = nullptr;
        if (bad == 3) F::communication.release = nullptr;
        CHECK(!connection.StartInterface(context, Open, &opened));
        CHECK(!connection.Registered() && !F::acquires && !subscribed); connection.Stop();
    }
    // Reject malformed acquired tables before calling them, releasing each valid lease.
    for (unsigned bad = 0; bad < 9; ++bad) {
        context = Setup(); F::communicationAvailable = F::providerAvailable = true;
        if (bad == 0) F::returnedSize = 40;
        if (bad == 1) F::returnedVersion = 0;
        if (bad == 2) F::menu.serviceSize = 40;
        if (bad == 3) F::menu.serviceVersion = 0;
        if (bad == 4) F::menu.registerInterface = nullptr;
        if (bad == 5) F::menu.unregisterClient = nullptr;
        if (bad == 6) F::nullTable = true;
        if (bad == 7) F::nullLease = true;
        if (bad == 8) F::refuseRegistration = true;
        CHECK(!connection.StartInterface(context, Open, &opened) && !connection.Registered());
        CHECK(F::releases == (bad == 7 ? 0U : 1U) && F::removals == 0);
        CHECK(F::registrations == (bad == 8 ? 1U : 0U));
        connection.Stop(); CHECK(unsubscribed == 1 && !F::malformedRequest);
    }
    // Listener/service failures never turn optional integration into a plugin-load failure.
    for (unsigned bad = 0; bad < 4; ++bad) {
        context = Setup(); F::communicationAvailable = true;
        if (bad == 0) lifecycleAvailable = false;
        if (bad == 1) lifecycle.serviceSize = 8;
        if (bad == 2) lifecycle.unregisterDataTablesLoadedListener = nullptr;
        if (bad == 3) failListener = true;
        CHECK(!connection.StartInterface(context, Open, &opened)); connection.Stop();
        CHECK(!listener.callback && !connection.Registered() && F::releases == 0);
    }
    context = Setup(); F::communicationAvailable = F::providerAvailable = true;
    { PluginMenu::Connection local; CHECK(local.StartInterface(context, Open, &opened)); }
    CHECK(F::cleanup == "UR"); // RAII fallback, no duplicate release after explicit Stop.
    std::cout << "Optional IHT blue mode, both load orders, ABI guards, retry and teardown; failures: " << failures << '\n';
    return failures ? 1 : 0;
}
