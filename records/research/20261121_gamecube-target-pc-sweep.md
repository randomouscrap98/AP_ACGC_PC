# GC: TARGET_PC-only gameplay blocks

Sweep 2026-11-21 (after the GC favor bug: strict quest expiry was `TARGET_PC` only). Every `#if ... TARGET_PC` in
`src/game`, top-level `src/*.c`, `src/actor`, `src/furniture`, `src/bg_item`, `src/effect`, `src/system`
(~490 lines; ~445 plumbing: assets, dt, byte swaps, renderer, PC-only features). `src/data` / `src/static` not swept
(data swaps; jaudio done separately, see [port bugs](../../docs/port_bugs.md)). GC defines `AP_HOOKS` + `GAME_ENHANCEMENTS`,
not `BUGFIXES` (configure.py:355).

## Done 2026-11-21
- `src/game/m_quest.c:179` strict quest expiry -> `TARGET_PC || AP_HOOKS` (Timesanity frozen clock: favors expired on accept).
- `src/game/m_tag_ovl.c` drag marking (hold X) -> `GAME_ENHANCEMENTS`.

## Needed on GC AP: done 2026-11-21 (`TARGET_PC || AP_HOOKS`)
- `src/bg_item/bg_item_common.c_inc:3462`: `bIT_pc_tree_ap_draw` + `bIT_pc_bee_hint_draw` never called on GC:
  Treesanity trees draw bare with no AP items; no beehive hint.
- `src/bg_item/bg_item_common.c_inc:3127`: `bIT_pc_item_hints` (hidden item hint sparkles).
- `src/actor/ac_shop_goods.c:512`: `aSG_pc_catalog_hints` (Catalogsanity sparkles on Nook goods).
- `src/actor/ac_ins_mino.c:317`, `ac_ins_kera.c:321`, `ac_ins_dango.c:298`: hidden bug hints.
- `src/actor/ac_shop_design.c:118, 351, 399`: fruit in the sapling shop slot (m_shop.c already sells it on GC; the shelf shows nothing).
- `src/actor/npc/ac_npc_shop_common.c:1708, 1802`: house order medium -> basement (progressive house logic assumes it).
- `src/actor/ac_shop_level.c:352`: Nook renovation under Timesanity (frozen clock <= 9:00 cancels it every frame).
- `src/game/m_shop.c:1290`: "new store" leaflet uses mSP_GetShopLevel (AP real level can be one ahead).

## BUGFIXES: on for GC 2026-11-21
`configure.py`: `-d BUGFIXES` in cflags_foresta and cflags_static (jaudio game64, Famicom ks_nes_draw), non_matching
only. Review (agent): no saved struct changes layout; `ac_set_manager.h` insect keep +0x18 (foresta only, not saved);
only blocker was a mixed declaration in `m_field_info.c` `mFI_GetOtherFruit` (fixed; that BUGFIXES branch is also the
only home of the Treesanity other-fruit hook, so GC lacked it). Bugs inside BUGFIXES branches (PC had them too; fixed 2026-11-21, both builds): `m_collision_bg_column.c_inc:118` clears 1 of 3 decal circles (sizeof element, not array);
`ac_ev_santa_move.c_inc:217` compares block_x with bz; `m_mail_check_ovl.c` `str_x_table` has no 0x7F terminator.
To look at on GC: NES sprite CHR LUT width 8 -> 5 (`ks_nes_draw.cpp:681, 923`), fill-rect clear dropped
(`m_rcp.c:381`), fog on BG lists (`m_play.c:636`); `mEv_check_status_edge` `|` -> `&` (`m_event.c:2257`).

Original notes (53 files use it):
Includes insect spawn list overflow (`include/ac_set_manager.h:16`, July->August 8-16h overflows into
now_month/now_term/gyoei_keep: critter AP), sapling bottom-row neighbour (`m_all_grow_ovl.c:290`), fish / tree-bug
fixes (`m_player_common.c_inc:4845, 6320`), m_trademark title NPC list, lb_reki harvest moon dates (bundled with the
PC 2100 table), fog / clear colour (`m_play.c:636, 827`, `m_rcp.c:381`). Option: `-d BUGFIXES` on GC after reviewing
the 53 files (memory / struct layout too).

## Crash guards: done 2026-11-21 (`TARGET_PC || BUGFIXES`)
igloo, post girl buffers, butterfly orbit, NPC looks clamp, npc schedule, m_time year 0.

## Was optional / cheap
- Vanilla-bug guards under TARGET_PC: igloo candle NULL tex (`ac_kamakura_indoor.c:33, 41`; GC draws a garbage
  frame), post girl stack buffers (`ac_npc_post_girl.c_inc:16, 361`), butterfly orbit trap (`ac_ins_chou.c:205`,
  likely dt-only), NPC looks clamp (`ac_npc_think_wander.c_inc:129`, `m_npc_schedule.c:114/136`), `m_time.c:280` year 0 guard.
- QoL needing a GC unit: map divination (`m_map_ovl.c`, pc_map_divination.c), plant vision (pc_planting.c).

## PC-only, fine
lbRTC_IsEqualDate (LE), rain splash (dt), furniture push epsilon, boat block sync (borderless acres), Kapp'n GBA
skip, m_trademark first flag.

---
_Migrated from the legacy notes repository (research/gamecube_target_pc_sweep.md; first committed 2026-11-21). Original content preserved; links and paths adapted to this records layout._
