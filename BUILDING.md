# Building and packaging

Maintainer: [atsay714](https://github.com/atsay714).

## Requirements

- Windows x64.
- Visual Studio 2022 or newer, or Build Tools, with Desktop development with C++ and a Windows SDK.
- CMake 3.28+ and Ninja. The Visual Studio bundled tools work.
- Python 3.11+ for ZIP packaging and optional catalog regeneration.

The pinned D2RLoader SDK is included in `third_party/PluginSDK`. A clean checkout
builds without downloading dependencies or referring to another project.

## Build and test

Run `build.cmd` from a command prompt. It locates Visual Studio when needed,
builds a Release DLL, and runs CTest. From an x64 Native Tools prompt, the
equivalent commands are:

```bat
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build
ctest --test-dir build --output-on-failure
```

The tests use injected native functions and loader fixtures. They do not launch
D2R or call game addresses. Live-game behavior and multiplayer need separate
qualification; passing tests is not a claim that every D2R build is supported.

The automated suites cover configuration/selection, DLL and bridge ABI, activation and
session subscriptions, collector behavior, and retry timing. Collector tests
exercise the walking hook and both teleport bridge versions, including a
refused nearest item followed by a different successful pickup.
The pickup-delay fixture injects a monotonic clock into the real collector,
hooks and both schedulers. It covers 0/10000 ms behavior and exact deadlines,
repeated movement, both bridge versions, overlapping paths, standing beyond
normal windows, late callbacks, live increase/decrease/zero, observed identity
replacement, policy revalidation, unchanged retries, bounded-cache pressure,
clock rollback/overflow, queue failures and stale callbacks after disable/session
changes. Post-cast tests separately verify that item-only continuations do not
extend gold's window. Config/save and both UI frontends cover delay validation,
persistence, native presets and preservation of unsaved drafts. These are injected
fixtures. The user confirmed the installed pickup delay works in their
Reimagined setup on 2026-12-10; `inspection/pickup-delay.md` records the scope
and distinguishes that report from instrumented timing qualification.
The IHT suite exercises the optional blue-mode protocol with a fake provider:
both load orders, one deferred registration, older loaders without the service,
malformed tables, refused registration, retry-listener cleanup and provider-lease
release after unregister. Picker UI tests exercise the actual gear callback,
UI-queue failure, repeated opens with an unsaved draft, close/reopen, pending
opens during teardown, failed UI startup and ordinary hotkey/console operation
after IHT is removed. Both the native fallback and real Win32 controls are covered.
These fixtures do not launch IHT or D2R. `inspection/iht-blue-mode.md` records
live blue-gem/gear checks in both load orders on 1.3.1-beta and 1.4.1-beta,
plus draft preservation with IHT first on each. Shutdown is clean on 1.4.1;
1.3.1 exits with stats/object-pool assertions reproduced in a zero-plugin
control. IHT removed still needs live qualification. The Hub-slug override
awaits upstream support.
Picker suites also cover mod item identities, semantic table-column witnesses,
large catalogs, preservation of manual config edits, failed writes, paging,
unsaved drafts and partial UI registration cleanup. These fixtures validate
the plugin's control flow; they do not render D2R's native widgets. The Windows
frontend test creates real hidden controls, scrolls 6,000 rows, changes the
selection, types a search query, and checks action delivery and teardown.
It uses Common Controls v6 like the D2R host, checks initial radius values and
nonoverlapping tab layout before hover, and renders the click-through pointer
twice without mouse events. The pointer popup must be destroyed on teardown.
Compatibility fixtures verify that the older 56-byte Widget service still
registers the picker hotkey and console command through the Windows frontend.

The activation suites cover both load orders: Pickit owns all slots with a cooperative peer; a legacy peer retains the old split. Checkbox tests exercise mouse, Space, bulk-result snapshots and 6,000-row scrolling.
To additionally exercise the actual existing standalone DLL with injected loader
services and a synthetic admitted image (no game addresses are called):

```bat
build\activation_tests.exe config\auto-pickup-anything.toml C:\path\to\d2rl-teleport-auto-pickup.dll build\d2rl-auto-pickup-anything.dll
```

The standalone source is retained in its own repository. The embedded module in
`src/post_cast/` derives from the authored 0.3.4 implementation; source packages
include it and the pinned native-stat adapter without a sibling-repository dependency.

## Package

```bat
python package.py
```

This verifies the built DLL's identity, author, version and flags, then creates
global/native, Reimagined-layout, and self-contained source ZIPs in `dist/`.
Each ZIP includes SHA-256 checksums, documentation, and dependency license
notices. `dist/SHA256SUMS.txt` hashes the ZIPs themselves. The source ZIP can
build and test independently. Packages never include developer build output,
logs, character saves, credentials or publishing tokens.

Each installation ZIP stores text documents under
`<scope>/docs/<plugin-id>/`. Every document and checksum filename is prefixed
with the plugin ID, including dependency licenses. `plugin.json` and the
catalog are build/source files and never enter installation ZIPs. This avoids
generic JSON being interpreted as a runtime patch. The DLL and TOML keep their
normal paths. Verification rejects generic/unexpected files, case-insensitive
path and leaf-filename collisions, missing licenses, and invalid checksums.
The source ZIP retains its normal source-tree layout and root checksum manifest.

Run `python -m unittest discover -s tests -p test_packaging.py` for packaging
regressions. These include a simulated importer that flattens paths: this is
an additional compatibility check, not a claim to reproduce every manager.

For a different build or output directory, pass `--build-dir` or `--output-dir`.
`--mod-name` changes the mod folder in the mod-layout ZIP; the default is
`Reimagined`. Choose one installation scope per plugin.

## Release maintenance

The walking runtime fixture covers a single movement command followed by
position changes on game updates, radius boundaries through 9999, long paths, refusal
cooldowns, live edits, legacy Teleport ownership, and stale-session callbacks.
It models native pickup acceptance; it does not replace live-game testing.

Portable rule tests cover full configs and exports across schema changes,
missing/unknown fields, TOML syntax and invalid/oversized input. File tests cover
Unicode paths, exclusive backups, active-config alias protection and atomic
exports. UI fixtures cover import staging, conflict/backup/write failures and
draft exports. toml++ is vendored with its license; no download is needed to build.

Keep `plugin.json`, the CMake project version, `PluginInfo::version`, Windows
VERSIONINFO, config heading and changelog in sync. Keep the plugin ID stable:
D2RLoader records gameplay plugin identities in character environment history.
Do not store publishing credentials in this repository.

See [RELEASING.md](RELEASING.md) for the D2RLoader Hub workflow, repository
secret and Hub project-ID setup. Manual runs with no release tag build and test only;
publishing a GitHub release triggers the Hub upload.


## Built-in Auto Interact

The authored engine is under `src/auto_interact/`. It compiles into the Pickit
DLL without any sibling repository or runtime plugin dependency. The internal
settings callbacks persist `[auto_interact]` in the Pickit TOML; old cross-DLL
settings exports are absent. The source ZIP includes native research and pinned
object-contract/stat dependencies with their notices.

Tests cover source Class catalogs, explicit/native range, collision/keys,
identity retries, actor/session lifetime, internal UI saves, migration,
legacy-DLL exclusion, and actual combined-DLL load/cleanup. The combined test
uses injected mutation services and never calls native gameplay functions.
For additional capture admission, pass a reconstructed local image:

```bat
build\combined_activation_tests.exe build\d2rl-auto-pickup-anything.dll config\auto-pickup-anything.toml C:\path\capture-admission-image.bin
```

Code bytes come from the independent capture. The fixture normalizes table
relocations and models Auto Deposit's SDK ownership report for its captured
hook. The external D2RCore GetUnitStat thunk is absent from the image, so that
one helper is normalized to the adapter's separately tested native branch. This proves admission/control flow, not gameplay or real load order.
To prepare a migration file offline without modifying either input:

```bat
build\migrate_interact_config.exe old-pickit.toml auto-interact.toml new-pickit.toml
```

The helper refuses an existing output file. Review it before replacing the
active config. Runtime first-launch migration uses the same tested function.

## Potion routing validation

The potion adapter test uses native-call doubles to check column priority,
belt height, overflow, GUID scoping, manual-pickup delegation and exception
cleanup. Activation fixtures reject each added belt/inventory fingerprint in
turn. Picker tests cover routing opt-in, TOML round trips, invalid columns,
concurrent edits, real Windows checkbox events and refreshes without rebuilding
the item list. Walking fixtures preserve native potion pickup when routing is
off and verify that refused potion routes do not block another selected item.

These are offline checks. The upstream port still needs live gameplay, full
inventory acceptance, save/reload and multiplayer qualification. The optional
Stack Manager path needs separate active-provider gameplay coverage.
