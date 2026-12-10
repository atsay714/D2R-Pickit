# Issue 8: startup compatibility investigation

Investigated December 10, 2026. Source: [issue 8](https://github.com/atsay714/D2R-Pickit/issues/8).

## Two different reports

The original report names D2RLoader 1.3.1 and a failure at `0x48FE80`
(authoritative server-unit lookup). No startup logs or observed bytes were
provided for that report. The local Reimagined setup passed a fresh startup
with Pickit 0.12.1 and D2RLoader 1.3.1-beta. Its earlier gameplay log also records
successful item pickups. This original failure has **not** been reproduced.
Do not call it a game-build incompatibility on that evidence alone.

A further reproduction pass followed the original reporter's
[upgrade/downgrade history](https://github.com/atsay714/D2R-Pickit/issues/8#issuecomment-7475126583).
See the original-report matrix below. None of those runs reproduced the
`0x48FE80` failure.

The [December 8 attachments](https://github.com/atsay714/D2R-Pickit/issues/8#issuecomment-7509844803)
come from a second reporter using D2RLoader 1.4.1. They fail at the four walking
action-table slots `0x1D2A798`, `0x1D2A7A0`, `0x1D2A7A8`, and `0x1D2A7B0`.
This failure was reproduced exactly with the installed Pickit DLL as the only
plugin in a separate D2RLoader 1.4.1-beta directory. Diagnostic mode was used
first, so the failing run installed no pickup hooks.

Both setups read the same installed Blizzard data, `.build.info` version
3.4.95032. That metadata alone does not describe the code that D2RLoader runs.
The lookup function at `0x48FE80` matched the pickup witness in both processes.

## Verified differences and fix

On 1.4.1 the action-table entries for opcodes 1 through 18 point at six-byte
`FF 25 disp32` relays in the game image, starting at RVA `0x3E2C658`. Their
RIP-relative pointer slots lead to D2RCore's named `DispatchClientMessage`
export (core RVA `0xA55A00` in this release). The original handler RVAs, such as
`0x4AC050`, contain `CC` fill. Reusing those old function pointers would crash.

The old table is also bypassed during actual gameplay. An intermediate test
that admitted and patched its relays loaded successfully but produced no cast
callbacks when the disposable character moved and cast Fire Bolt. Startup
success alone is not evidence of functional pickup on this loader.

The revised implementation uses the public Network service's command wrappers for
opcodes 1 through 18. A separately fingerprinted room-lookup observer captures
the authoritative actor only during that wrapper's synchronous callNext. The
first attempted PlayerAction observer did not run inside movement wrappers;
read-only room lookups do. The observer preserves the room getter result and
uses the checked game accessor and authoritative lookup to validate the actor.
Frames touching multiple distinct player actors are refused. The
wrapper passes through the original result and then starts the same walking or
post-cast scheduler. Actor pointers and command handles do not survive the
wrapper frame. Follow-up work retains the existing session-bound game/ID
checks. Nested frames restore the previous frame, including on native faults.
The original action-table path remains unchanged when the new service is absent.
Unknown native witnesses still reject activation, including the original
server-unit lookup witness at 0x48FE80. No private D2RCore export is called.

After the table check was passed experimentally, post-cast validation exposed a second
1.4.1 difference: the vendored native stat adapter does not admit its replacement
stat reader. Use the public Stat service ABI 1 when available; older loaders
retain the existing fingerprinted adapter. Gold and level use Effective stat
values at layer zero. The checked cap routine's actual multiplier remains in
use, with its 32-bit multiplication semantics; no carry cap is raised. The
replaced private stat reader is not called on the service path.

The minimal Network-service prefix follows official PluginSDK
[`network.h`](https://github.com/D2RLoader/PluginSDK/blob/ae2e271b48219b345d03e5cd77f54345245f9ef7/include/D2RLPlugin/network.h),
including its wrapper request layout, callNext contract and PassThrough result.
The minimal Stat-service prefix follows official PluginSDK `stats.h` at
[`ae2e271b48219b345d03e5cd77f54345245f9ef7`](https://github.com/D2RLoader/PluginSDK/blob/ae2e271b48219b345d03e5cd77f54345245f9ef7/include/D2RLPlugin/stats.h).
Service ID 24, ABI 1, size through `readUnitStat` (32 bytes), and non-null function
availability are required. The vendored SDK and plugin ABI stay unchanged.

## Provenance

Published [D2RLoader 1.4.1-beta](https://github.com/D2RLoader/D2RLoader/releases/tag/v1.4.1-beta):

| File | SHA-256 |
| --- | --- |
| D2RLoader-1.4.1-beta.zip | `7c7bae39ca2be7a24afe8e968bbf6166c0e6c9152c9d68d8718988d9e4a3b03b` |
| D2RCore.dll | `2d6a9b406ebc3d10f8e7e07e248406274c2fce5a04a0118a0e97f4ed14fd3ec9` |

The ZIP hash was checked before use. The dispatcher entry was disassembled from
that DLL; a read-only process capture independently resolved its live relay.
Local logs, runtime copies and capture scripts are under ignored `.local/issue8/`.
Do not include game binaries, personal saves or logs in packages.

## Qualification limits

The intermediate table-only candidate passed 1.4.1 startup but failed the live
callback check. It is not the final implementation. The revised command-wrapper
implementation has offline regression coverage for forwarding the room argument
once, preserving native and wrapper results, rejecting unknown or ambiguous
actors, restoring frame lifetime, and cleaning up failed registration.
The full 30-test suite passed. Gold tests cover SDK read failures, invalid
wallets and an altered mod cap multiplier. Existing activation/runtime tests
exercise the unchanged legacy path. The picker UI fixture now selects only
its own process's window; its old class-only search collided with the real game
settings window during this investigation.

The final DLL was installed in both isolated clients. Its SHA-256 is
`74b1a596854fdbbf31066194ae33007a7c8d76e528cc8cbc79f87f15d73993e8`.
The build output and both installed test copies matched. Live checks on that
exact DLL established:

- **1.4.1 walking pickup:** the disposable character picked up a nearby item;
  the plugin logged `item request=1; item=6; distance=3; radius=20; picked=true`
  at 08:18:30 in the local test log.
- **1.4.1 post-cast dispatch:** Fire Bolt in Blood Moor produced cast callbacks,
  scheduled landing scan windows and subsequent game-update scans. Gold scans
  traversed nine rooms with no gold-wallet read errors, but no gold piles were
  present in those scans. This verifies dispatch and the SDK wallet-read path,
  not actual stationary item or gold pickup.
- **1.3.1 regression startup:** a separate client with the copied Reimagined
  plugin/configuration setup loaded all seven selected plugins. Pickit,
  Auto Deposit's tracked pickup entry, Auto Interact and the settings picker
  activated successfully. No existing character was entered for this retest;
  gameplay with the rebuilt DLL on 1.3.1 remains untested.

**Stationary post-cast item and gold pickup remain unverified.** Computer Use
was stopped with the physical Escape key before those end-to-end checks.
The normal installation's DLL and loader files were not replaced. The modern
isolated client uses a disposable character with a separate save path. The
revised binary is in `build/d2rl-auto-pickup-anything.dll`.

Auto Interact independently refuses its changed witness at 0x4B177A on 1.4.1;
this change does not qualify that feature, other plugins, TCP/IP, or D2RLoader
1.4.0. A loader upgrade is not required for existing 1.3.1 installations.

To diagnose the original `0x48FE80` report, obtain that person's complete startup
logs, actual plugin version and plugin list, and compare the observed bytes
and modification ownership. Do not remove that safety check to make it load.

## Original-report reproduction matrix

These checks used the installed, unmodified Pickit 0.12.1 DLL, not the revised
1.4.1 implementation. Its SHA-256 is
`7c0910be139f6713f7e683e4f3d7f1dfcc24ee1712999147511348436679e099`.
The game installation was still 3.4.95032. A new isolated directory and mod
with a separate save path were used for cases 1–5; no character was entered.
Pickit's diagnostic mode ran the compatibility checks without installing its
pickup hooks. The same directory was retained through upgrade and rollback;
the generated data was not manually cleared.

| Case | Setup | Result |
| --- | --- | --- |
| 1 | 1.3.1, Pickit only, fresh generated data | Validation passed; full startup completed. |
| 2 | Replace all three loader files with published 1.4.0 | Four action-table checks failed; `0x48FE80` still matched. |
| 3 | Replace all three files with the original 1.3.1 files, retaining generated data/configuration | Validation passed; full startup completed. |
| 4 | 1.3.1 launcher/core with the 1.4.0 MPQ left behind | Validation passed; full startup completed. |
| 5 | 1.3.1 launcher with the 1.4.0 core | Loader rejected the mismatched core before plugins loaded; different error. |
| 6 | Original Pickit in the isolated 1.3.1 Reimagined copy with all seven selected plugins | Pickit and Auto Interact activated; Auto Deposit integration accepted; full startup completed. |

Read-only process captures from cases 1, 2, 3, 4 and 6 matched **all 122 bytes**
of `GetServerUnitExpected`, not just its prologue. Each captured witness had
SHA-256 `3a958ba3ef8067807302ddd8f59bf9d811647208c664a1f72c584477b032b9e4`.
The old action-table addresses also returned after the full rollback.
The 1.4.0 ZIP matched its published SHA-256
`a4f45cbf28b597874e802019162bb19b1a6d40336761a4c3bf6b0ce9d64c0c95`.

The retained local 1.3.1 files were:

| File | SHA-256 |
| --- | --- |
| D2RLoader.exe | `93021dad48533bcfca8a95c69a0cc00cdb9008a3ce6ceba1d04c7aca71985a10` |
| D2RCore.dll | `2a868d013d2e0830bd2d9e04b918b19e46a73cf726c833e70d089b948fdeb5a2` |
| d2rloader.mpq | `1f02aa4e3179cb8a8417125160aa3ef18003ea81ee1a4f54e0a76fd3f22d933b` |

Full logs, captured witnesses and the comparison JSON are retained locally in
ignored `.local/issue8/original-rollback/evidence/`. The comparison script is
`.local/issue8/compare-original-witnesses.py`. Test clients were closed after
capture, and the earlier rebuilt DLL was restored in the legacy test copy.
No main-installation loader/plugin file was changed.

These results do not establish the original reporter's complete environment:
their Pickit version, other plugin/patch versions and observed mismatch bytes
remain unavailable. In particular, their mentioned Grail On setup was not
available locally. Neither a normal rollback nor the tested partial rollbacks
explain their reported error. No speculative change was made to the
`0x48FE80` check.
