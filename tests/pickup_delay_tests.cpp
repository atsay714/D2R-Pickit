// Real hooks, shared collector and both schedulers, with a deterministic clock.
#include "../src/plugin.cpp"
#include <iostream>
#include <vector>

using namespace RuffnecKk::AutoPickup;
namespace E = Reimagined::EmbeddedTeleportPickup;
namespace {
int failures{}, Game{}, Room{};
#define CHECK(x) do { if (!(x)) { std::cerr << "Failed line " << __LINE__ << ": " #x "\n"; ++failures; } } while (false)
std::uint64_t Now{10000};
auto Clock() noexcept -> std::uint64_t { return Now; }
struct Unit {
    std::uint32_t type{}, id{}, mode{3}, code{PackItemCode("r01")};
    int distance{1}; bool blocked{}, accepts{true}; Unit* next{};
} Player, Item, Other;
void* Rooms[]{&Room};
void* __fastcall RoomOf(void*) { return &Room; }
void __fastcall Neighbours(void*, void*** rooms, std::uint32_t* count) { *rooms = Rooms; *count = 1; }
void* __fastcall First(void*) { return &Item; }
void* __fastcall Next(void* unit) { return static_cast<Unit*>(unit)->next; }
std::uint32_t __fastcall Type(void* unit) { return static_cast<Unit*>(unit)->type; }
std::uint32_t __fastcall Id(void* unit) { return static_cast<Unit*>(unit)->id; }
std::uint32_t __fastcall Mode(void* unit) { return static_cast<Unit*>(unit)->mode; }
std::uint32_t __fastcall Code(void* unit) { return static_cast<Unit*>(unit)->code; }
std::int32_t __fastcall Distance(void*, void* unit) { return static_cast<Unit*>(unit)->distance; }
std::int32_t __fastcall Collision(void*, void* unit, std::uint32_t) { return static_cast<Unit*>(unit)->blocked ? 1 : 0; }
bool ActorPresent{true}, QueueAllowed{true};
void* __fastcall Find(void* game, std::uint32_t type, std::uint32_t id) {
    return ActorPresent && game == &Game && !type && id == Player.id ? &Player : nullptr;
}
std::vector<std::uint32_t> Requests;
bool __fastcall Request(void* player, std::uint32_t id, bool, std::uint32_t range, bool, bool) {
    CHECK(player == &Player);
    Requests.push_back(id);
    for (auto* unit = &Item; unit; unit = unit->next) if (unit->id == id) {
        CHECK(unit->distance <= static_cast<int>(range) && !unit->blocked);
        if (unit->accepts) unit->mode = 1;
        return unit->accepts;
    }
    CHECK(false); return false;
}
auto __fastcall Movement(void*, void*, void*, std::int32_t) -> std::int64_t { Player.mode = 2; return 17; }
struct Work { D2RL::Threads::Callback callback; void* token; };
std::vector<Work> Queued;
D2RL::PluginContext TestContext{};
auto __cdecl Queue(const D2RL::PluginContext*, D2RL::Threads::Callback callback, void* token) noexcept -> D2RL::Threads::Result {
    if (!QueueAllowed) return D2RL::Threads::Result::Unavailable;
    Queued.push_back({callback, token}); return D2RL::Threads::Result::Success;
}
const D2RL::ThreadServiceV1 Threads{D2RL::ThreadServiceV1Size, D2RL::ThreadServiceV1Version, nullptr, Queue};
void Session(D2RL::Lifecycle::GameplayEventKind kind, std::uint64_t generation) {
    const D2RL::Lifecycle::GameplayEvent event{D2RL::Lifecycle::GameplayEventRequiredSize, 0, kind, Player.id, generation, 0, 0};
    OnRetrySessionEvent(&TestContext, &event, nullptr);
    E::OnSessionEvent(&TestContext, &event, nullptr);
}
void Fresh(std::uint32_t delay = 1000) {
    Now = 10000; Reimagined::PickupTiming::Clock = Clock;
    Settings = {}; Settings.pickupDelayMs = delay; EmbeddedTeleportReady = false;
    Context = &TestContext; WalkingThreads = &Threads; ScanApiReady = true; GetWalkingPlayer = Find;
    Player = {0, 1, 1}; Item = {4, 10}; Other = {4, 11};
    Requests.clear(); Queued.clear(); ActorPresent = QueueAllowed = true;
    GetUnitRoom = RoomOf; GetRoomNeighbours = Neighbours; GetRoomFirstUnit = First; GetNextUnit = Next;
    UnitType = Type; UnitId = Id; UnitMode = Mode; GetItemCode = Code;
    UnitDistance = Distance; UnitCollision = Collision; Pickup = Request; OriginalTriggers[1] = Movement;
    E::Context = &TestContext; E::Threads = &Threads; E::Settings = PostCastConfig(Settings); E::Settings.gold = false;
    E::GetServerUnit = Find; E::UnitType = Type; E::UnitId = Id; E::ItemScan = EmbeddedItemScan;
    WalkingFollowUps.Reset(0, false); E::FollowUps.Reset(0, false);
    Session(D2RL::Lifecycle::GameplayEventKind::GameJoined, 1);
}
void Move() { std::uint8_t opcode = 1; CHECK(HookTrigger(&Game, &Player, &opcode, 1) == 17); }
void Cast() { E::OnAction(&Game, &Player); }
void Tick(std::uint64_t now) {
    Now = now; const auto work = Queued; Queued.clear();
    for (const auto& queued : work) queued.callback(&TestContext, queued.token);
}
void Until(std::uint64_t until) { while (Now < until) Tick((std::min)(until, Now + 100)); }
void Edit(std::uint32_t delay) {
    auto config = SnapshotSettings(); config.pickupDelayMs = delay;
    EmbeddedTeleportReady = true; ApplyItemSelection(config); EmbeddedTeleportReady = false;
}
void PureState() {
    ItemVisibilityDelay delay;
    const PickupIdentity a{1, 10, 100}, b{1, 10, 101}, otherPlayer{2, 10, 100};
    auto serial = delay.Begin(100);
    CHECK(!delay.Ready(a, 100, 1000, serial, true));
    CHECK(!delay.Ready(a, 1099, 1000, serial, true));
    CHECK(delay.Ready(a, 1100, 1000, serial, true));
    CHECK(!delay.Ready(b, 1100, 1000, serial, true));
    CHECK(!delay.Ready(otherPlayer, 1100, 1000, serial, true));
    serial = delay.Begin(1200); // Complete absence retires the original identity.
    delay.Complete(1, serial, 1200, 1000);
    serial = delay.Begin(1300); CHECK(!delay.Ready(a, 1300, 1000, serial, true));
    serial = delay.Begin(1400); // A partial enumeration must not clear unseen timers.
    serial = delay.Begin(1500); CHECK(!delay.Ready(a, 1500, 1000, serial, true));
    CHECK(delay.Ready(a, 2300, 1000, serial, true));
    delay.Reset(); serial = delay.Begin(1);
    for (std::uint32_t id = 0; id < ItemVisibilityDelay::Capacity; ++id)
        CHECK(!delay.Ready({1, id, 100}, 1, 1000, serial, true));
    CHECK(!delay.Ready({1, 99999, 100}, 1001, 1000, serial, true)); // Full cache is fail-closed.
    CHECK(delay.Ready({1, 0, 100}, 1001, 1000, serial, true));
    delay.Reset(); serial = delay.Begin(UINT64_MAX - 500);
    CHECK(!delay.Ready(a, UINT64_MAX - 500, 1000, serial, true));
    CHECK(!delay.Ready(a, UINT64_MAX - 1, 1000, serial, true));
    CHECK(delay.Ready(a, UINT64_MAX, 1000, serial, true));
    serial = delay.Begin(1); CHECK(!delay.Ready(a, 1, 1000, serial, true)); // Clock rollback restarts safely.
}
}
int main() {
    PureState();
    Fresh(0); Move(); CHECK(Requests.size() == 1); // Existing fast behavior.
    Fresh(); Move(); Cast();
    for (Now = 10001; Now < 11000; Now += 37) {
        Move(); OnModernAction(&Game, &Player, 1);
        CHECK(ExternalScan(&Player) && ExternalRangeScan(&Player, 20));
        CHECK(Requests.empty());
    }
    Now = 10999; Scan(&Player); CHECK(Requests.empty());
    Now = 11000; CHECK(ExternalScan(&Player)); CHECK(Requests.size() == 1);
    Tick(11001); CHECK(Requests.size() == 1); // Overlap cannot double-attempt removed loot.

    Fresh(10000); Move(); Player.mode = 1; Cast();
    Until(19999); CHECK(Requests.empty() && !Queued.empty());
    Until(20100); CHECK(Requests.size() == 1); // Standing, beyond both normal windows.
    Until(20300); CHECK(Queued.empty());

    Fresh(10000); E::Settings.followUpIntervalMs = 1000; Cast();
    Until(20999); CHECK(Requests.empty()); Until(22000); CHECK(Requests.size() == 1);
    Fresh(); Move(); Player.mode = 1; Tick(30000);
    CHECK(Requests.size() == 1); // A late authoritative update still revalidates pending work.
    Fresh(10000); Item.mode = 1; Cast(); Until(11800);
    Item.mode = 3; Tick(11900); Until(21899); CHECK(Requests.empty());
    Until(22000); CHECK(Requests.size() == 1); // Drop observed near the original window's end.

    Fresh(); Move(); Player.mode = 1; Until(10200);
    Edit(2000); Until(11999); CHECK(Requests.empty()); Until(12100); CHECK(Requests.size() == 1);
    Fresh(10000); Move(); Player.mode = 1; Until(11000); Edit(1000);
    Tick(11100); CHECK(Requests.size() == 1); // Live edits retain the original first observation.
    Fresh(10000); Move(); Player.mode = 1; Until(11000); Edit(0);
    Tick(11100); CHECK(Requests.size() == 1); // Zero also releases a pending tail.

    Fresh(2000); Move(); Player.mode = 1; Until(11000);
    Item.next = &Other; Until(12100);
    CHECK(Requests.size() == 1 && Requests.back() == Item.id && Other.mode == 3);
    Until(14000); CHECK(Requests.size() == 1 && Queued.empty()); // Tails never discover a new drop.
    Fresh(); Item.distance = 8; Move(); Now = 10500; CHECK(ExternalRangeScan(&Player, 20));
    Now = 11000; CHECK(ExternalScan(&Player)); CHECK(Requests.empty());
    Now = 11500; CHECK(ExternalRangeScan(&Player, 20)); CHECK(Requests.size() == 1);
    Fresh(); Item.distance = 2; Move(); Now = 10500; Other.distance = 1; Item.next = &Other; Scan(&Player);
    Now = 11000; Scan(&Player); CHECK(Requests.size() == 1 && Requests.back() == Item.id);
    Now = 11500; Scan(&Player); CHECK(Requests.size() == 2 && Requests.back() == Other.id);

    Fresh(); Move(); Now = 10500; Item.mode = 1; Scan(&Player); Item.mode = 3; Scan(&Player);
    Now = 11000; Scan(&Player); CHECK(Requests.empty()); Now = 11500; Scan(&Player); CHECK(Requests.size() == 1);
    Fresh(); Move(); Now = 10500; Item.code = PackItemCode("r02"); Scan(&Player);
    Now = 11000; Scan(&Player); CHECK(Requests.empty()); Now = 11500; Scan(&Player); CHECK(Requests.size() == 1);

    Fresh(); Item.accepts = false; Move(); Now = 11000; Scan(&Player); CHECK(Requests.size() == 1);
    Now = 11999; CHECK(ExternalScan(&Player)); CHECK(Requests.size() == 1);
    Now = 12000; CHECK(ExternalRangeScan(&Player, 4)); CHECK(Requests.size() == 2); // Retry remains independent.
    Fresh(); Move(); Now = 11000; Item.blocked = true; Scan(&Player); CHECK(Requests.empty());
    Item.blocked = false; Item.distance = 5; Scan(&Player); CHECK(Requests.empty());
    Item.distance = 1; Settings.excludeCodes = {Item.code}; Scan(&Player); CHECK(Requests.empty());

    Fresh(); Move(); const auto stale = Queued;
    auto config = SnapshotSettings(); config.enabled = false; ApplyItemSelection(config);
    config.enabled = true; ApplyItemSelection(config); Tick(12000); CHECK(Requests.empty());
    Move(); Now = 12999; Scan(&Player); CHECK(Requests.empty()); Now = 13000; Scan(&Player); CHECK(Requests.size() == 1);
    Fresh(); Move(); Cast(); Session(D2RL::Lifecycle::GameplayEventKind::GameLeft, 2);
    Session(D2RL::Lifecycle::GameplayEventKind::GameJoined, 3); Tick(12000); CHECK(Requests.empty());
    Move(); Now = 12999; Scan(&Player); CHECK(Requests.empty());
    for (const auto& work : stale) work.callback(&TestContext, work.token);
    CHECK(Requests.empty());
    Fresh(); Move(); Cast(); Player.mode = 1;
    config = SnapshotSettings(); config.walkingEnabled = false; EmbeddedTeleportReady = true;
    ApplyItemSelection(config); EmbeddedTeleportReady = false;
    Until(11100); CHECK(Requests.size() == 1); // Cancel walking without resetting cast observations.
    Fresh(); Cast(); Until(10100);
    config = SnapshotSettings(); config.teleportEnabled = false; EmbeddedTeleportReady = true;
    ApplyItemSelection(config); EmbeddedTeleportReady = false;
    Until(12000); CHECK(Requests.empty()); // Post-cast disable invalidates queued work.
    Fresh(); QueueAllowed = false; Cast(); CHECK(Queued.empty()); QueueAllowed = true;
    Cast(); Until(11100); CHECK(Requests.size() == 1);
    Fresh(); QueueAllowed = false; Move(); CHECK(Queued.empty() && Requests.empty());
    QueueAllowed = true; Now = 10500; Move(); Until(11000); CHECK(Requests.size() == 1);
    Fresh(); Cast(); Tick(10100); ScanApiReady = false;
    Tick(12000); CHECK(Requests.empty()); // Built-in callbacks honor the shared unload barrier.
    Fresh(); Move(); ActorPresent = false; Tick(10100); CHECK(Requests.empty());
    StopRetryLifecycle(); Tick(12000); CHECK(Requests.empty());
    Reimagined::PickupTiming::Clock = Reimagined::PickupTiming::SystemNow;
    ResetRuntime(); Context = nullptr;
    std::cout << "Shared visibility delay, both schedulers/hooks/bridges, live edits, identity retirement, pressure and lifecycle; failures: " << failures << '\n';
    return failures ? 1 : 0;
}
