#include "command_hooks.hpp"
#include "sdk_stat_reader.hpp"
#include <iostream>
#include <vector>

namespace {
namespace C = Reimagined::CommandHooks;
int failures{}, calls{}, actions{}, unwraps{}, hooks{}, failAt{};
bool compatible{true}, accept{true}, capture{true}, nextFails{}, failHook{};
void* lastUnit{};
std::vector<C::Registration> registrations;
int game, player, room, otherPlayer;
bool otherActor{};
#define CHECK(x) do { if (!(x)) { std::cerr << __LINE__ << ": " #x "\n"; ++failures; } } while (false)
void* __fastcall Original(void* unit) { ++calls; lastUnit = unit; return &room; }
void* __fastcall GameOf(void*) { return &game; }
bool Accept(void* g, void* p) noexcept { return accept && g == &game && (p == &player || (otherActor && p == &otherPlayer)); }
void Action(void* g, void* p, std::uint8_t opcode) noexcept {
    CHECK(!C::CurrentFrame && g == &game && p == &player && (opcode == 1 || opcode == 12)); ++actions;
}
std::int64_t __cdecl Next(const C::Request*) noexcept {
    if (capture) { CHECK(C::Bridge::ObserveRoom(&player) == &room); if (otherActor) CHECK(C::Bridge::ObserveRoom(&otherPlayer) == &room); }
    return nextFails ? INT64_MIN : 42;
}
std::uint32_t __cdecl Wrap(const D2RL::PluginContext*, const C::Registration* registration, std::uint64_t* handle) noexcept {
    if (failAt && static_cast<int>(registration->opcode) == failAt) return 3;
    CHECK(registration->size == sizeof(C::Registration));
    registrations.push_back(*registration); *handle = registration->opcode; return 0;
}
std::uint32_t __cdecl Unwrap(const D2RL::PluginContext*, std::uint64_t handle) noexcept { CHECK(handle >= 1 && handle <= 18); ++unwraps; return 0; }
C::Service network{sizeof(C::Service), 1, {}, Wrap, Unwrap};
std::uint32_t __cdecl ReadStat(const D2RL::PluginContext*, void*, std::uint32_t, std::uint32_t layer, std::uint32_t kind, std::int32_t* value) noexcept {
    CHECK(layer == 0 && kind == 1); *value = 123; return 0;
}
Reimagined::SdkStats::Service stats{32, 1, nullptr, nullptr, ReadStat};
D2RL::ServiceQueryResult __cdecl Query(const D2RL::PluginContext*, D2RL::ServiceId id, std::uint32_t version, const void** output) noexcept {
    CHECK(version == 1); *output = nullptr;
    if (id == D2RL::ServiceId::Network) *output = &network;
    if (static_cast<std::uint32_t>(id) == 24) *output = &stats;
    return *output ? D2RL::ServiceQueryResult::Success : D2RL::ServiceQueryResult::Unavailable;
}
bool __cdecl Check(const D2RL::PluginContext*, std::uint64_t rva, const void*, std::uint32_t) noexcept {
    CHECK(rva == 0x34B440 || rva == 0x48FF00); return compatible;
}
bool __cdecl Hook(const D2RL::PluginContext*, const D2RL::InlineHookRegistration* hook) noexcept {
    ++hooks; CHECK(hook->rva == 0x34B440 && hook->expectedSize == 96);
    if (failHook) return false;
    *hook->original = reinterpret_cast<void*>(&Original); return true;
}
void __cdecl Log(const D2RL::PluginContext*, const char*) noexcept {}
}
int main() {
    D2RL::PluginApi api{}; api.apiSize = D2RL::PluginApiSize; api.queryService = Query;
    api.checkExpectedBytes = Check; api.installInlineHook = Hook; api.logInfo = Log;
    D2RL::PluginContext context{}; context.contextSize = D2RL::PluginContextSize; context.apiVersion = 3; context.api = &api;
    C::Bridge bridge;
    network.size = 95; CHECK(!bridge.Prepare(&context, Accept, Action)); network.size = 96;
    network.version = 2; CHECK(!bridge.Prepare(&context, Accept, Action)); network.version = 1;
    compatible = false; CHECK(!bridge.Prepare(&context, Accept, Action)); compatible = true;
    CHECK(bridge.Prepare(&context, Accept, Action) && bridge.Ready() && hooks == 0 && registrations.empty());
    C::GetGame = GameOf;
    CHECK(bridge.Start() && registrations.size() == 18 && hooks == 1);
    for (unsigned i = 0; i < registrations.size(); ++i) CHECK(registrations[i].opcode == i + 1);
    C::Request request{sizeof(C::Request), 1, 3, 1, 1, nullptr, Next, 99};
    CHECK(registrations[0].callback(&context, &request, registrations[0].user) == 3 && calls == 1 && actions == 1);
    CHECK(lastUnit == &player);
    request.opcode = 12; CHECK(C::Bridge::Wrap(&context, &request, &bridge) == 3 && actions == 2);
    accept = false; C::Bridge::Wrap(&context, &request, &bridge); CHECK(actions == 2); accept = true;
    otherActor = true; C::Bridge::Wrap(&context, &request, &bridge); CHECK(actions == 2); otherActor = false;
    capture = false; C::Bridge::Wrap(&context, &request, &bridge); CHECK(actions == 2); capture = true;
    nextFails = true; C::Bridge::Wrap(&context, &request, &bridge); CHECK(actions == 2); nextFails = false;
    request.opcode = 99; C::Bridge::Wrap(&context, &request, &bridge); CHECK(actions == 2);
    CHECK(!C::CurrentFrame);
    bridge.Stop(); CHECK(!bridge.Ready() && !C::Active.load() && unwraps == 18);
    // A failed registration removes only the registrations that succeeded.
    failAt = 3; CHECK(bridge.Prepare(&context, Accept, Action)); CHECK(!bridge.Start()); CHECK(unwraps == 20 && !C::Active.load()); failAt = 0;
    failHook = true; CHECK(bridge.Prepare(&context, Accept, Action)); CHECK(!bridge.Start()); bridge.Stop(); failHook = false;
    CHECK(Reimagined::SdkStats::Query(&context) == &stats);
    stats.size = 31; CHECK(!Reimagined::SdkStats::Query(&context)); stats.size = 32;
    stats.version = 2; CHECK(!Reimagined::SdkStats::Query(&context)); stats.version = 1;
    stats.read = nullptr; CHECK(!Reimagined::SdkStats::Query(&context)); stats.read = ReadStat;
    std::int32_t value{}; CHECK(Reimagined::SdkStats::Read(&stats, &context, &player, 14, value) && value == 123);
    std::cout << "Command forwarding, actor lifetime, admission, cleanup and stat service boundaries: " << failures << " failures\n";
    return failures ? 1 : 0;
}
