# Upstream provenance

Current project author and maintainer: [atsay714](https://github.com/atsay714).

`src/i_hate_tomls_client.h` implements the blue-mode subset of the documented
header-only I Hate TOMLs client, with the same `PluginMenu::Connection::StartInterface`
entry point and `settings-menu` version-1 wire layout. Protocol reference:
[wild-healer/D2R-Tools](https://github.com/wild-healer/D2R-Tools/blob/074266ce5e494556768f8987ba32c6d39a14aca1/plugins/i-hate-tomls/include/i_hate_tomls_client.h),
commit `074266ce5e494556768f8987ba32c6d39a14aca1`, header blob
`a317e8d8d6604dab9667714937b009e8dc9989ff`. That header and its
[integration guide](https://github.com/wild-healer/D2R-Tools/blob/074266ce5e494556768f8987ba32c6d39a14aca1/plugins/i-hate-tomls/INTEGRATION.md)
explicitly permit copying the client into plugin sources. No IHT implementation,
art or DLL is included. The local client validates table bounds and functions,
owns/unregisters its deferred listener, resets retry state and releases its
provider lease after removing its UI callback. Registration is optional and
starts only after Pickit's settings UI is ready; opens enter Pickit's UI queue.

`src/plugin_communication_sdk.hpp` is an authored adapter for the official
PluginCommunication ABI-1 prefix through `releaseService`, service ID 21.
Layout source: PluginSDK 0.4.0 at
`03a5af9e0feb3f95f95e148e330e01f6635950df`,
`include/D2RLPlugin/plugin_communication.h`, blob
`3b596af62848369062e0875dc087f6336401c1fe`. Compile-time layout assertions and
runtime version/size/function checks keep the vendored ABI-3 SDK unchanged and
let older loaders omit this optional service. The existing PluginSDK MIT notice
remains included in packages. Fake-provider and native/Win32 UI tests validate
the adapter. `inspection/iht-blue-mode.md` records live blue-gem/gear checks
in both load orders on D2RLoader 1.3.1-beta and 1.4.1-beta, draft preservation
on each, and the 1.3.1 teardown assertions reproduced without plugins.

Upstream follow-up: IHT 1.1.1's blue-mode `InterfaceInfo` has no Hub slug and
its list derives one from the display name. Pickit's slug is
`auto-pickup-anything`, while **D2R Pickit** derives `d2r-pickit`. No workaround,
display-name change or duplicate green-mode registration is included.

Portable pickup-rule imports use unmodified toml++ 3.4.0 at commit
`30172438cee64926dc41fdd9c11fb3ba5b2ba9de` (MIT, Mark Gillard).
`third_party/tomlplusplus/UPSTREAM.md` records its source and file hashes;
the full license is included in installation packages.

Native function signatures, pickup calls, action-table hooks, and parts of the
compatibility and selection infrastructure were adapted from RuffnecKk Auto
Pickup 2.0.0 and Potion Auto Pickup in RuffnecKk-D2RLoader-Suite.

- Source: https://github.com/RuffDood/RuffnecKk-D2RLoader-Suite
- Pinned commit: `4d070a0ec7f3ea0d83bfdebc332f071cb0d21e2b`
- License: MIT, copyright 2026 RuffnecKk and contributors; retained in LICENSE.
- The radius reference of 4 comes from Potion Auto Pickup's config comment,
  not an independently verified recovery of vanilla auto-gold's full predicate.

The current plugins separate item selection from post-cast scheduling, use
generic identities and both scopes, check fingerprints before activation,
and cooperate over a versioned synchronous scan bridge. Auto Pickup Anything
has a limited nine-switch catalog. Teleport Auto Pickup schedules landing
scans using game/type/player-ID lookup rather than retaining native pointers.
Current changes and versions are documented in CHANGELOG.md.

The vendored PluginSDK headers/config helpers are from D2RLoader/PluginSDK,
tag `v3`, commit `4933e2c42cb2592958cd0df3b6dc5003102252d1`. Its original
MIT notice and file hashes remain in third_party/PluginSDK. The small SDK
CMake adapter came from the RuffnecKk suite. The SDK is included so this
repository and its source ZIP build independently.

`src/sdk_stat_reader.hpp` is a minimal authored adapter for the append-only
Stat service ABI 1 prefix documented by official SDK 0.5.0 `stats.h`, commit
`ae2e271b48219b345d03e5cd77f54345245f9ef7`. It checks service ID/version, size
through `readUnitStat`, and function availability without updating the pinned
ABI 3 SDK. `src/command_hooks.hpp` similarly adapts the Network service ABI 1
command-wrapper prefix and reuses the reviewed room/game lookup witnesses
for command-scoped actor capture. Provenance and qualification limits are
recorded in `inspection/issue-8.md`.

`src/auto_interact/loader141_contract.hpp` is an authored admission contract
from the published D2RLoader 1.4.1-beta binary and a read-only live comparison.
It fingerprints the revised chest call path and complete carried-key consumer;
the plugin does not call the private core export. Analysis, hashes and live
test limits are in `inspection/auto-interact-141.md`.

`src/picker_sdk.hpp` is an authored adapter for the append-only Widget ABI 1
tail documented by official SDK 0.4.0, commit
`03a5af9e0feb3f95f95e148e330e01f6635950df`, `include/D2RLPlugin/widgets.h`.
It checks size/version/function availability without changing the vendored SDK
or the plugin's ABI 3 requirement. Panel TextEntry uses that revision's flag 4;
localization ABI 2 uses its unchanged table shape. Native panel layout fields
follow the official `examples/widget-localization` example. The new picker
code is authored here and does not copy another plugin's item database.

The Windows frontend in `src/picker_window.*` is authored here using Win32
common controls. The feasibility reference was Item Database's independently
owned overlay and message thread:
https://github.com/falendar85/d2rr-item-database . No source or item database
from that project is included. This path uses existing public loader services
and does not depend on MapSense's renderer or private D2RCore exports.

The settings cursor surface is authored here with documented Win32 layered
window, cursor and timer APIs. It draws a shared Windows cursor into an owned,
nonactivating, click-through popup rather than hooking game rendering/cursor
functions or changing global ShowCursor counts. Relevant public contracts:
[layered windows](https://learn.microsoft.com/en-us/windows/win32/winmsg/window-features#layered-windows),
[cursor display](https://learn.microsoft.com/en-us/windows/win32/menurc/using-cursors#displaying-a-cursor),
and [SetCursor](https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-setcursor).

`src/post_cast/` adapts this maintainer's Teleport Auto Pickup 0.3.4,
commit `693106e6f4e5aafac1d312c8d5451eea0c4b99c7`, into an internal module.
It replaces the optional external item scan with a direct call into the same
item selector, synchronizes live settings, and cancels old scheduling tickets on
settings changes. The independently distributed standalone plugin is retained.
Its original RuffnecKk attribution remains covered by LICENSE.

`src/walking_pickup.inc` reuses that session-bound scheduler and the existing
authoritative player lookup for movement updates. It uses walk/run/town-walk
player modes (2/3/6), with the legacy D2MOO Player.h enum as a semantic reference.
The current runtime's already admitted UnitMode and GetServerUnit functions
provide the actual values/lookup; no legacy native addresses are transplanted.
The local read-only 93847 capture at workspace `inspection/pickup-radius/`
witnesses `0x471977` saving the fourth pickup argument and `0x471A6B..0x471A73`
comparing UnitDistance against that argument. This supports the configurable
native radius; it does not certify every mod or live walking behavior.

The MIT native-stat compatibility adapter is copied unchanged from the standalone
project under `third_party/RuffnecKkNativeStats`; SOURCE.json records the upstream
pin and file hashes. Its original LICENSE is retained and included in packages.

`src/pickup_coexist.hpp` is an authored protocol shared byte-for-byte with
Teleport 0.3.5. Named RCDATA `D2R_PICKUP_COEXIST` holds three DWORDs: magic
0x5049434B, protocol 1, and role 1 (Pickit owner) or 2 (yielding standalone).
Unknown/missing markers retain conservative legacy behavior. Resource mappings
use Windows data/image-resource flags without executing the probed DLL.

The authored `src/interact_settings.hpp` settings-only ABI is byte-identical
in Auto Interact 0.2.0 and Pickit 0.9.4. No native game pointer crosses it.
The pinned ABI-3 SDK has no PluginCommunication declarations; this compatibility
path pins the already-loaded provider with GetModuleHandleEx only for each
synchronous UI call. Provider calls serialize with unload and authoritative
scans, use the provider's own loader config API, and reject stale drafts. It is
not the newer SDK communication/lease service and adds no mandatory dependency.


## Built-in Auto Interact (0.10.0)

Authored by atsay714, lifted from the local Auto Interact 0.3.0 test project.
Canonical maintained source is now `src/auto_interact/` in this repository.
It includes the reviewed 93847 native witnesses, source Class catalog, policy,
bounded retry engine and SDK lifecycle scheduler. The former standalone repo
is historical. No sibling checkout or external Auto Interact DLL is needed.
Settings use internal callbacks and one Pickit config instead of the old DLL ABI.

The MIT paired object-accessor validator and tests derive from RuffnecKk
MapSense at `4d070a0ec7f3ea0d83bfdebc332f071cb0d21e2b`.
`third_party/RuffnecKkObjectContract/` retains its LICENSE, SOURCE.json pins and
file hashes. The existing native-stat adapter is reused for key quantity, with
normal consumption left to the native opener. D2MOO remains semantic research
only; none of its code, addresses or 32-bit layouts is incorporated.
See `inspection/auto-interact-native-research.md` and the accompanying contract
manifest for capture provenance and historical qualification boundaries.

## Potion routing contribution

The potion adapter, V1 Stack Manager consumer interface and live routing controls
were ported from RuffnecKk-D2RLoader-Suite `plugins/auto-pickup` at commit
`0febd3e3b97ba7ddc364b7909c3b670cbb62754f` (MIT):
https://github.com/RuffDood/RuffnecKk-D2RLoader-Suite/tree/0febd3e3b97ba7ddc364b7909c3b670cbb62754f/plugins/auto-pickup

This port adds an explicit off-by-default routing switch to preserve Pickit's
existing potion placement, retains upstream identity/defaults, and excludes
Suite packaging and Maps compatibility changes. Copyright 2026 RuffnecKk;
full MIT notice: `third_party/RuffnecKkNativeStats/LICENSE`.
