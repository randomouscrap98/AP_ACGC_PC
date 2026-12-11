# Rover: rebuilt 10950 (timesanity, 2026-10-05)

First version of skipping Rover's time question. Kept 10950's page 1 ("Excuse me... Do you have a
second?"), replaced page 2 (the time question) with 10951's sit question (ROM bytes, pauses kept), and
retargeted the choice ids (37/38 -> 23/24) and next messages (10951/10977 -> 10952/10953). Rover still
started on 10950. Built + unit tested, never run in game.

Replaced by: start Rover on 10951 and patch it (drop the "Say, thanks!" page, "So," -> "Excuse me...").
Shorter, keeps 10951's own choices.

Patches apply on top of the replacement (they swap it back):
- `rover_rebuilt_10950.patch`: outer repo (`git apply` from the repo root).
- `test_pc_ap_strings.patch`: ignore/ repo (`git apply` from ignore/).
