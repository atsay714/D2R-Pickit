#include "loader141_contract.hpp"
#include <cstring>
#include <iostream>

int main() {
    namespace L = AutoInteract::Loader141;
    constexpr std::uintptr_t base = 0x140000000, consumer = 0xC0DE5A4C030;
    auto chest = L::ChestBytes;
    auto relay = L::KeyRelayBytes;
    auto function = L::KeyConsumerBytes;
    std::uintptr_t slot = consumer;
    unsigned reads{}, failures{};
    auto read = [&](std::uintptr_t address, std::span<std::uint8_t> out) noexcept {
        ++reads;
        const void* source{};
        if (address == base + AutoInteract::NativeContract::Operation4Rva && out.size() == chest.size()) source = chest.data();
        if (address == base + L::KeyRelayRva && out.size() == relay.size()) source = relay.data();
        if (address == base + L::KeySlotRva && out.size() == sizeof(slot)) source = &slot;
        if (address == consumer && out.size() == function.size()) source = function.data();
        if (!source) return false;
        std::memcpy(out.data(), source, out.size()); return true;
    };
    auto check = [&](bool value) { if (!value) ++failures; };
    check(L::Validate(base, consumer, read) && reads == 4);
    check(!L::Validate(0, consumer, read) && !L::Validate(base, 0, read));
    // Check every byte, not merely the redirected call or entry prologue.
    for (auto& byte : chest) { byte ^= 1; check(!L::Validate(base, consumer, read)); byte ^= 1; }
    for (auto& byte : relay) { byte ^= 1; check(!L::Validate(base, consumer, read)); byte ^= 1; }
    for (auto& byte : function) { byte ^= 1; check(!L::Validate(base, consumer, read)); byte ^= 1; }
    slot += 8; check(!L::Validate(base, consumer, read)); slot = consumer;
    chest = AutoInteract::NativeContract::Operation4Bytes;
    check(!L::Validate(base, consumer, read));
    check(!L::Validate(base, consumer, [](std::uintptr_t, std::span<std::uint8_t>) noexcept { return false; }));
    std::cout << "1.4.1 chest, relay, export identity and complete key-consumer admission: " << failures << " failures\n";
    return failures ? 1 : 0;
}
