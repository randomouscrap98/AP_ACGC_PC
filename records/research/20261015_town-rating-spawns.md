# Town rating and bug/fish spawns, 2026-10-15

User question: giant catfish hard to get with normalized odds; does size or town rating matter.

- Fish pick (`aSOG_gyoei_get_idx(_sub)`, `ac_set_ovl_gyoei.c`): one weighted draw per acre entry from the month +
  time list; size plays no part. Each weight is scaled by `env_rate_table[field rank]` = 0.5 / 0.75 / 0.875 /
  1.0 (ranks 3-6); the leftover weight = no fish. A fish that can't live in the acre (`aSOG_gyoei_place_check`:
  waterfall, POOL = river lake, river mouth) is struck and the draw repeats.
- Bugs: same table (`ac_set_ovl_insect.c:1680`, `aSOI_ins_get_idx`), not applied on candy/trash spawns.
- Giant catfish: rows `GIANT_CATFISH, POOL` in r_m6..r_m8 t0/t2 lists = June-August, all hours except 9am-4pm
  (time_no 2 uses the t1 list), lake acre only. Every town has the lake: `mRF_SetPoolBlock` is in the perfect-bit
  loop of town gen (`m_random_field_ovl.c:1860`).
- Field rank (`m_field_assessment.c`): per acre (30), trash = 0, >= 3 weeds (weeds - flowers) = 0, else by
  trees: <= 8 none, 9-11 good, 12-14 perfect, 15-17 good, more none. Score `l_good_block_num` = perfect + good/2;
  rank by `l_block_max_by_rank` {0,2,4,7,12,16,255} (score 0 = rank 0, 1-2 = 1, 3-4 = 2, 5-7 = 3, ...). Too much
  trash (dust_flag) = score 0. Cached; recomputed at the daily grow, data init, an event (`mFAs_SetFieldRank`).
- Rank also used for: villager growth chance (`mNpc_CheckGrowFieldRank`), balloons (`m_fuusen.c`), an event.
- Shown since 2026-10-15: Bugs/Fish pause pages bottom corners (`pc_ap_critter_menu_rating`, `l_good_block_num`
  un-static'd).

---
_Migrated from the legacy notes repository (research/town_rating_spawns.md; first committed 2026-11-19). Original content preserved; links and paths adapted to this records layout._
