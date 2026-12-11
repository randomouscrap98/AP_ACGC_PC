# GameCube heap peaks per scene

Question (2026-11-20, before stage 7 / the GC pause menu): is the GC build tight on memory in heavy scenes?
Answer: **no**. Every scene measured keeps at least **2.47 MB** free in the play heap on our build, and our build
costs a constant ~389 KB against vanilla in every scene.

## Method
- Harness `gc_heap_watch.py` (Dolphin 2603a, sandbox, JIT, Null video): polls
  `zelda_arena` (the play scene's heap, built in the scene's THA; actors, furniture, displays all `zelda_malloc`) and
  `malloc_arena` through DME every ~0.1 s, keyed by Save `scene_no`; keeps the lowest free per scene. Polls in the
  first second after a scene change are skipped (scene_no flips before the old arena is torn down). Allocations
  that live shorter than a poll are missed.
- Save: the user's late AP town (seed 89020311689418938172 slot 2, `_next` copy in `ignore/out/gc/user_save/`):
  Nookington's, mostly donated museum, LL house with basement and upper floor furnished, 43 outdoor furniture
  pieces (GC shows their leaf placeholders, outdoor furniture isn't on GC).
- Our build: gc_ap_e2e's local seed + gc_client.py in a thread, harness-written AP card file (the title gate).
  Vanilla: same save, plain disc.
- Resetti: PC saves keep `reset_flag` set (Resetti is off on PC); the watcher clears `common_data.reset_flag`
  (+0x28868, same in vanilla) during the continue talk.
- Scenes: the player's house door static tables in ac_my_house (`next_scene_no`, `startX`, `startZ`) are patched
  through DME, so walking into the house (A at the door) loads any scene with that scene's spawn point. One fresh
  boot per scene (~75 s).

## Results (lowest free bytes in zelda_arena; malloc_arena 256,000 free throughout)

| scene | vanilla | our build | difference |
|---|---|---|---|
| title demo | 2,692,400 | 2,302,896 | 389,504 |
| town (FG) | 2,940,112 | 2,550,224 | 389,888 |
| MY_ROOM_LL1 (house main floor) | 2,856,896 | 2,468,400 | 388,496 |
| MY_ROOM_BASEMENT_LL1 | 2,857,760 | 2,469,264 | 388,496 |
| MY_ROOM_LL2 (upper floor) | 2,924,304 | 2,535,600 | 388,704 |
| MUSEUM_ROOM_FOSSIL | 3,046,896 | 2,657,616 | 389,280 |
| MUSEUM_ROOM_FISH | 3,053,392 | 2,663,728 | 389,664 |
| MUSEUM_ROOM_PAINTING | 3,067,824 | 2,678,640 | 389,184 |
| MUSEUM_ROOM_INSECT | 3,121,680 | 2,723,728 | 397,952 |
| MUSEUM_ENTRANCE | 3,133,568 | 2,744,608 | 388,960 |
| DEPART_2 (Nookington's upstairs) | 3,072,496 | 2,683,376 | 389,120 |
| DEPART (Nookington's) | 3,103,648 | 2,714,560 | 389,088 |
| BROKER_SHOP (Redd's tent) | 3,113,344 | 2,724,288 | 389,056 |
| NEEDLEWORK (Able's) | 3,131,824 | 2,742,800 | 389,024 |
| POLICE_BOX | 3,138,464 | 2,749,600 | 388,864 |
| POST_OFFICE | 3,155,680 | 2,766,816 | 388,864 |
| MY_ROOM_LL1 just before the NES starts | 2,578,576 | 2,189,616 | 388,960 |
| **NES running (famicom_emu, Clu Clu Land)** | **1,591,104** | **1,202,304** | 388,800 |

NES row: largest free block 976,752 (vanilla) / 614,352 (ours); `malloc_arena` 0 free in that state on both (the
emulator takes the rest of it as its XFB, `famicom_emu.c:177`), so the NES is the lowest point by far.

- Free memory is flat inside a scene (allocations happen at scene load; free = one block at the end).
- The difference is the REL growth (code/data/bss out of the THA) plus our allocations; constant, so any scene's
  margin on our build = vanilla's margin - ~390 KB.
- The town has the lowest free of the outdoor/indoor play scenes after the house rooms.

NES method: the save has no NES (no 0x1DA8-0x1DF3 item in the GCI), so the `nes:5:6` step writes
FTR_FAMICOM_COMMON00_SOUTH (Clu Clu Land) into the empty main-floor square 5,6 of homes[2] in RAM before entering;
walk up, A through the prompts. The watcher keys the famicom state apart by `game->exec`.

## Conclusion for stage 7
Lowest point on our build: **1.20 MB free** (NES, small ROM); every play scene >= 2.47 MB. The pause menu code and
its statics come out of the same arena (REL growth), likely tens of KB: no cut list needed. Watch the NES row when
the REL grows a lot (e.g. the dt option B would give some back).

## Not measured
- Bigger NES ROMs (The Legend of Zelda is the largest of the NES set; ROM data comes out of the same arena).
- Island (closed in AP; no offline mode on GC), villager houses, events (fireworks, festivals), a town with every
  villager outdoors, other players visiting, real hardware.
- Peaks shorter than a 0.1 s poll.

## Raw logs
`ignore/out/gc/heap/<build|vanilla>_<SCENE>.log` (reproducible: `gc_heap_watch.py build|vanilla --steps
"door:<SCENE>,p"`).

---
_Migrated from the legacy notes repository (research/gamecube_heap_peaks.md; first committed 2026-11-20). Original content preserved; links and paths adapted to this records layout._

_Code, test and tool paths mentioned above still live in the legacy notes repository; see the migration report for the pending code move._
