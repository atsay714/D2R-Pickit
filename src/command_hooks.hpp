#pragma once
#include <D2RLPlugin/api.h>
#include <Windows.h>
#include "action_hooks.hpp"
#include "auto_interact/native_contract.hpp"
#include <array>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <limits>

namespace Reimagined::CommandHooks {
// Official Network service ABI 1 append-only wrapper prefix (SDK 0.5.0).
// These declarations do not raise the plugin's ABI 3 minimum.
struct Request;
using CallNext = std::int64_t(__cdecl*)(const Request*) noexcept;
struct Request {
    std::uint32_t size, opcode, clientId, byteCount;
    std::uint64_t player;
    const std::uint8_t* bytes;
    CallNext callNext;
    std::uint64_t token;
};
using Wrapper = std::uint32_t(__cdecl*)(const D2RL::PluginContext*, const Request*, void*) noexcept;
struct Registration { std::uint32_t size, opcode; Wrapper callback; void* user; };
struct Service {
    std::uint32_t size, version;
    void* precedingFields[9]; // Channel functions and command observers.
    std::uint32_t(__cdecl* wrap)(const D2RL::PluginContext*, const Registration*, std::uint64_t*) noexcept;
    std::uint32_t(__cdecl* unwrap)(const D2RL::PluginContext*, std::uint64_t) noexcept;
};
static_assert(sizeof(Request) == 48 && offsetof(Request, callNext) == 32);
static_assert(sizeof(Registration) == 24 && offsetof(Registration, callback) == 8);
static_assert(sizeof(Service) == 96 && offsetof(Service, wrap) == 80 && offsetof(Service, unwrap) == 88);
using AcceptActor = bool(*)(void*, void*) noexcept;
using Action = void(*)(void*, void*, std::uint8_t) noexcept;
class Bridge;
struct Frame { Bridge* owner; void* game{}; void* player{}; bool ambiguous{}; };
inline thread_local Frame* CurrentFrame{};
using UnitPointer = void*(__fastcall*)(void*);
inline UnitPointer OriginalRoom{}, GetGame{};
inline std::atomic<Bridge*> Active{};

class Bridge {
    const D2RL::PluginContext* context_{};
    const Service* service_{};
    std::array<std::uint64_t, ActionHooks::CastLast> handles_{};
    AcceptActor accept_{};
    Action action_{};
public:
    auto Ready() const noexcept -> bool { return service_ != nullptr; }
    auto Prepare(const D2RL::PluginContext* context, AcceptActor accept, Action action) noexcept -> bool {
        Stop();
        context_ = context; accept_ = accept; action_ = action;
        const Service* service{};
        if (context->QueryService(D2RL::ServiceId::Network, 1, &service) != D2RL::ServiceQueryResult::Success
            || !service || service->version != 1 || service->size < sizeof(Service) || !service->wrap || !service->unwrap) return false;
        namespace C = AutoInteract::NativeContract;
        if (!context->CheckExpectedBytes(C::GetUnitRoomRva, C::GetUnitRoomBytes.data(), static_cast<std::uint32_t>(C::GetUnitRoomBytes.size()))
            || !context->CheckExpectedBytes(C::GetGameFromUnitRva, C::GetGameFromUnitBytes.data(), static_cast<std::uint32_t>(C::GetGameFromUnitBytes.size()))) return false;
        GetGame = reinterpret_cast<UnitPointer>(context->exeBase + C::GetGameFromUnitRva);
        service_ = service; return true;
    }
    static auto __fastcall ObserveRoom(void* unit) -> void* {
        auto* result = OriginalRoom(unit);
        auto* frame = CurrentFrame;
        if (result && frame && frame->owner && !frame->ambiguous && Active.load() == frame->owner) {
            __try {
                auto* game = GetGame(unit);
                if (frame->owner->accept_(game, unit)) {
                    if (frame->player && (frame->player != unit || frame->game != game)) frame->ambiguous = true;
                    else { frame->game = game; frame->player = unit; }
                }
            } __except (EXCEPTION_EXECUTE_HANDLER) {}
        }
        return result;
    }
    // The room observer supplies actor pointers only inside this command's
    // synchronous callNext. No pointer or SDK command handle survives a frame.
    static auto __cdecl Wrap(const D2RL::PluginContext* context, const Request* request, void* user) noexcept -> std::uint32_t {
        constexpr std::uint32_t PassThrough = 3;
        auto* self = static_cast<Bridge*>(user);
        if (!request || request->size < sizeof(Request) || !request->callNext) return PassThrough;
        Frame frame{self};
        auto* previous = CurrentFrame;
        CurrentFrame = &frame;
        std::int64_t result{};
        __try { result = request->callNext(request); }
        __finally { CurrentFrame = previous; }
        if (self && context == self->context_ && Active.load() == self
            && result != std::numeric_limits<std::int64_t>::min() && !frame.ambiguous && frame.game && frame.player
            && request->opcode >= ActionHooks::MovementFirst && request->opcode <= ActionHooks::CastLast)
            self->action_(frame.game, frame.player, static_cast<std::uint8_t>(request->opcode));
        // Preserve the loader's result, including refusal and other wrappers.
        return PassThrough;
    }
    auto Start() noexcept -> bool {
        if (!service_ || !accept_ || !action_) return false;
        namespace C = AutoInteract::NativeContract;
        if (!context_->InstallInlineHook(D2RL::MakeInlineHook(C::GetUnitRoomRva, C::GetUnitRoomBytes.data(),
                static_cast<std::uint32_t>(C::GetUnitRoomBytes.size()), reinterpret_cast<void*>(&ObserveRoom),
                reinterpret_cast<void**>(&OriginalRoom))) || !OriginalRoom) return false;
        Active.store(this);
        for (std::uint32_t opcode = ActionHooks::MovementFirst; opcode <= ActionHooks::CastLast; ++opcode) {
            const Registration registration{sizeof(Registration), opcode, Wrap, this};
            if (service_->wrap(context_, &registration, &handles_[opcode - 1]) != 0 || !handles_[opcode - 1]) {
                Stop(); return false;
            }
        }
        context_->LogInfo("D2R Pickit: using SDK command wrappers for walking and post-cast actions.");
        return true;
    }
    void Stop() noexcept {
        if (Active.load() == this) Active.store(nullptr);
        if (service_ && context_) for (auto& handle : handles_) {
            if (handle) service_->unwrap(context_, handle);
            handle = 0;
        }
        service_ = nullptr; context_ = nullptr; accept_ = nullptr; action_ = nullptr;
        // The loader owns restoration of the inline hook. Keep its original
        // valid until it has removed the hook after plugin teardown.
    }
};
}
