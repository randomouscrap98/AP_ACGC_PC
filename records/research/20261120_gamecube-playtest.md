# GameCube playtest checklist

First extended GC playtest (user, from 2026-11-20). Setup, what to look for, and what to save when something breaks.
State of the build: [gamecube_port.md](20261119_gamecube-port.md); open work: [plan](../todo.md) "Release 0.7.0".

## Setup
1. Build (outer repo): `python3 configure.py --non-matching && ninja` -> `build/GAFE01_00/static.dol` +
   `foresta/foresta.rel.szs`.
2. Disc folder: `ignore/claude/scripts/gc/gc_disc_build.sh` -> `ignore/out/gc/disc_build/sys/main.dol`.
   It needs `dolphin-tool` once (to extract the CISO); with the flatpak:
   `flatpak run --command=dolphin-tool org.DolphinEmu.dolphin-emu`. The folder is symlinks into `disc_vanilla`:
   the flatpak must be able to read `ignore/out/gc/` (guess: fine with its default home access; untested).
3. Dolphin: open `disc_build/sys/main.dol`. "Emulated Memory Size Override" off. Logging: Log Types OSReport on
   (the `[AP]` lines), log to file.
4. Client: Archipelago >= 0.6.1 with the current apworld; launcher "Animal Crossing GameCube Client" (never started
   from the launcher GUI yet), or from a checkout `python -m worlds.animal_crossing.gc_client --connect host:port`.
   Start it before pressing Start in the game (Start is blocked until slot_data is in).
5. Card: a new town on an empty card, or a PC save GCI copied in (no outdoor furniture placed: the list is lost on
   the first GC save). Where the card lives (guess, GCI folder mode):
   `~/.var/app/org.DolphinEmu.dolphin-emu/data/dolphin-emu/GC/USA/Card A/`. The AP file is `DobutsunomoriP_AP`
   next to the town's `DobutsunomoriP_MURA`; back up both together, often.

## Try (first time on GC unless noted)
- Connect / reconnect: client before and after the game boots, server drop mid-play, game restart with the client up.
- Items and checks from real play: favors, shop buys (Catalogsanity), museum, fossils, beach / tree checks if on,
  loans; toasts and the tracker lines. (Only the Small Bell Credit and the Start gate were tested.)
- Pause menu (Z+Start, or Z in the pockets; was B+Z until 2026-11-20): AP pages, Storage, Save, Date & Time (also under Timesanity and a backward jump), Settings.
- Settings > Gameplay, each option doing its thing: Resetti (tested: harness), instant text, bite sound, less mail,
  no cockroaches, no fishing trash, easier critters, hidden bug / item hints, short shop talk.
- Global settings kept: change Gameplay / Overlay with the client running, restart game + client, values back
  (`animal_crossing_gc_settings.json` in the Archipelago user folder). AP tab = per town, kept after an in-game save.
- Card: save at the gyroid and in the pause menu, quit, reload: no lost items or double credits; card swap at the
  title (should refuse a town without its AP file).
- Long sessions: NES games, house upgrades, a festival day, the island (should be closed), K.K. Saturday (goal).

## When something breaks
- Dolphin log (`[AP]` lines), the client window text, a copy of the card folder, what you did just before.
- Crash / hang: Dolphin's message and whether the game froze or the client lost the game.
- Notes go to plan.md "Release 0.7.0" (one line per bug); I can reproduce most with `scripts/gc/` harnesses on a
  copy of the card.

---
_Migrated from the legacy notes repository (research/gamecube_playtest.md; first committed 2026-11-20). Original content preserved; links and paths adapted to this records layout._
