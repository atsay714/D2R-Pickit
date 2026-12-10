#pragma once
#include <D2RLPlugin/api.h>
#include "../interact_settings.hpp"
namespace AutoInteract {
auto Start(const D2RL::PluginContext*, bool validationOnly, bool externalActions = false) noexcept -> bool;
void ObserveActor(void* game, void* player) noexcept;
void Stop() noexcept;
auto SettingsApi() noexcept -> const Reimagined::InteractSettings::Api*;
}
