# Fruit sources (2026-10-20, for a possible Treesanity)

Code reading only (agent sweep of src/, include/, pc/; BUGFIXES checked by hand). Question: which sources give
fruit, especially foreign (non-town) fruit, without an AP item?

## Foreign fruit picker
Every foreign source goes through `mFI_GetOtherFruit()` (`src/game/m_field_info.c:2759`). The PC build defines
`BUGFIXES` (`pc/CMakeLists.txt:46`), so each of the 4 foreign fruits is 25% (vanilla skews to the fruit after the
town fruit, and orange only comes out for peach towns).

## Sources
| Source | Fruit | How often / condition | file:line | AP changes |
|---|---|---|---|---|
| Shaking a town fruit tree | the tree's own type (palm: coconut) | 3 per fruit tree, 2 per palm | `bg_item_common.c_inc:1028-1041` | none (Catalogsanity only touches furniture trees, `:1070`) |
| Present from a tree / shot-down balloon (`ITM_PRESENT`) | foreign | 20% of presents (80% rare furniture) | `m_private.c:600-620`; tree `bg_item_common.c_inc:1039`; balloon `ac_fuusen.c:323`; opened `m_hand_ovl.c:1082`, `m_private.c:626` | only the furniture roll is a Catalogsanity source |
| Villager trade offer (chat) | foreign | trade types 7 / 11 (`l_quest_category_1`) | `ac_quest_talk_normal_init.c:179, 967-968` | `pc_ap_catalog_pick` returns early for fruit (`pc_ap_logic.c:792`) |
| Island villager trade | foreign | same | `ac_quest_talk_island.c:82, 470-471` | island closed in AP (`pc_ap_island_closed`); open offline |
| Letter contest reply | rank 6 native, rank 9 foreign | by letter score | `m_quest.c:558-569` | only furniture/clothing ranks use the LETTERS source (`:590`) |
| Mom's letters, events 3/21/22/47 | foreign | 4 of 56 one-time letters | `m_private.c:1131-1134` | none |
| Mom's December letter (event 0) | apple | yearly | `m_private.c:1063-1064` | none |
| Wisp fallback | peach / apple | only when the pick fails (AP path too, if `pc_ap_wisp_item` gives `EMPTY_NO`) | `ac_ev_ghost_talk.c_inc:293-344` | pick replaced, fallback kept |
| Island palms / beach | coconut | island | pickup `m_player_main_pickup.c_inc:101` | island closed in AP |
| Coconuts Wash Up (QoL) | coconut | town beach, `PC_AP_SHELLS_COCONUT_PERCENT` | `pc/src/pc_ap_shells.c:5-10` | AP feature |
| Tom Nook gift passwords | any, foreign included | `ITEM1_CAT_FRUIT` always passes | `m_mail_password_check.c:1031-1033`; AP filter `:1197-1201` | filter blocks catalog items only |
| Fruit Filler items | any | mailed on receipt | `pc/src/pc_ap_fruit.c`, `pc_ap_logic.c:577-592` | AP |
| Visiting another town | that town's fruit | needs a Card B GCI | `pc/src/pc_m_card.c:734, 813-826` | no AP gate found |

Not sources: Nook (fruit in `ac_shop_goods_data.c_inc:422-504` are display models; `m_shop.c:717-723` is the 2000
Bell sell price for foreign fruit), Redd's night stall (`TALK_FRUIT` is a misnamed state), mayor event trophies
(`m_soncho.c:193-218` overridden in code), Jack/Jingle (gift-box prop), lost & found (furniture/clothes), errand
rewards (`mQst_GetGoods_common`, no fruit). Fruit contest *takes* a foreign fruit (`ac_quest_talk_init.c:682-683`).

## Town creation and planting
- `decide_fruit` (`m_start_data_init.c:35-39`) overridden by `pc_ap_newgame_town_fruit` (`pc_ap_newgame.c:31-36`);
  `mAGrw_ChangeTree2FruitTree` (`m_all_grow.c:323-336`) places native trees only. No foreign tree at start
  (`m_field_make.c:1205-1207` apple trees are title demo / field tool only).
- Buried fruit -> matching sapling, coconut -> palm (`bIT_common_bury_after`, `bg_item_common.c_inc:605-617`);
  growth stays in the type's id range (`m_all_grow_ovl.c:516-560`; palms only by the ocean, `:587/618`).

## Foreign fruit without an AP item
Presents (trees, balloons), villager trades, letter rank 9, mom's letters, gift passwords, Card B town visits, island
trade (offline only). Coconuts: Coconuts Wash Up, island (offline), Wisp fallback (peach/apple, rare).

## Open decisions
1. Treesanity: gate these (swap foreign fruit for native/other items when the type's item isn't received), or allow
   them as out-of-logic luck? Presents/trades/letters/mom's letters all go through `mFI_GetOtherFruit`: one hook
   could restrict it to received fruit (native if none).
2. Passwords and Card B visits: gate fruit too?
3. Not checked: GBA / e-Reader beyond the password filter.

---
_Migrated from the legacy notes repository (research/fruit_sources.md; first committed 2026-11-19). Original content preserved; links and paths adapted to this records layout._
