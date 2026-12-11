# D2R Pickit

Walking and post-cast pickup plus automatic container opening for Diablo II:
Resurrected, with live category switches, separate radii, and a searchable
Include/Exclude item picker. Auto Interact is built into the same Pickit DLL.
D2R Pickit is the successor to Auto Pickup Anything. Its stable plugin ID,
DLL filename and config filename remain unchanged for existing installations.
The standalone Teleport Auto Pickup plugin remains supported and available.

**Author and maintainer:** [atsay714](https://github.com/atsay714)  
**Version:** 0.13.1 (development) · **License:** MIT · **Runtime:** D2RLoader / Windows x64

## Installation

Requires D2RLoader and a compatible Windows x64 D2R runtime. Download the
matching ZIP from the project's releases or build it using [BUILDING.md](BUILDING.md).
The native fingerprints originated on D2R 3.3.0 build 93847. The 0.13.0
compatibility change was checked with D2R 3.4 build 95032 on D2RLoader
1.3.1-beta and 1.4.1-beta. On 1.4.1, live checks cover walking pickup and
post-cast callbacks; stationary post-cast item/gold pickup still needs an
end-to-end check. The 0.13.1 development build also verifies automatic chest,
urn, barrel and armor-rack operation on 1.4.1. Auto Interact still requires
verified active source Class catalogs for shared-callback objects. ABI 3 and the required
loader services must be available. All native compatibility checks still apply;
see [qualification limits](inspection/issue-8.md).

1. Close D2R and D2RLoader.
2. Extract **one** package into your D2R installation directory:
   - `native.zip`: global `d2rloader/plugins/` and `d2rloader/config/`.
   - `reimagined.zip`: the same files under `mods/Reimagined/d2rloader/`.
3. Start the game through D2RLoader. No first-run configuration edit is required.

These are native DLL packages, separate from the Reimagined launcher's JSON
User Plugins importer. The plugin supports global or mod scope. Keep only one
active copy. Restart after manual config edits; the item picker saves its lists live. Existing configs are retained
by the loader; copy new settings deliberately when upgrading.

DLL: `d2rl-auto-pickup-anything.dll`  
Config: `d2rloader/config/auto-pickup-anything.toml` in the selected scope.

Installation ZIPs contain the DLL, default TOML and supporting text documents.
Documentation, licenses and internal checksums live under
`d2rloader/docs/auto-pickup-anything/` in the selected scope. Every supporting
filename starts with `auto-pickup-anything.`, so they also remain distinct if an
importer flattens directories. Build metadata (`plugin.json`) and the item-code
catalog are retained in the repository/source ZIP and are not installed as
runtime JSON patches. The source ZIP is for building, not installation.

For a manager that reports a `plugins/plugin.json differs between ...` error,
remove its conflicting imported package entries and import the new packages.
If the manager still uses cached contents, manual installation can bypass the
package importer: copy only this plugin's DLL into the active D2RLoader
`plugins/` folder. The DLL embeds the default config, which D2RLoader creates
when missing. Keep existing TOML settings when upgrading and use one active
copy of each DLL. Do not remove character saves or environment history files.

## Auto Interact settings

Press **Ctrl+P → Auto Interact** for the built-in object opener. It has its own
toggle, loot-container/scenery-corpse/rock/rack categories, locked chests,
interaction range, scan interval and retry cooldown. Loot containers includes
ordinary chests, hidden/jungle stashes, hollow logs, baskets, jars, ordinary
urns, crates, normal barrels, cocoons and bone/skull piles. Town/personal stashes,
Evil Urns, exploding barrels and quest/event objects remain manual.

**Apply & Save** saves pickup selection, General and Potion routing changes
together. Auto Interact saves independently to the same
`auto-pickup-anything.toml`; object settings live in `[auto_interact]`. The item
pickup toggle and Auto Interact toggle are independent. Turning item pickup off
keeps automatic opening available. Live changes apply if the opener was active
at startup. Enabling after a disabled/validation startup requires restart.

`auto_interact.interact_range=0` keeps native reach; 1..20 uses that opening
distance without walking. Collision, idle/dead/cursor state, targetability,
keys, traps and native loot callbacks remain. Normal barrels keep native kick
reach. Locked chests default off. Move or cast once after entering a game to
acquire the actor. TCP/IP opening remains unsupported. Active source Class keys
require verified loose Objects TXT; packed mods without source are unqualified.
The `auto-interact` console command and Pickit log report opening counters and
average/max scan microseconds. Timings do not establish whole-game FPS impact.

### Upgrade from the separate Auto Interact test plugin

Close the game and keep both existing TOMLs. Back up and remove the retired
`d2rl-auto-interact.dll` from active plugin folders, then install the single
Pickit DLL. **Preserve your existing Pickit TOML when extracting the ZIP.** On
first launch, if `[auto_interact]` is absent, Pickit imports the sibling
`auto-interact.toml` once. It preserves your range, toggles, lock/key option,
validation/diagnostics and timing settings, along with item rules and comments.
The old TOML is retained as a backup and is no longer read after migration.
An existing `[auto_interact]` section always wins. A refused/malformed migration
leaves opening inactive and reports the problem without replacing legacy data.

Old Pickit configs with no object section or legacy file keep opening off until
you opt in. New installations ship useful opening defaults with range zero.
If an old Auto Interact DLL is still present, built-in opening stays inactive
and explains removing it and restarting. Item pickup continues to work.

## Configuration

```toml
# D2R Pickit 0.13.1 (stable config/ID: auto-pickup-anything)
# Ctrl+P opens the optional item picker. Apply & Save updates pickup settings live.
# Restart after manual file edits or changing validate_only. Master off retains your preferences.
enabled = true
# Optional troubleshooting mode; compatibility checks always run.
validate_only = false
# Item visibility delay after first eligible observation (0..10000 ms; 0 = immediate).
pickup_delay_ms = 0

[walking]
enabled = true
# Native distance units, not yards (1..9999; default 4).
pickup_range = 4

[teleport]
# Also covers other cast actions. Pickit owns this with cooperative Teleport 0.3.5+.
# Older Teleport keeps control through teleport-auto-pickup.toml; no update required.
enabled = true
gold = true
items = true
pickup_range = 4
interval_ms = 100
window_ms = 2000
diagnostics_enabled = true

[vanilla]
gems = true
runes = true
keys = false
health_potions = false
mana_potions = false
rejuvenation_potions = false

[reimagined]
# Reimagined gems have a different item code
gems = true
gem_stacks = true
rune_stacks = true

[item_codes]
# Exact item codes, not numeric item IDs. Both lists are optional.
# Include adds to the groups above; exclude always wins. Gold stays native.
# Common extras: "jew" = jewels; "cm1" = small charms;
# "cm2" = large charms; "cm3" = grand charms; "rvl" = full rejuvenation potions.
# Codes select every quality, so charm/jewel codes do not filter for uniques.
# Example: include = ["jew", "cm1", "cm3", "rvl"]
include = []
# Example: exclude = ["r01"] leaves El runes even when runes = true.
exclude = []

[d2rl]
match = ["enabled", "validate_only", "pickup_delay_ms", "vanilla.gems", "vanilla.runes", "vanilla.keys", "vanilla.health_potions", "vanilla.mana_potions", "vanilla.rejuvenation_potions", "reimagined.gems", "reimagined.gem_stacks", "reimagined.rune_stacks", "item_codes.include", "item_codes.exclude", "walking.enabled", "walking.pickup_range", "teleport.enabled", "teleport.gold", "teleport.items", "teleport.pickup_range", "teleport.interval_ms", "teleport.window_ms"]
```

| Setting | Includes |
| --- | --- |
| vanilla.gems | All 35 classic gem codes, chipped through perfect, including skulls |
| vanilla.runes | El through Zod |
| vanilla.keys | Ordinary keys; excludes Uber keys |
| vanilla.health_potions / mana_potions | All five standard sizes of the selected family |
| vanilla.rejuvenation_potions | Small and full rejuvenation potions |
| reimagined.gems | Reimagined's eight loose gem codes, including Chaos Onyx |
| reimagined.gem_stacks | Stacked forms of those eight Reimagined gems |
| reimagined.rune_stacks | Reimagined's El through Zod rune stacks |

The Reimagined switches default to true. Their item codes differ from vanilla
and select no unrelated vanilla items. Power orbs, crafting materials, Uber
keys, jewels, charms, equipment and other categories stay manual unless you
explicitly include their codes. The [catalog](catalog.json) lists the 130 codes
covered by the built-in category switches; custom lists can use other codes.
`[d2rl]` is loader compatibility metadata; retain it when editing item preferences.

### Custom item codes

Both lists ship empty, so the default pickup selection is unchanged:

```toml
[item_codes]
include = []
exclude = []
```

`include` adds items even when their category is disabled or absent from the
built-in catalog. `exclude` always wins, including over an explicit inclusion.
For example, pick up jewels and small charms, but leave El runes on the ground:

```toml
[item_codes]
include = ["jew", "cm1"]
exclude = ["r01"]
```

Use exact, quoted item codes of 1-4 lowercase letters or digits, not numeric
item IDs, display names or wildcards. Codes identify an item type, not its
quality: including `cm1` selects all small charms. Look up vanilla or mod codes
in the `code` column of `misc.txt`, `weapons.txt` or `armor.txt`; the catalog
above provides examples for the built-in groups. Codes from other mods work
when they follow the same format and the native compatibility checks pass.
Single or double quotes, multiline arrays, comments and trailing commas are
supported. Invalid lists prevent activation and produce a config error in the log.

Gold (`gld`) is controlled by the post-cast gold switch and normal game gold pickup; adding
it to an item list does not enable a second gold collector. Game pickup rules still apply
to every custom selection, including inventory capacity and collision.

When upgrading, existing configs without `[item_codes]` remain valid. To customize
one, add the section once before `[d2rl]`, retain the other settings, and add
`"item_codes.include"` and `"item_codes.exclude"` to `[d2rl].match` as shown in
the full default config above. Restart the game after editing.

### In-game item picker

Press **Ctrl+P**, rebind **Auto Pickup Settings** in D2R's Controls menu, or run
`auto-pickup-settings` in the loader console. Search by item name or exact code.
With the optional **I Hate TOMLs** plugin installed, Pickit also appears with a
blue **own window** gem. Its gear button opens the same settings window; opening
it again keeps your unsaved draft. IHT is not required or bundled, and loaders
without its communication service retain the existing hotkey and console UI.
Pickit continues to save through its own `auto-pickup-anything.toml`.

IHT's blue-mode API currently cannot specify Pickit's Hub slug
(`auto-pickup-anything`), so its update lookup for the display name **D2R Pickit**
remains an upstream follow-up. IHT also restores its own backed-up config values
at startup: while using it, edit settings in the game or follow its
[config-copy instructions](https://github.com/wild-healer/D2R-Tools/blob/main/plugins/i-hate-tomls/README.md#config-copies)
when editing TOML manually.

A resizable Windows overlay opens over the game with a scrollable **Item picker**
list. Every row has a checkbox: checked means pick up, unchecked means leave it.
Clicking a checkbox creates an explicit Include/Exclude override; the policy
column explains the current rule. Space toggles the selected row too.

After searching (for example, `orb`), **Pick up results** or **Leave results**
changes all matching items in one action, including results below the visible
area. **Use category defaults** removes overrides for those same matches.
The result count is shown on the buttons. Bulk actions use the rows displayed
when clicked, so a later search cannot redirect the action to different items.
**Overrides only** shows your explicit selections. The overlay takes keyboard
focus while open; Escape, Ctrl+P or Close returns focus to the game. This checkbox
frontend is preferred on all supported runtimes; the older paged native panel is
only a window-creation fallback.

The settings window uses the native Windows pointer and its own input queue.
It stays unowned by the game so game-side cursor hiding cannot affect settings,
and pointer movement does not wait for a software cursor repaint. Radius
controls repaint on open without requiring hover.

The **General** tab has a master switch, all nine category checkboxes,
walking/post-cast switches, post-cast gold/items switches, two pickup distance
fields (1-9999, default 4; native units, not yards), and a shared item delay
(0-10000 ms, default 0). The newer native panel exposes these through
**Options / Items** and paged Change buttons.

**Apply & Save** writes these settings and the include/exclude lists to the
existing active-scope TOML, then applies them to walking and built-in post-cast scans.
Closing without saving discards the draft. A failed config write leaves the
previous selection active. If another editor changed the lists after opening
the panel, close and reopen it before saving. Comments, diagnostic/timing settings
and loader metadata are preserved. Manual TOML edits and `validate_only` still
require restarting. Category, master, radius and pickup-delay changes saved through the window
apply live. Turning the master off retains your selections and stops this plugin's
item and built-in post-cast gold requests. The game's own gold pickup and other
plugins keep their normal behavior.

The search catalog comes from the **loaded, compiled Items tables** exposed by
the SDK, combining the available Classic, LoD and RotW banks for the current
mod environment. It is not a bundled vanilla item-name database. Item codes
are verified against the SDK's semantic lookup; numeric row IDs are never
saved or reused across mods. Names are resolved through the game's `d2r:<code>`
localization keys, including mod overrides. A name-ID fallback is admitted only
when numeric and key-based localization agree across diverse table rows; this
also handles new codes that reuse an existing base name. D2 color markers are
removed from search labels. If neither lookup can resolve a name, the exact
code remains searchable and visible.
Different codes with the same display name remain separate rows. Definitions
can include unused or non-dropping base types; presence in the picker does not
make an item drop or bypass normal pickup rules.

Reimagined's gem codes therefore appear from its loaded tables alongside any
classic definitions it retains. There is no mod-name heuristic or automatic
translation of an old saved code into a different mod's item. Saved overrides
absent from the current tables are retained and shown as unavailable, so they
can be reviewed or removed. Separate loader config scopes remain separate.
Codes select every quality of a base type; this is not a socket/stat/rarity rule
editor or loot-filter integration. Gold remains with the gold collector.

The picker requires table, lifecycle and UI-thread services. The Windows
frontend supports the older Widget service in D2RLoader 1.3.1-beta; it does not
require a loader upgrade. The native panel is used only when its optional
panel/widget helpers are available. If neither frontend initializes, TOML
remains available. No loose UI files or extra install JSON are required.
Tests exercise real hidden Windows controls and loader fixtures. The user
accepted the merged 0.10.0 gameplay retest on Reimagined with D2RLoader
1.3.1-beta / D2R build 93847. Controller navigation, TCP/IP live-config matching
and other game/mod environments require separate qualification.

### Import and export pickup rules

In **Ctrl+P > Item picker**, choose **Export rules...** to save the displayed
category switches and Include/Exclude lists to a TOML file outside the mod
installation. Unsaved rule changes are included in the export. Exporting does
not apply or save those changes to the active config.

Choose **Import rules...** to restore a portable export or an old full
`auto-pickup-anything.toml`. Review the imported selections, then **Apply & Save**.
Closing without saving discards the import. Other settings, including pickup
radii, potion routing and Auto Interact, retain their current values.

Imports transfer recognized rule fields into the current config rather than
replacing it. Added, unrelated or retired fields are skipped. Missing rule fields
retain the current draft value; an explicit empty Include/Exclude array clears
that list. Invalid recognized values, malformed TOML and files larger than
65535 bytes refuse the whole import without changing the draft. Codes missing
from the loaded item tables are retained as unavailable; different mods may use
the same code for different items, so review rules when changing mods.

Before applying imported rules, Pickit saves a full copy of the current active
TOML beside it as `auto-pickup-anything.toml.before-import-<unique-id>.toml`.
A failed backup or config write leaves the previous gameplay policy active.
Keep an export outside the mod directory before reinstalling. Imports retain
new destination settings and loader metadata, so copying old config text into
a new version is unnecessary. Existing missing settings already use defaults;
an update adding a setting does not itself require replacing the entire TOML.

The older native-panel fallback uses a TOML file path entered in **Search**
with its **Import rules** / **Export rules** buttons. For fallback exports,
choose a new file path. The Windows settings window uses normal file pickers.

### Potion belt routing

Press **Ctrl+P > Potion routing** to opt into custom potion destinations.
**Use custom potion routing** defaults off, including for existing configurations
without these settings. With it off, potions retain normal native placement.
Choose which potions to collect in General or Item picker as before; exclusions
still win. Routing does not enable potion selection by itself.

Each family (healing, mana, rejuvenation) has four belt-column checkboxes and an
**Inventory overflow** option. Columns are numbered 1-4 from left to right;
newly checked columns are appended to the displayed priority order. Existing
columns of the same potion family are filled before starting a free allowed
column, respecting the equipped belt's height.

When custom routing is enabled:

- Potions go to their family's allowed belt columns.
- If those columns cannot accept them, overflow allows a normal inventory pickup.
- With no columns and overflow enabled, that family goes directly to inventory.
- With no available column and overflow disabled, the potion stays on the ground.
- The native pickup still decides inventory capacity and acceptance; no item is
  deleted, split, or forced into an occupied slot. Manual pickups stay native.

**Apply & Save** persists and applies routing live, together with pending Pickit
selection/general changes. Closing without saving discards the draft. Auto
Interact remains an independent save. The native-panel fallback exposes routing
under Options. Turning custom routing off retains the chosen columns and overflow
preferences.

```toml
[potion_routing]
enabled = true

[potion_routing.health]
belt_columns = [1, 2]
inventory_fallback = true

[potion_routing.mana]
belt_columns = [3]
inventory_fallback = true

[potion_routing.rejuvenation]
belt_columns = [4]
inventory_fallback = false
```

Missing family settings default to no columns and no overflow. Columns must be
unique integers from 1 through 4. The shipped config includes the routing keys
in `[d2rl].match`; when upgrading an existing config, add those keys deliberately
if loader configuration matching is needed. Existing metadata is preserved by
the settings editor. TCP/IP routing/live-config matching remains unqualified.

The routing adapter validates additional native belt/inventory fingerprints and
installs one scoped belt-slot hook at startup, even with routing switched off,
so the setting can be enabled live. Unknown or modified fingerprints reject
activation. The hook delegates to native behavior outside a matching automatic
potion request. An optional RuffnecKk Stack Manager V1 routing provider can plan
whole-item destinations; an absent/inactive provider uses standalone routing,
while an incompatible provider refuses custom potion routes. Stack Manager is
not required or bundled.

## Pickup behavior

Movement actions begin pickup checks that continue every 100 ms while walking
or running, using the player's current position and live walking radius
(default 4). Each scan requests at most one selected item. Long paths keep the
checks active without requiring more clicks; they stop after a short arrival
grace period. Player IDs are resolved on each authoritative game update, and
session changes, disabling walking/the master switch, or unload cancel old work.
Checks respect collision and use the normal pickup entry, preserving the game's
acceptance, stacking and placement rules. There is no inventory sweep.
Both pickup radii support 1..9999. The plugin only searches the player's
neighboring game rooms, so 9999 does not mean map-wide pickup. Collision and
native acceptance still apply. The maintainer reported successful gameplay
testing of the expanded radius and rule import/export on 2026-11-18.
Auto Interact retains its separate 0..20 limit. The legacy native settings
panel cycles through radius presets up to 9999; the Windows window accepts
any integer in the supported range.
Walking radius applies to selected items; the game's own walking gold collector
is unchanged. Post-cast gold has its separate radius.
This is a separate collector; exact vanilla auto-gold selection parity is
unverified.

After a pickup request, the same item is skipped for one second for that player
if it is still on the ground. This covers refused requests, native exceptions,
and reported successes that leave the item behind. Other items remain eligible
on subsequent scans, so an uncollectable nearest item does not hold up the rest.
Successfully collected items disappear from the scan without delaying other
pickups. The cooldown is automatic and requires no configuration changes.

Walking and both Teleport Auto Pickup scan APIs share this cooldown. Retry
state contains player/item IDs and item codes, not stored native pointers, and
resets on game join/leave, local-player readiness, and plugin unload. A full
inventory does not stop all item attempts: native stacking or Auto Deposit may
still accept an item. The plugin preserves those normal pickup paths.

### Item pickup delay

Set **General > Pickup delay (ms)**, or root `pickup_delay_ms` in the TOML,
to **0-10000 milliseconds**. The default **0** preserves immediate pickup;
**1000** leaves eligible loot on the ground for at least one second after
Pickit first observes it. This is a minimum observation delay, not a drop
creation timestamp or a pause between different pickups. Actual attempts occur
on the next eligible scan/game update after the delay.

The timer is shared by walking, built-in post-cast item pickup and both item-scan
bridge versions. Repeated movement/casts do not restart it. Item-only follow-ups
finish already observed loot after the ordinary walking/post-cast window ends;
they do not discover new drops or extend gold pickup. Rules, radius, collision,
potion routing and the separate one-second request retry cooldown still apply.
Gold timing and Auto Interact are unchanged.

**Apply & Save** changes the delay live, including waiting items, using their
original first-observation times. Setting it to 0 releases them on the next
scan; increasing it extends their wait. Closing without saving keeps the active
value. Old configs omit the key and load with 0. Manual TOML edits require a
restart. Observed disappearance or a different item identity starts a fresh
timer; disabling the pickup master or changing sessions clears observation state.

When an older standalone Teleport plugin owns post-cast scanning, Pickit still
enforces the item delay in its bridge, but cannot extend that plugin's scan
window. A delay beyond its remaining window can require another cast/movement.
Use built-in post-cast pickup (or cooperative Teleport 0.3.5+) for item-only
continuations. Gold remains controlled by the owning collector.

### Built-in post-cast pickup and standalone compatibility

Pickit includes the landing-scan scheduler and gold collector from
[Teleport Auto Pickup](https://github.com/atsay714/d2rl-teleport-auto-pickup).
It scans after teleport and other cast actions without requiring a walk.
Gold respects the active game's carry cap, skips full wallets, and uses the
existing one-second no-progress retry guard. Item scans share the walking
selection and item retry guard. No gold cap is increased.

| Installed setup | Who owns post-cast pickup? |
| --- | --- |
| Pickit 0.10.0 alone | Pickit; General tab controls its radius, gold and items |
| Teleport 0.3.5 alone | Standalone, using its own TOML |
| Pickit 0.10.0 + Teleport 0.3.5 | Pickit; standalone loads without installing hooks or scans |
| Pickit 0.10.0 + Teleport 0.3.4 or older | Standalone, using its own TOML; updating Teleport is optional |
| Older Pickit/Anything + Teleport 0.3.5 | Standalone behavior remains active as before |

With the new pair, all settings and the master switch in Pickit control item and
post-cast gold pickup. Standalone's own config is kept intact and becomes active
again if Pickit is removed and the game restarted. No settings are automatically
copied between the two TOMLs.

Both binaries advertise a versioned ownership marker in a named DLL resource.
They inspect the current/global/active-mod plugin folders and loaded modules
before installing hooks. File probes map resources without executing DLL code,
so priority works regardless of load order. A new but disabled Pickit DLL also
reserves ownership. Remove it from active plugin folders and restart to use
standalone alone. No mid-session takeover or renamed-DLL detection is supported.
Keep one active copy of each plugin; an older Teleport copy found in these
folders retains the conservative legacy fallback until updated or removed.

An unmodified Teleport 0.3.4 cannot yield its hooks. Pickit keeps that workflow
working without requiring a Teleport update. Its post-cast controls are grayed
out with an explanation: edit `teleport-auto-pickup.toml` and restart to change
those settings, or optionally update Teleport to 0.3.5+ to manage them in Pickit.
The old standalone config remains untouched. Walking settings, category switches
and item rules stay editable in Pickit. In this mode, Pickit's master stops its
own item selections, while standalone still controls its own gold. The V1 item
bridge remains at distance 4 and V2 preserves the caller's radius, so older
versions remain usable.

The internal ID stays `auto-pickup-anything`, and the DLL/config retain their
original names. Existing lists and category settings remain valid; missing
walking/post-cast settings use the defaults above. This does not remove the
loader's normal saved-environment checks when changing a plugin setup.

Auto Deposit remains responsible for Reimagined bag/stash routing. Its 0.1.4
gem-bag path can miss delayed or burst pickups; the separate local pending-ID
queue fix addresses that issue. This repo does not contain or replace Auto
Deposit, and no bag transaction logic is embedded here.

Console command: `auto-pickup`. Log: the selected scope's
`d2rloader/logs/auto-pickup-anything.log`.
The status output includes `retry-skips` for items temporarily skipped,
`walking-follow-up-scans`, and `walking-queue-failures`. Sampled item-request
logs include the actual distance and configured radius to help diagnose refused
pickups. The existing `diagnostics_enabled` setting controls those sampled logs.

## Troubleshooting and removal

The plugin's status command and log report activation and compatibility checks.
`validate_only = true` checks compatibility without installing hooks; normal
play uses the shipped default `false`. An unknown or conflicting native
modification refuses activation rather than guessing addresses.

Issue #8 contains separate 1.3.1 and 1.4.1 reports. The original `0x48FE80`
failure was not reproduced with the local 1.3.1 setup. The attached 1.4.1 failure
was reproduced and addressed with SDK command wrappers. Live checks confirmed
walking item pickup and post-cast callbacks on 1.4.1; stationary post-cast item
and gold pickup still need an end-to-end check. The rebuilt DLL also passed
1.3.1 startup with the copied Reimagined plugin setup. The 0.13.1 development
build addresses the separate Auto Interact failure; see its
[analysis and live checks](inspection/auto-interact-141.md) and the original
[investigation](inspection/issue-8.md) for test limits. Existing 1.3.1 installations do not require a loader upgrade.

To disable, uncheck **Enable D2R Pickit** and Apply & Save, or set `enabled = false` in TOML and restart. To remove, close the game and
move its DLL out of the active plugin folder. It creates no custom items or
inventory pages. D2RLoader may show an environment-history warning after a
plugin change; keep plugin IDs stable and back up characters before changing
your setup. No save-history editing is part of installation or removal.

## Releases

The published Hub listing is backed up in [HUB_LISTING.md](HUB_LISTING.md).

See [RELEASING.md](RELEASING.md) for the D2RLoader Hub publishing workflow.
It builds and tests on Windows, then uploads the native package when a GitHub
release is published. Manual Actions runs build and package without publishing
when the optional release tag is left blank; see the release guide for retries.

## Development and credits

See [BUILDING.md](BUILDING.md) for builds, tests and packaging, and
[CHANGELOG.md](CHANGELOG.md) for changes. The maintainer and release author is
[atsay714](https://github.com/atsay714).

This project includes code adapted from RuffnecKk's MIT-licensed Auto Pickup
plugins and the MIT-licensed D2RLoader PluginSDK. Adapted native signatures and
hook patterns are credited in [UPSTREAM.md](UPSTREAM.md). Original notices are
preserved in [LICENSE](LICENSE) and [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).


Version 0.9.6 removes the software cursor and isolates settings input from the
game. Status and Auto Interact edits reuse
the item catalog instead of rebuilding thousands of rows. Built-in Auto Interact
uses positive range values as opening distance without walking; collision and
normal-barrel kick reach still apply. Zero remains native reach.
