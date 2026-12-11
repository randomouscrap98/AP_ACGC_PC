# Hidden choice window (2026-09-30)

`mChoice_pc_set_hidden(TRUE)` makes the next choice window invisible: not drawn, no open
sound, A always picks entry 0, B/cursor ignored. Cleared in `mChoice_MainSetup_Hide` when the
window finishes closing. Hooked in `aNPS2_select_player_init` so message 17 ("who are you?")
became a clickthrough into 18 ("of course you're <name>" + loading).

Dropped because 18 has an extra "sorry, of course it's you" page; now `aNPS2_whats_happen`
jumps straight to message 30 instead. Could be useful for other forced choices.
Patch is against the choice files at the time (TARGET_PC blocks only).
