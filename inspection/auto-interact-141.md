# Auto Interact on D2RLoader 1.4.1

Investigated December 10, 2026, against the published
[1.4.1-beta release](https://github.com/D2RLoader/D2RLoader/releases/tag/v1.4.1-beta)
and D2R data build 3.4.95032. This work follows the pickup compatibility change
in 0.13.0. It is part of the unreleased 0.13.1 development build.

## Reproduction and native differences

With the 0.13.0 DLL in diagnostic mode, Auto Interact refused the obsolete
packet-reach witness at `0x4B177A`. In active mode Pickit's earlier room hook
also made the later Auto Interact check at `0x34B440` fail.

A read-only process comparison of all 40 Auto Interact witnesses, before
plugin mutations, found 38 exact matches. All seven operation-table pointers
still matched. The two differences were:

- The 111-byte old packet-handler excerpt at `0x4B177A` is entirely `CC` fill.
  Auto Interact does not call that handler. The directly called object reach
  and shape helpers at `0x34BC90` and `0x34BDE0` still match in full.
- In the 1,431-byte native chest body at `0x58E2F0`, only the four-byte relative
  operand of the call at `0x58E374` changed. It formerly called `0x4712A0`; it
  now calls a six-byte relay at `0x3E2C34C`. That relay reads a pointer at
  `0x3E2B598`, which resolves to D2RCore's `ConsumeCarriedObjectKey` export at
  core RVA `0xA4C030`.

The revised admission checks the entire revised chest body, exact relay bytes,
pointer equality with the loaded core's named export, and its complete
673-byte function body. No wildcard is used. The plugin never calls this
private export directly; the ordinary native chest handler retains that call
and responsibility for key consumption. Unknown changes leave opening inactive.

The 1.4.1 core SHA-256 is
`2d6a9b406ebc3d10f8e7e07e248406274c2fce5a04a0118a0e97f4ed14fd3ec9`.
The admitted key-consumer body SHA-256 is
`f4197ab582e00e373fc6d75880e898df05c4a0f78467111afc6eb26c2e20985f`.
The authored contract is `src/auto_interact/loader141_contract.hpp`.

## Actor acquisition and keys

On the SDK command-wrapper path, Auto Interact admits the room getter before
Pickit installs its hook. It receives the validated actor from Pickit's
command callback and does not install the old PlayerAction observer. The
existing local-player ID, game identity, session generation, busy/dead/cursor,
distance, collision and object revalidation checks remain in effect. No native
player/object pointer is retained beyond a scan or actor observation.

The 1.3.1 path keeps its original admission and independent PlayerAction hook.
Newer loaders use the public Stat service for carried-key quantity: stat 70,
layer zero, Effective value. Missing/failed reads or nonpositive quantity do
not authorize a locked chest. Older loaders retain the fingerprinted native
stat adapter. The game's chest handler consumes keys normally.

## Live checks

The isolated 1.4.1 client loaded only Pickit and a disposable level-one
sorceress under a separate save path. The test mod used unchanged vanilla
Objects TXT copied from the local extracted base tables and launched with
`-txt`; startup verified both 587-row source Class catalogs. This does not
qualify packed mods without verified source Class keys.

After one movement acquired the actor, supported `cheat ospawn` commands
created these objects near the stationary character in Blood Moor. There were
no manual clicks on the objects:

| Object | Class / operation | Observed result |
| --- | --- | --- |
| Chest | `LargeChestR`, row 5 / operation 4 | distance 3; result 0; mode-after 2; visibly open |
| Urn | `Urn1`, row 4 / operation 3 | distance 2; result 0; mode-after 1; visibly broken |
| Normal barrel | `Barrel`, row 7 / operation 5 | distance 2; result 0; mode-after 1; visibly broken |
| Armor rack | `ArmorStand1`, row 104 / operation 19 | distance 1; result 0; mode-after 2 |

The status command subsequently reported actor-observations 1, attempts 4,
completed 4, no-progress 0, native-refused 0, read-failures 0 and queue-failures
0. The test used range 20 and enabled locked-chest support at startup, but did
not exercise actual key consumption on a locked chest. The disposable character
was killed by a nearby zombie at the end of the rack check, then returned to
town. No normal character or main-installation DLL was used.

These live checks used the fixed implementation before the 0.13.1 version bump;
the DLL SHA-256 was
`e3f6d05fc0e1813b28cbd24bf4d4fbaaf43bfb51435e16c23ce0e6c8f787a2a1`.
Logs and read-only captures are retained under ignored `.local/issue8/`.

The final versioned 0.13.1 DLL has SHA-256
`fb46cfd105a9d5f88a315f43f1038837aa71eb4ec5dd650d4d6edce4e3f9613f`.
It passed startup again on 1.4.1 and on the isolated 1.3.1 Reimagined setup,
where all seven selected plugins loaded and Auto Deposit integration and
Auto Interact activated. No 1.3.1 character was entered for that regression
check. All 31 CTests and seven packaging tests passed on the final build.

### Locked-chest key consumption on the final build

On 2026-12-10, the final versioned DLL above was tested live on the isolated
1.4.1-beta client with the same disposable sorceress, range 20, and
`locked_chests=true`. `god 1` protected the character during this check.
No object tables or DLL code were changed for the test.

1. With no carried keys, `cheat ospawn 5,10` spawned ten ordinary chests in
   Blood Moor. Auto Interact opened nine. The remaining chest stayed closed
   through repeated scans for over a minute; its displayed label was
   **Locked Chest**. A manual click was used only during this no-key phase
   to confirm that label; it did not open the chest.
2. In town, `cheat spawn key,qty=2,inv=0` created a carried key stack. The
   inventory tooltip confirmed **Quantity: 2 of 12** before returning.
3. After returning to Blood Moor and clicking nearby ground, Auto Interact
   opened that previously locked chest. There was no manual chest click
   after adding keys. The key tooltip then confirmed **Quantity: 1 of 12**.
4. `cheat ospawn 5,20` created another batch. Seventeen opened initially.
   Moving around an obstruction caused one more automatic opening, and the
   final carried key disappeared from the inventory. Two chests remained
   closed; their lock state was not individually inspected.

The final status reported actor-observations 1, scans 4,449, attempts 28,
completed 28, no-progress 0, cooldown-skips 0, native-refused 0,
read-failures 0 and queue-failures 0. This verifies the no-key guard, actual
native key consumption from 2 to 1, and consumption/removal of the last key
on the final 0.13.1 build. The character was saved and the isolated client
closed normally. The plugin log is retained under ignored `.local/issue8/`.

## Regression coverage and limits

The 31-test Windows suite includes rejection after changing any byte in the
new chest body, relay or key-consumer function, wrong export target, unreadable
memory, and the old chest body on the new path. Native fixtures check external
actor activation without a legacy hook, SDK quantity failures/zero/negative
values, and the existing native fallback, identity and interaction guards.

Every scenery category, controller use, TCP/IP, other 1.4.1 plugins and
arbitrary packed/modded object tables remain outside these live checks. The
separate stationary post-cast item/gold pickup
qualification from issue 8 remains unchanged.
