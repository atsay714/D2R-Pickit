# I Hate TOMLs blue-mode live qualification

Tested 2026-12-10 in isolated D2RLoader **1.4.1-beta** and **1.3.1-beta**
clients. The initial four checks below used 1.4.1, active mod `CodexIssue8`,
and its existing disposable level-one sorceress and separate save path.
Follow-up tests covered both plugin load orders on both loaders. The 1.3.1
mod `CodexIhtLegacy` used a copy of that disposable character under its own
save path; no normal Reimagined character was entered. Only Pickit and IHT
were loaded, except for the explicitly plugin-free control session below.
The normal game installation and its plugins were not replaced.

## Artifacts

| Artifact | Version | SHA-256 |
| --- | --- | --- |
| Pickit DLL | 0.13.1 development | `ae5f919dd6a840747f4fa7a7448c302caa730f3377dc338de040054869b71aec` |
| IHT Hub archive | 1.1.1 | `e365ef4f013db7bc75dec866c97cd83eb7631e422aa10c2e4fa8b1378eaa234f` |
| IHT DLL | 1.1.1 | `f58f9b44a798f8160721d29e518eb3ee1af5b8000ce7086ff0ca0d5969ae89c9` |

The published [IHT release](https://d2rloader.net/hub/plugins/i-hate-tomls)
archive was checked against the Hub's release SHA-256 before extraction.
The installed Pickit DLL matched the Release build output. IHT used its normal
`aaa-i-hate-tomls.dll` name and loaded before Pickit. Update checks/chat notices
were disabled in the isolated IHT config.

IHT's log at 19:30:38.924 recorded
`auto-pickup-anything declared its own settings window`. At 19:30:43.566 it
reported all plugins loaded, with one schema client and one own-window client.
Both plugins loaded successfully and Pickit's Win32 settings frontend was ready.

## Blue gem

**Passed.** Opened IHT through the loader's `pluginmenu` command. The list
showed **D2R Pickit 0.13.1 by atsay714** with a blue gem, matching the
**own window** legend. IHT's own row had its separate green gem.

## Gear button

**Passed.** Clicking Pickit's gear closed IHT and opened **D2R Pickit Settings**.
The existing General, Item picker, Auto Interact and Potion routing tabs were
present, with 691 base item types from the loaded game tables. Opening again
through the gear brought the existing settings window forward.

## Unsaved draft preservation

**Passed with one manual edit.** Computer Use captured the unowned Win32
settings window as a related surface but did not expose it as a targetable
window. Attempting to target its controls activated the game instead. The user
therefore changed **Pickup distance while moving** from **20** to **123**,
left **Apply & Save** unclicked and kept the window open. The agent visually
verified 123, **Unsaved changes**, and an enabled Apply & Save button.

Without closing Pickit, the agent focused the game, reopened IHT through
`pluginmenu` and clicked Pickit's gear. The window returned with **123**,
**Unsaved changes**, and Apply & Save still enabled. The draft was not reset,
closed or saved by the gear operation. The post-cast radius remained 20.

The active Pickit TOML had SHA-256
`5e714df84c65414ee5995a45fd43dc85c160dc7d467821a3f48aeef78f284bce`
before testing, after the repeated gear click and after exit.

## Clean shutdown

**Passed.** With the unapplied settings draft still open, the agent focused
the game, opened its pause menu and chose **Save and Exit**. The client returned
to character selection and the settings window was no longer visible. Choosing
**Exit Diablo II** then ended the process normally, without a forced kill.

The loader logged **D2R main loop ended** at 19:36:14.483. PID 93784 was no
longer running. Its independent monitor report was removed; comparison against
the pre-test crash-directory listing showed no new retained reports. The Pickit
TOML remained byte-identical to its pre-test backup, so the unsaved radius was
not persisted.

## Reverse load order

**Passed on both loaders.** Temporarily renaming only the isolated IHT DLL
from `aaa-i-hate-tomls.dll` to `zzz-i-hate-tomls.dll` made Pickit load first.
The timestamps confirm that registration was deferred until tables loaded:

| Loader | Pickit UI ready | IHT ready | Pickit registered with IHT |
| --- | --- | --- | --- |
| 1.4.1-beta | 19:38:07.638 | 19:38:07.759 | 19:38:11.751 |
| 1.3.1-beta | 19:45:17.964 | 19:45:17.996 | 19:45:22.298 |

In each case, the live plugin list showed Pickit's blue gem and the gear
opened the existing settings window, with its loaded item catalog and saved
radius. The 1.4.1 process (PID 94876) exited through Save and Exit, then Exit
Diablo II; its log ended with **D2R main loop ended** at 19:40:16.182. No new
retained crash report appeared. The Pickit config hash stayed unchanged.

## D2RLoader 1.3.1

**Blue gem, gear and draft preservation passed.** The existing isolated
1.3.1 launcher/core hashes matched the retained versions documented in
`inspection/issue-8.md`. Both installed plugin DLLs matched the artifact
hashes above. The initial IHT-first run registered Pickit immediately:
IHT ready at 19:41:00.803, Pickit UI ready at 19:41:01.786, registration at
19:41:01.787.

The test client's console was disabled. The agent bound **Open I Hate TOMLs**
to **Ctrl+F9** through the native Controls menu, then used that binding to open
the list. This binding belongs to the isolated test client's loader config.
The blue gem and gear behaved as on 1.4.1. The Win32 UI displayed all four tabs
and 691 item types. With the user's manual edit from radius **4** to **123**
left unapplied, Ctrl+F9 followed by the gear preserved **123**, **Unsaved
changes**, and the enabled Apply & Save button. The post-cast radius stayed 4.

The active Pickit config was byte-identical to the post-startup UI baseline
before/after the draft check and after both completed sessions, SHA-256
`aa24614abcfd8b9d2304ea6a82133cba82735524ad17a66a2067152c701803a5`.
The older test config had undergone its existing startup settings migration
before this baseline was taken; the unapplied draft was never persisted.

**Shutdown exits, with baseline assertions.** Both completed 1.3.1 sessions
returned to character selection, hid the settings window and exited through
Exit Diablo II without being killed. PIDs 97492 (IHT first) and 79468 (Pickit
first) ended with **D2RCore unloaded**, at 19:45:03.938 and 19:46:57.064.
No crash report remained, but their logs contained five assertions:

- `s_StatsPool.IsEmpty()` at Save and Exit, `D2Common/src/Stats/Stats.cpp:1285`.
- `m_allocated == 0`, `m_sortedBlockCount == 0`,
  `_bcObjectPoolBlockListIsEmpty(m_usableBlocks)` and `m_freed == 0`
  at process exit, `object_pool.cpp:333/338/340/350`.

To isolate that result, both plugin DLLs were temporarily renamed to
`.dll.disabled`. A control launch used the same loader, arguments, mod and
disposable character. Read-only module enumeration verified **zero external
plugin DLLs loaded**. Save and Exit, then Exit Diablo II reproduced the same
five assertion messages. The control process (PID 48912) exited at
19:48:24.455 with **D2RCore unloaded**. This demonstrates that the assertions
do not require Pickit or IHT; it does not identify their underlying cause or
qualify 1.3.1 as assertion-free. No integration code was changed to suppress them.

One earlier 1.3.1 launch (PID 96188) honored the hidden startup flag and exposed
no interactive window. It was stopped before entering a character and excluded
from shutdown qualification. The completed UI/control runs launched normally.

## Qualification matrix

| Loader | Order | Registration, blue gem, gear | Unsaved draft | Shutdown |
| --- | --- | --- | --- | --- |
| 1.4.1-beta | IHT first | Passed | Passed, manual edit | Clean |
| 1.4.1-beta | Pickit first | Passed, deferred | Not repeated | Clean |
| 1.3.1-beta | IHT first | Passed | Passed, manual edit | Exits; baseline assertions |
| 1.3.1-beta | Pickit first | Passed, deferred | Not repeated | Exits; baseline assertions |

## Evidence and limits

Local logs and original test-client DLL/config backups are retained in ignored
`.local/iht-live/`. Logs use `modern-iht-first-`, `modern-pickit-first-`,
`legacy-iht-first-`, `legacy-pickit-first-` and `legacy-no-plugins-` prefixes.
`legacy-assertion-comparison.json` records the matching assertion sets;
`legacy-control-plugin-modules.json` records the zero-plugin control.
Both isolated clients remain closed with the tested DLLs installed and IHT's
normal `aaa-i-hate-tomls.dll` filename restored. No game binary, save, personal
log or IHT binary is added to source or installation packages.

Missing/incompatible IHT, native-panel fallback, and listener/lease teardown
retain automated fixture coverage; they were not separately exercised live.
No Pickit Apply & Save, portable-rule transfer, gameplay pickup, controller or
multiplayer behavior was newly qualified. The blue-mode Hub-slug override
remains an upstream follow-up. The 1.3.1 test mod did not provide verified
Objects source Class catalogs, and its existing Auto Interact warnings are
outside this settings-integration qualification.
