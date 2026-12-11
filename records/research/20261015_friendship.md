# Villager friendship (AP locations / goal)

Research 2026-10-15 (subagent). Line numbers = main repo at **`72029db5`**. Message numbers = US ROM,
scanned with `ignore/claude/tools/msg_dump` (all 17500 messages, `SET_DEMO_ORDER_QUEST idx=5`). Not tested in game.

## TL;DR
- **AC GameCube has no villager pictures/portraits.** No picture item in `include/m_name_table*.h` or
  `apworld/animal_crossing/items.py` (only "Nook's portrait" 0x15a0, furniture; "picture book" quest item).
  Pictures arrived in Wild World (from memory, not checked). The "N villager portraits" goal needs another meaning.
- Friendship is a plain `s8` per villager per player, 0..127, no daily cap, no decay. Gains come from letters
  (+3/+6), favors (+3) and conversation answers (+1..+10, message-script driven).
- Vanilla gives almost nothing for it: >30 wear your shirt, >=80 / >80 some letter + talk lines. Checks would be
  our own thresholds.

## Storage
- `Anmmem_c.friendship` (`include/m_npc.h:183`, offset 0x30), inside `Animal_c.memories[ANIMAL_MEMORY_NUM=7]`
  (`m_npc.h:29`, `:203`). One memory per player (keyed by `PersonalID_c`), so per villager x per player.
- Created at **1** on first talk/mail (`mNpc_SetAnimalMemory_NotSetDay`, `src/game/m_npc.c:603`); cleared to 0
  with the memory (`:332`, `:352`), and the whole `Animal_c` is cleared on move-out/replacement
  (`mNpc_ClearAnimalInfo`, `:849-852`) -> a new villager in that slot starts over.
- Only writer besides clear/init: `mNpc_AddFriendship` (`m_npc.c:371-395`), clamps to [0, 127].
  Island copy to/from AGB (`src/game/m_island.c:517/527`, islander struct `include/m_island.h:145`); island is closed in AP.
- Memory eviction (`mNpc_ForceGetFreeAnimalMemoryIdx`, `m_npc.c:520-575`) only takes other-town players' slots
  (lowest friendship first); with <= 4 town players + 7 slots this town's player keeps its slot.
- No UI shows it. Debug print exists (`mNpc_PrintFriendship_fdebug`, `m_npc.c:7332-7425`).

## All changes
Code-side:
| Where | Amount |
|---|---|
| Letter delivered to villager (`mNpc_SendMailtoNpc`, `m_npc.c:1386-1407`, via `m_post_office.c:95`) | +3; -5 more if rank BAD; +3 more with any present -> **+6** good+present, +3 good, +1 bad+present, -2 bad |
| Letter rank BAD (`mNpc_CheckNormalMail_length`, `m_npc.c:1221-1239`) | < 3 dictionary hits and (< 5 chars or run-on text) |
| Favor completed (`ac_quest_talk_init.c:2106`, same place as the reward) | +3 |
| Favor offer rejected (`:1864`) | -3 |
| Favor given up / failed (`:1923-1945`) | -5 / -2 / -1 by kind |
| Favor reward not handed (`:2056`) | -1 |
| While a favor is pending: choose "chat" instead of quest talk (`:1406`, `:1728`) | +1 |
Message-side (`aQMgr_order_fluctuation_friendship`, `ac_quest_talk_normal_init.c:1924-1936`; value > 100 means
`100 - value`). ROM scan, count of messages per amount:
`+1:176 +2:85 +3:66 +4:11 +5:74 +6:3 +7:3 +8:1 +10:11`, `-1:49 -2:131 -3:72 -4:20 -5:31 -6:2 -7:3 -8:2`,
and **`-910` x3 (2903, 8256, 9625) = reset to 0** (refusing a gift / insulting answer).
Main sources (by message ranges): conversation-question answers (most ranges 5000-10600), trades
(6206-6266, 2799-2914), favor thank-yous (3473-3490: +1..+5), "pushy" over-talk replies (2643-2675: -2 each),
favor give-up replies (696-722, 1106-1114). Which range is which talk type: partly guessed from text.
Hitting with the net: no direct `mNpc_AddFriendship`; the angry replies may carry the -7/-5 (e.g. 10122
"You're gonna start losing friends") - guess, mapping not traced.

- **Daily cap: none.** Only the "impatient" counter (`m_npc.c:4900-5065`): talk_num counts talks less than
  1000 frames (~17 s) apart; at 9-12 the villager is annoyed (-2 messages), RAM only, reset per load.
- **Decay: none.** Grep of every `friendship` write (above) has no time-based path. Not talking for months only
  changes the greeting (`ac_quest_talk_greeting.c:122-172`).

## Vanilla thresholds
| Use | Condition | Code |
|---|---|---|
| Villager wears the shirt you mailed | > 30 | `mNpc_SetPresentCloth`, `m_npc.c:1316` |
| "Best friend" (Valentine's/White Day letter type, best-friend gossip lines) | highest memory and >= 80 | `mNpc_GetAnimalMemoryBestFriend`, `m_npc.c:749`; `:1766` |
| Gossip about other players' letters | >= 80 / < 40 | `ac_quest_talk_normal_init.c:673`, `:712` |
| Extra memory talk line | > 80 | `ac_quest_talk_normal_init.c:1226` |
| Birthday card / party villager | player is the villager's top memory (any value) | `mNpc_CheckFriendship`, `m_npc.c:1885`; `ac_npc_p_sel2_talk.c_inc:399-464` |
| Villager runs to you / avoids you | friendship + fortune > 128 / < 0 (only with Popular/Unpopular fortune, `ac_npc_move.c_inc:308-325`, `:507-524`) | max 127, so needs the fortune |
| Move-out pick | **not friendship**: memory count, then letters (`mNpc_GetGoodbyAnimalIdx`, `m_npc.c:3383`) | |
| Town growth | memory exists for every villager (talked once), not friendship (`m_npc.c:4241-4244`) | |
- Free gifts in normal talk ("ki" = happy-mood messages, `ac_quest_talk_normal_init.c:1150-1180`) are mood-based,
  reply-letter presents are a 50% roll (`m_npc.c:1534`), favor rewards ungated: no friendship gate on items.
- So nothing like a deterministic "picture at threshold". Any reward has to be ours.

## Speed (estimates)
From 1 to 80 per villager:
- Letters only: ~14 good letters with a present (any item, e.g. fruit) = ~15-20 min of writing, bounded by
  stationery (Nook sells it; not in Catalogsanity pools, so presumably always for sale - guess).
- Favors only: ~27 favors, ~2-5 min each -> 1-2 h; with More Favors QoL a favor is offered nearly every talk.
- Conversation: unknown frequency of question topics; +1..+5 per right answer (guess: a few points per day per villager).
- Mixed normal play (guess): weeks of vanilla play; a focused player ~30-60 min per villager.
- 127 is about 1.6x the effort of 80.
Letter spam makes high thresholds cheap; favor/chat-only would be slow. Thresholds: 30 (shirt), 80 (best friend)
fit vanilla meaning.

## Port interactions
- **Normalized time travel**: shifts only `last_speak_time` (`pc/src/pc_ap_timesanity.c:186-215`), never friendship. Nothing to fix.
- **Villagers Don't Leave** (`m_npc.c:4517-4521`, `:3310`): a player toggle in `ap_settings.ini`, so logic can't
  assume it. Without it a full town loses one villager per load after 10+ days ([`villagers.md`](20261008_villagers.md) Q7), wiping that slot's friendship.
- **Blacklist / starting pool** (`pc/src/pc_ap_villagers.c`): which villagers appear is random at runtime
  (pool only seeds starters); move-ins come from all allowed. Per-species checks can't be known at generation.
- **Town size**: starts at 6 (vanilla, guess for exact start count), +1 per day max with 40-100% chance by town
  rank, only after talking to every villager (`m_npc.c:4209-4250`, `mNpc_Grow` `:4439`). 15 takes 9+ in-game days.
  Under Timesanity days advance only by date changes (each = one day).
- **Favorsanity**: favors give +3 each, same hook point as Favorsanity (`ac_quest_talk_init.c:2106`). Synergy, no conflict.
- **More favors QoL**: more offers -> more +3 (and rejecting one costs -3).
- **Catalogsanity**: shirts sent as presents are unaffected; reply presents go through the Letters catalog source (`m_npc.c:1534-1541`).
- Single player per town in AP (continue screen loads first player): use `Common_Get(now_private)->player_ID` memory.

## Which villagers are checks per
1. **Per slot (0-14)**: deterministic count but the slot's villager can change (move-out resets to 1); 15 slots
   only fill late. Names in the tracker would be wrong.
2. **Per species (236)**: unknowable at gen time; at most 15 in town. Bad.
3. **Count-based** "k villagers at >= T": robust, matches "N portraits" goal shape. Evaluate on the current
   `Save_Get(animals)` with this player's memory; once sent stays sent on the server, so a move-out can't undo.
   Logic: k <= 6 early, k up to 15 needs town growth (time).

## Proposed shapes
A. **Friendship Tiers (count-based)**: locations "Friends: k at 30", "k at 80" (k = 1..N, N option, default ~8),
   maybe a third tier 127. Checker runs on load / after each talk-end + mail receipt (cheap scan of 15 x 7).
   Goal "N Best Friends" = N villagers >= 80 (replaces the portraits idea). Needs a pause/tracker line
   ("Friends 30: 4/15, 80: 1/15") because the stat is hidden.
B. **Per-slot first-meeting + best friend**: "Villager k: met" / "Villager k: best friend" for slot counts.
   Simpler in-game but slot semantics confusing; reduces to A in practice.
C. **Gift-based (no hidden stat)**: checks for "villager wears your shirt" (k villagers wearing gifted shirt,
   `animal->present_cloth` + `wearing_present_cloth`) and "best friend" letters. Visible in game but rarer/slower
   and holiday-bound; not recommended alone.
Optional QoL: friendship multiplier in `mNpc_AddFriendship` (only positive amounts), no-reset for the -910 replies.

## Open decisions
1. Goal meaning without pictures: "N villagers >= 80" ok, or drop the portrait goal?
2. Thresholds: 30/80 (vanilla meaning) or also 127? Count N default (<= 6 keeps sphere 1 reachable without growth).
3. Count current villagers only (simple; move-out lowers it but sent checks stay) vs. our own "ever befriended" bitset in the save.
4. Letter spam: accept (cheap, user-friendly) or cap letter gain per villager per day?
5. Show friendship in game (pause page / tracker)? Strongly suggested since it's hidden.
6. Make Villagers Don't Leave forced on with friendship checks, or leave as toggle (A tolerates move-outs)?
7. Logic gates: none for tier 30 (talk/letters); higher k needs days for growth - model as needing Timesanity months/slots or nothing?

---
_Migrated from the legacy notes repository (research/friendship.md; first committed 2026-11-19). Original content preserved; links and paths adapted to this records layout._
