# Villagers: move-outs and favors

Split out of the old `apworld.md` (2026-10-08). **Line numbers** (`file.c:123`) refer to the main repo at
commit **`9920d6f`** unless a section says otherwise; re-check against current code before relying on them.
Reference AP source: `ignore/Archipelago` (tag 0.6.7).

## Q7: Can we stop villagers moving out (QoL)?

Yes, one hook. Subagent research, core path spot-checked (not tested in game).

- **The only live move-out path on PC** is `mNpc_ForceRemove` (`src/game/m_npc.c:4471`), called
  once per game start (`m_start_data_init.c:554`). It fires when the town is full (15) and
  >= 10 days (`mNpc_MINIMUM_DAYS_BEFORE_FORCE_REMOVAL`, `include/m_npc.h:33`) lie between now and
  `force_remove_date`, in **either direction** (absolute difference, `m_npc.c:4485`). It removes the villager
  with the fewest memories/letters (`mNpc_GetGoodbyAnimalIdx`), destroys the house and sends a goodbye letter.
  The date is renewed on every move-in or removal (`mNpc_RenewRemoveHistory`, `m_npc.c:3168`).
  So a full town loses one villager per load once 10+ days have passed since the last arrival.
- **Travel move-outs are already dead on PC**: `mNpc_GetRemoveAnimal(in_animal, TRUE)` only runs from
  `m_card.c`, which isn't built (`pc/CMakeLists.txt:247`); `pc_m_card.c` zeroes `remove_animal`.
  Same for `mNpc_SetReturnAnimal` (villager going back to its old town).
- **"I'm thinking of moving" talk** is only dialogue: `remove_animal_idx` marks a candidate
  (`mNpc_SetRemoveAnimalNo`, `m_npc.c:3279`, picked on every load when > 5 villagers); asking
  them to stay just picks someone else. Remove exp/time counters (`m_npc.c:252-277`) are unused leftovers.

**Hook:** return early from `mNpc_ForceRemove` when the option is on (`#ifdef TARGET_PC` guard
calling a `pc_ap_qol_*` check). No save changes; growth already stops at 15. Optional cosmetic:
keep `remove_animal_idx` at 0xFF so nobody says they're moving (readers all handle 0xFF).
Slot_data must be available before `mSDI_StartInitAfter`, like the other QoL options.

**Link to Idea 1:** month jumps of 10+ days (forward or back) trigger this, so a player-set
calendar would evict a villager on nearly every month change without this option.

## Q9: Villager quests (favors): kinds, gates, hooks

Subagent research; offer gates (`aQMgr_actor_check_occur`, `ac_quest_talk_init.c:395`), the 75% roll and the
reward hook spot-checked. Not tested. Files: `include/m_quest.h`, `src/game/m_quest.c`,
`src/actor/ac_quest_manager.c` (set-data tables `:39-332`, includes `ac_quest_contest.c_inc` /
`ac_quest_errand.c_inc`), `src/actor/ac_quest_talk_init.c` (offer, reward, completion).

3 types (`m_quest.h:40`): delivery, errand, contest. 26 enum kinds = 4 delivery + 3 errand (request/continue/final,
one chain) + 7 contest + 12 part-time-job (`mQst_ERRAND_FIRSTJOB_*`, Nook's script, not random favors).
**About 10 kinds work in a single town** (foreign/remove deliveries need another town).

Reward % = ftr / stationery / cloth / carpet / wallpaper / bells / worn shirt.

| Kind | Player does | Reward | Gates | Limit |
|---|---|---|---|---|
| Delivery NORMAL | take A's handmade shirt to B | 40 ftr / 30 bells (200) / 30 B's worn shirt | 2+ villagers (B in another acre, `m_npc.c:975`), free pocket | 2 days |
| Delivery LOST | "B forgot this, take it back" (10-item list, `ac_quest_talk_init.c:59`) | 40 ftr / 40 cloth / 10 carpet / 10 wallpaper | same | 2 days |
| Delivery FOREIGN | take item to a villager in another town | 40 ftr / 10 / 10 / 40 bells (1000) | `stored_anm_id` (foreigner saved to memory card) | unreachable single-town (guess) |
| Delivery REMOVE | return item to a villager who moved away | 20 ftr / 20 / 20 / 40 bells | `last_removed_animal_id`, their new town | unreachable single-town (guess) |
| Errand chain | "I lent X to B" -> B: "lent it to C" ... (up to ~3 hops, 50/50 per hop) -> return to A | by chain length: 2 villagers 25/25/25/25 bells(500); 3: 50 ftr/25 cloth/25 bells(750); 4+: 65 ftr/5/5/25 bells(1000) (`:1077`) | more villagers = longer chains; max 5 errands at once | 2 days per leg |
| Contest FRUIT | bring a specific non-native fruit | 30 carpet / 30 wallpaper / 40 bells (500) | foreign fruit (`mFI_GetOtherFruit`) | 1 day |
| Contest SOCCER | kick a ball into the villager | 40 ftr / 30 / 30 | a ball in town (`ac_ball.c:333`) | 1 day |
| Contest SNOWMAN | build a snowman in their acre | 60 ftr / 20 / 20 | **Dec 25 - Feb 17, 8:00-16:59**; snow | 1 day |
| Contest FLOWER | plant 4 more flowers in their acre | 60 ftr / 20 / 20 | **Feb 25 - Aug 31**; acre has >= 4 free tiles, <= 20 flowers; seeds/flowers | 3 days |
| Contest FISH | give any fish | 80 ftr / 10 / 10 | **rod** (+ fish season/time) | 3 days |
| Contest INSECT | give any bug | 80 ftr / 10 / 10 | **net**; **Mar 1 - Nov 28** | 3 days |
| Contest LETTER | mail them a letter; they reply with a present | by letter rank (`mQst_GetPresent`, `m_quest.c:515`): length + well-written + attached present; best ranks give rare cloth/furniture/carpet/wallpaper or foreign fruit | resident player, stationery, post office, mailbox space | 2 days |

**Offering** (`aQMgr_actor_decide_quest`, `:482`): a previously rejected quest is re-offered; else 75% roll,
type uniform over the 3, kind uniform within the type (one contest kind ~3.6% per offer). Each contest kind can
be active for one villager town-wide (`mQst_GetOccuredContestIdx`); 1 contest per villager. After a failed roll a
per-personality cooldown (`l_npc_temper`, `m_npc.c:4874`) ticks down per acre change; reset at game start.
No per-day limit; caps: 15 deliveries (one per pocket slot), 5 errands, 35 registered. Finished contests block
their kind for 3 more days. Friendship: complete +3, reject -3, expired -1..-5. Island villagers give no quests.
Part-time job allows only delivery NORMAL/LOST + errand.

**Not gated by:** friendship, personality (text/cooldown only), house size, Nook's store level.

**Rewards** (`aQMgr_actor_set_reward`, `:1112`): roll over the % table; items from
`mSP_SelectRandomItem_New(cat, ABC list)` (rare 5% + feng shui/luck, not store level), furniture 10% chance of
the villager's own house furniture; bells scaled by feng shui/fortune. Nothing unique or one-time.

**Hooks:**
- One reward hook for all deliveries, errand final and 6 contests: `aQMgr_actor_talk_fin_quest_reward`
  (`ac_quest_talk_init.c:2018`), inside `if (aQMgr_actor_hand_reward(...))`; type/kind in `regist->quest_info`.
  Deferred reward (full pockets): `aQMgr_actor_talk_after_reward` (`:2079`).
- Letter contest: `mQst_SendRemail` (`m_quest.c:618`) / `aQMgr_actor_talk_finish_letter` (`:2168`).
- Not `aQMgr_talk_quest_clear_quest` (`:1172`): also runs on give-up/expiry.
- No completion counter in the save; checks need our own save field.

**Also exists, not formal quests:** normal-talk trades (~17 offers: buy/swap your furniture, buy your fish/bug,
sell you an item, `ac_quest_talk_normal_init.c:1735/1865`), free gifts from happy villagers, island trades
(`ac_quest_talk_island.c:759`). Script-driven, no clean completion function.

**AP angle (findings only):** quests are repeatable and random, so checks would be counts ("complete N
quests") or per kind ("first fish contest"). Natural gates: rod (fish), net (insect), months (snowman, flower,
insect), villager count (deliveries/errands), foreign fruit (fruit contest), stationery (letter).

### Favorsanity: batches unlocked by tools (user direction)

- No excluded favor locations; count is a player option with a low default (+ a warning for high values).
- Locations split into batches: batch 1 has no rule; later batches need a tool (e.g. rod, net) as their
  access rule. In game: favor k sends "Favor k" only while k <= the unlocked capacity (sum of unlocked batch
  sizes, from slot_data + received items); favors past that just give the vanilla reward and don't count.
  Received a tool later -> the next favors fill the new batch; earlier excess favors don't count retroactively.
- Open: does any favor fill a tool batch, or only the kinds that need that tool? Any kind is simpler and
  logic-correct (the tool only raises the cap). Tool-kind-only means e.g. the fish contest, ~3.6% per offer roll.
- Optional QoL: don't offer contest kinds whose tool you don't have (`aQMgr_actor_check_occur`,
  `ac_quest_talk_init.c:395`). Free kinds from the start: deliveries, errands, fruit, ball, letter
  (+ snowman/flower in their months).

---
_Migrated from the legacy notes repository (research/villagers.md; first committed 2026-11-19). Original content preserved; links and paths adapted to this records layout._
