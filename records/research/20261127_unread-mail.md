# Throwing away unread mail: research

plan.md "Throw away unread mail". pi report 2026-11-27, reviewed by Claude; copied unchanged below the line (brief:
`ignore/pi-briefs/2026-11-27_unread_mail_research.md`). Hard rule from the user: never throw away a letter with a
present. Decisions (user 2026-11-27): both designs, always on (`GAME_ENHANCEMENTS`, no toggle), vanilla "Yes / Quit"
confirm, post office present hole fixed, single "Throw Away" indoors too. Built by Claude the same day: macro
`mTG_MAIL_MARK_KEEP` (exe cleanup: present or the player's own unsent letter stays), mark rules without the read
test (+ present test in the mailbox / card tables), single-letter menus by present only. Not run in game.

---

Status: DONE

### Summary
The 0.7.0 "GameCube: mail can be deleted indoors" line is *not* a GC-only patch: it is one compile-time
`#ifndef` in the shared decomp (`GAME_ENHANCEMENTS`), which the PC build has defined since the QoL port, so PC
already has it. It only covers the **X-mark bulk delete of *read* letters in the pockets**; unread letters cannot
be thrown away anywhere, by any path, and the single-letter "Throw Away" row is still outdoor-only. Both proposed
designs are pure decomp condition edits in `src/game/m_tag_ovl.c` (one file, no AP module/DLL/client code), and the
hard rule is enforceable with the existing `Mail_c.present` field that every delete site already looks at.

### Files changed
- none (research only; nothing in the source tree touched). This report is the only new file.

### Acceptance

### 1. What the GC "mail can be deleted indoors" actually covers
**The change:** `src/game/m_tag_ovl.c:4375` `mTG_mark_enable_check`, mail case at 4396-4403:

```c
                        case mTG_TABLE_MAIL:
                            /* mail can be deleted indoors too */
                        #ifndef GAME_ENHANCEMENTS
                            if (field_type == mFI_FIELDTYPE2_FG)
                        #endif
                            {
                                res = mTG_MARK_TYPE_INV_FG_MAIL;
                            }
```

With `GAME_ENHANCEMENTS` the `field_type == mFI_FIELDTYPE2_FG` test is compiled out, so mail rows in the pockets
are markable in *any* scene. `field_type` is set by `set_field_type` (`src/game/m_field_make.c:1131`): `FG` only
outside in the town (`mFI_FIELD_FG`), else `PLAYER_ROOM` / `NPC_ROOM` / `ROOM`.

Git history: `c568a917` ("porting over Quality of Life changes from Animal Crossing Deluxe") introduced the guard
as `#ifndef PC_ENHANCEMENTS` — i.e. **PC had indoor mail delete first**; `0348857f` ("game enhancements into gc")
renamed it to `GAME_ENHANCEMENTS` so the GC build got the same line.

**Player trigger (bulk path, the only path the QoL affects):**
1. X (`mTG_move_base`, `m_tag_ovl.c:7790`, `BUTTON_X` at 7815) → `mTG_mark_proc` (7539) →
   `mTG_mark_main` (4746) → `mTG_mark_main_sub` (4451) sets `inv_ovl->mail_mark_bitfield2` (4519-4544).
   (0.6.0's hold-X-and-move repeat, `pc_tg_drag_mode`, sits on the same call, 7773-7787.)
2. A on a marked letter → `mTG_select_tag_decide_mail` (6926) returns `mTG_TYPE_FIELD_MAIL_MARK` (6937-6952) =
   `mTG_field_mail_mark` (939) = "Throw All Away / Quit".
3. `mTG_dump_mail_mark_conf_proc` (4188) → type `mTG_TYPE_DUMP_MAIL_MARK_CONF` (944) = "Yes / Quit".
4. `mTG_dump_mail_mark_exe_proc` (3417) → 24-frame shrink; `mTG_move_delete` (7969) clears the letters
   (`mMl_clear_mail` at 8018-8057).

**Coverage (pockets / mailbox / card letters, read / unread):**

| place | mark rule (X) | confirmation | actually deleted |
|---|---|---|---|
| pockets (`mTG_TABLE_MAIL`, `mSM_IV_OPEN_NORMAL`) | 4513-4545: not empty, **read** (`RECV_READ`/`RECV_PLAYER_PRESENT_READ`), received, **no present**; now any scene | yes | yes |
| pockets while the house mailbox is open (`mSM_IV_OPEN_MAILBOX`) | `INV_MAILBOX`, allowed by field type even in vanilla | yes | yes |
| house mailbox slots (`mTG_TABLE_MBOX`, `mSM_OVL_MAILBOX`) | 4550-4561: not empty, received (no read/present test — and its `mode != CHK || != OFF || != CLR` test is dead-true) | yes | only read + no present: the exe cleanup 3433-3435 unmarks the rest |
| card letter storage (`mTG_TABLE_CPMAIL`, `mSM_OVL_CPMAIL`) | 4562-4573: not empty, received | yes | only read + no present (exe cleanup 3449-3450) |

So: **read letters only**, no presents, pockets + mailbox + card storage, and the indoor relaxation applies to the
pockets table. Unread letters can never be bulk-deleted (the exe cleanup at 3433-3466 drops any mark whose font is
not `mMl_FONT_RECV_READ` / `mMl_FONT_RECV_PLAYER_PRESENT_READ`). The single-letter A-menu is untouched by the QoL:
it still hides "Throw Away" indoors (see 3.).

Evidence it is code-verified but not playtested: I only read the code (runtime testing in Wine is yours).

### 2. Can PC use the same code? What is missing on PC?
Yes — **PC already runs it**. The only guard is `GAME_ENHANCEMENTS`, defined for:
- PC: `pc/CMakeLists.txt:49` (`GAME_ENHANCEMENTS # ... indoor mail delete`),
- GC: `configure.py:369` (non-matching/AP build).

Nothing about it is input-dependent: it is the vanilla gamepad X (mark) and A (menu) inside the game's own submenu;
PC maps X by default (`pc/src/pc_keybindings.c:10` keyboard `X`, `:73`/`:101`). There is no PC-only or GC-only mail
code. What is "missing" is missing on both:
- unread letters (single and bulk),
- the single-letter "Throw Away" row while indoors (still `ROOM_RMAIL`/`ROOM_SMAIL`, 7019-7026).

### 3. The vanilla flow (read / throw away), and where a hook goes
Data: pockets `Now_Private->mail[10]` (`mPr_INVENTORY_MAIL_COUNT`, `include/m_private.h:82`); house mailbox
`Common_Get(now_home)->mailbox[10]` (`HOME_MAILBOX_SIZE`, `include/m_home_h.h:16`); card letter storage
`mCD_keep_mail_c.mail[8][20]` (`include/m_card.h:156-164`, post office "save letters to card" → `mSM_IV_OPEN_CPMAIL`,
`src/actor/npc/ac_npc_post_girl.c_inc:468-471`).

All of it is `src/game/m_tag_ovl.c`:

- **Menu choice**: `mTG_select_tag_decide_mail` (6926). Word lists at 776-814, label table at 1126-1131.
  - `mTG_def_rmail` (776) = Read / Grab / Throw Away / Quit
  - `mTG_room_rmail` (783) = Read / Grab / Quit  ← the indoor + unread + present variant
  - `mTG_def_rmail_pre` (789) = Read / Grab / Present / Quit
  - `mTG_def_smail` (796) = Rewrite / Grab / Throw Away / Quit; `mTG_room_smail` (803) without Throw Away.
  - Pockets (7002-7029): menu index = `mail_next_type[mail_flags]` (bit0 present, bit1 received). Then the
    downgrade `if (field_type != FG || font == RECV_PLAYER_PRESENT || font == RECV)` swaps `DEF_*MAIL` →
    `ROOM_*MAIL`, i.e. **indoors or unread ⇒ no Throw Away**.
  - Mailbox (6992-6999): unread *or* present ⇒ `ROOM_RMAIL` (no Throw Away).
  - Card storage (6984-6990): unread ⇒ `ROOM_RMAIL`; a *read* card letter with a present gets `DEF_RMAIL`
    because `present` is not tested here — see the hard-rule note below (believed vanilla hole, code read only).
- **Read**: "Read" → `mTG_read_proc` (4816): opens the letter board (`mSM_BD_OPEN_READ`), flips
  `mMl_FONT_RECV`→`mMl_FONT_RECV_READ` (and `..._PLAYER_PRESENT`→`..._PLAYER_PRESENT_READ`, 4820-4824), and sets the
  paper's collected bit. **That font byte is the read flag** (`include/m_mail.h:35-39`).
- **Throw away (single)**: "Throw Away" → `mTG_next_open_proc` (4196) → confirm `mTG_TYPE_DUMP_MAIL` (816) →
  `mTG_dump_mail_proc` (3598) (24-frame shrink) → `mTG_move_delete` (7969) → `mMl_clear_mail`
  (8018-8057 for the single case). `mMl_clear_mail` (`src/game/m_mail.c:65`) is a `bzero` — **it destroys
  `Mail_c.present` (offset 0x02C)**.
- **Bulk**: the X-mark path in 1.
- **Present**: `mTG_catch_proc` (4253): for the letter row (`sel_tag_idx == 0`, not mailbox/card menus) it moves
  `mail->present` into a free pocket (`mPr_GetPossessionItemIdx(... EMPTY_NO) != -1`) and sets
  `present = EMPTY_NO`; with full pockets it refuses. Note the letter icon already shows the gift
  (`mSM_draw_mail`, `src/game/m_submenu_ovl.c:1547-1553`).

Hook points therefore are exactly two predicates: *"is this letter readable-as-deleted"* in
`mTG_select_tag_decide_mail` (row present/absent) and in `mTG_mark_main_sub` + `mTG_dump_mail_mark_exe_proc`
(mark allowed / mark honoured).

### 4. Designs (PC + GC)
Both are `GAME_ENHANCEMENTS` sites in `src/game/m_tag_ovl.c` only — no `AP_HOOKS` site, no AP module, DLL, sidecar
or apworld change, so PC and GC get identical behaviour (GC needs the same single line already present in
`configure.py:369`).

**Design A — "Throw Away" on unread letters (single letter, recommended)**
Three condition edits in `mTG_select_tag_decide_mail`:
1. pockets (7002-7029): don't swap `DEF_RMAIL`→`ROOM_RMAIL` for unread/indoor; `DEF_RMAIL` is already only reached
   when `present == EMPTY_NO` (`mail_next_type` index 2), so the row is present-safe by construction;
2. mailbox (6992-6999): `return mail->present != EMPTY_NO ? mTG_TYPE_ROOM_RMAIL : mTG_TYPE_DEF_RMAIL;`
   (drop the two font tests);
3. card storage (6984-6990): same, which *also* closes the vanilla "read card letter with a present" hole.
   (No new word list is needed: `mTG_def_rmail` already ends in the `mTG_dump_mail` "Yes / Quit" confirm, so
   no new UI and no new strings.)
Present detection: `Mail_c.present != EMPTY_NO` (0x02C); the option simply is not in the menu otherwise, exactly
like vanilla's read-with-present letter today — player sees Read / Grab / Present / Quit and must "Grab" first
(refuse-by-absence, no popup). Requires a free pocket for the grab, as vanilla.
What the player gets: A on an unread letter → "Throw Away" → "Yes / Quit" → letter shrinks away.

**Design B — bulk X-mark for unread letters (the answer to "AP sends a lot of mail")**
- mark rule: drop the read-font clause in the pockets branch (4539-4545) and in the mailbox branch (4528-4534);
  keep the `present` tests; ideally also add `mail->present != EMPTY_NO` to the `mTG_TABLE_MBOX` (4550-4561) and
  `mTG_TABLE_CPMAIL` (4562-4573) rules so a mark never appears for a letter the exe cleanup will drop anyway;
- exe cleanup `mTG_dump_mail_mark_exe_proc` (3417): drop the `font != RECV_READ && font != ..._READ` clause in the
  mailbox loop (3433-3434), pockets loop (3465-3466) and card loop (3449-3450); **keep every
  `mail->present != EMPTY_NO` test** — that is the last check before `mMl_clear_mail`.
Present detection: the same field, already tested in all three exe loops; a present letter stays unmarked (or is
silently unmarked at "Yes"), i.e. nothing is destroyed and the letter stays in the list (refuse). Player sees the
normal "Throw All Away / Yes" flow; the only change is that unread letters stay marked.
Free bonus: the 0.6.0 hold-X-and-drag marking (`pc_tg_drag_mode`, 7539-7560/7770-7790) then works on unread mail too.

**Recommendation**: do both; they share no new code and A is 3 edits, B is 5 edits in one file. Unconditional under
`GAME_ENHANCEMENTS` (same family as the existing indoor delete). If a switch is wanted instead, it is *not* one
line: `PCSettings` field + `pc_settings.c` load/save + `pc_settings_menu.c` row + `GC_AP_GSET_*`
(`gc/include/gc_ap_mailbox.h:58-75`), `gc/gc_ap_port.c:31-47`, `apworld/animal_crossing/gc_client.py:75` and the
client's settings UI.

### Present-detection check (hard rule)
- Field: `Mail_c.present` (`include/m_mail.h:102`, offset 0x02C; `EMPTY_NO` = none).
- Functions: `mTG_mail_check` (`m_tag_ovl.c:4345`) → `mTG_MAIL_FLAG_PRESENT`; `mMl_check_set_present_myself`
  (`m_mail.c:199`); `mMl_clear_mail` (`m_mail.c:65`) zeroes the letter, present included.
- Every existing delete site already honours it: `mTG_select_tag_decide_mail` (mailbox 6992-6999, pockets via
  `mail_next_type` 7018), the exe cleanup loops (3433-3466). The one gap I found is the card-storage A-menu branch
  (6984-6990): a *read* card letter whose `present != EMPTY_NO` gets `DEF_RMAIL`, whose Throw Away destroys the
  present. Design A closes it; Design B's exe loop (3449-3450) already covers the bulk path.
- AP relevance: AP letters with gifts set exactly this field (`pc/src/pc_ap_mail.c:39` `mail.present = present;`) —
  tools (`pc_ap_logic.c:628`), Bell bags (`:647`), fruit (`:666`), furniture/chess pieces (`:685`); loan / goal /
  beach-hint letters carry `EMPTY_NO` (`:590`, `:610`, `:890`), so the hint letter that lands in a *pocket* mail
  slot is deletable under either design, and every AP item letter is protected.

### Open questions for the user
1. Design A, B, or both? (A = per-letter row; B = "Throw All Away" on unread; I'd do both.)
2. Unconditional under `GAME_ENHANCEMENTS` (my recommendation, matches the existing indoor delete), or a
   Settings > Gameplay toggle (cost above: PC + GC + Python client)?
3. Confirmation: reuse the vanilla "Yes / Quit"? A distinct "unread" warning would need new text (the menu words are
   hardcoded English in `m_tag_ovl.c`, a sentence would mean a warning-window message id, which we cannot add).
4. Should the vanilla card-storage present hole be fixed as part of A (it is a `src/` behaviour change beyond
   "unread")?
5. Should the single-letter "Throw Away" also become available indoors (A drops that downgrade for `DEF_RMAIL`),
   or keep it outdoor-only and rely on the X-mark path indoors?

### Assumptions and deviations
- The brief said "GC already has mail can be deleted indoors (CHANGELOG 0.7.0, a GC QoL)". Per the code and
  `git log` it is the shared `GAME_ENHANCEMENTS` line that PC already had; the 0.7.0 note describes porting PC's
  improvement to GC. Reported as found.
- "House letters" read as the house mailbox (`Common_Get(now_home)->mailbox`).
- No source change, per the brief; nothing was compiled or run.

### Where I got stuck
Nothing blocking. Two claims needed a second pass before I trusted them: I first read the card-storage (CPMAIL)
mark rule as missing the present test *and* assumed the exe cleanup was the only guard; re-reading
`mTG_dump_mail_mark_exe_proc` (3441-3446) showed the present test is there, so the gap is only the single-letter
card menu. Also note some `mode != CHK || mode != OFF || mode != CLR` tests (4555, 4566) are dead-true vanilla
code, not a QoL artefact.

### Notes for later
- Read/unread = `mail->content.font` (`mMl_FONT_RECV` / `..._PLAYER_PRESENT` unread; `..._READ` read). Only
  `mTG_read_proc` (4816) flips it.
- Delete = `mMl_clear_mail` = `bzero` (present included). The single delete clears through
  `mTG_move_delete` (7969); the bulk delete through the same function from `mTG_dump_mail_mark_exe_proc` (3417).
- Mark bitfields: pockets `inv_ovl->mail_mark_bitfield2`, mailbox `mailbox_ovl->mark_bitfield`,
  card `cpmail_ovl->mark_bitfield`.
- The mail tag menu is chosen per A-press in `mTG_select_tag_decide_mail`; a per-letter word list is legitimate
  there (money does the same with `mTG_label_table[...].words`, 7035-7054).

---
_Migrated from the legacy notes repository (research/unread_mail.md; first committed 2026-11-27). Original content preserved; links and paths adapted to this records layout._
