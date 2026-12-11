# Shared item pickup delay qualification

Issue: [#7](https://github.com/atsay714/D2R-Pickit/issues/7).

## Automated checks

The Release build passed all 33 CTests and seven packaging tests. The new
`pickup-delay` fixture uses an injected monotonic clock with the real collector,
walking hooks, built-in post-cast scheduler and both public item-scan bridges.
It checks zero/default behavior, exact delay boundaries, the 10000 ms maximum,
repeated and overlapping triggers, item-only continuations beyond normal scan
windows, late callbacks, live edits including zero, disappearance/replacement,
policy and radius revalidation, independent retries, bounded-cache pressure,
clock rollback/overflow, queue failures and disable/session/unload cancellation.
Post-cast tests separately check that item continuations do not extend gold's
window. Settings tests cover config validation, persistence, native presets,
Win32 controls, unsaved drafts and layout at minimum window size.

## Reimagined installation and live result

On 2026-12-10, the development 0.13.1 DLL was installed in the user's normal
Reimagined plugin scope. Its SHA-256, matching the local Release output, was:

`232ee0e5f36dd5523135ea710dabb5e8fc53e5347c97e9252101e139aa750da6`

The environment was D2RLoader 1.3.1-beta, D2R 3.4.0 build 95032 and Reimagined
3.1.0, with IHT 1.1.1 and the user's existing plugins, including Auto Deposit.
The previous DLL and both active/IHT config files were backed up locally before
installation. Installation itself left both configs byte-identical.

The agent created a fresh sorceress named `delay`, enabled starter health-potion
selection temporarily and loaded a 10000 ms delay. The settings window showed
the new field and 812 base item types. The dropped starter potion remained on
the ground beyond the interval; that check was inconclusive. The subsequent
zero-delay control required a manual settings edit because Computer Use did
not expose the separate Win32 settings window as a target. The user stopped
Computer Use with Escape before that control was completed by the agent.

The user then tested independently and reported: "it works." The installed
DLL still matched the hash above. The resulting config had `pickup_delay_ms`
set to 5000, health-potion selection enabled and an explicit `hp1` include.
The retained Pickit log recorded successful item requests and built-in cast
follow-up callbacks. These facts support the user-confirmed functional result;
they do not isolate the cause of the earlier skipped potion or establish exact
first-observation-to-request timing. The user's current tested preferences were
preserved instead of overwriting them with the older backup.

## Limits and retained evidence

This is user-confirmed live operation, not an agent-observed timing matrix.
Exact millisecond boundaries, every delay value, separate gold timing, stale
callbacks and legacy standalone Teleport limitations retain fixture coverage;
they were not all independently qualified live. No new multiplayer or shutdown
qualification is claimed.

The agent's initial temporary edit also placed a delay key in the Auto Interact
section. Pickit rejected it; the edit was corrected before a character was
entered. Two subsequent early loader launches crashed before plugin loading;
a later launch completed. Their cause was not isolated, and they are excluded
from successful live qualification.

Original DLL/config backups, pre-control logs, the installation manifest and
Windows startup-event records remain in the ignored directory
`.local/iht-live/pickup-delay-install-20261211-043409-977/`. Runtime logs,
personal configs, saves and game binaries are not committed or packaged.
