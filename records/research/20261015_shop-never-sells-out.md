# QoL "shop never sells out" (2026-10-15, code only)

Idea (user, 2026-10-07, [`archive/v3_plan.md`](../reports/20261014_v3-museumsanity-expansion.md)): bought items stay in Nook's stock. Read in code, nothing tested.
Line numbers: main repo at `72029db5`.

## How a purchase removes stock

- Purchase flow (`ac_npc_shop_common.c`, shared by all four Nook masters and the twins, included from
  `ac_npc_{shop,conv,super,depart}_master_move.c_inc` / `ac_npc_mamedanuki_move.c_inc`): `aNSC_sell_answer0`
  (`:2434`) puts the item in the pocket (`:2465`; paint goes to the house instead, `:2454`); then
  `aNSC_sell_item_init` (`:3104`) calls the shop design clip `reportGoodsSale_proc(ut_x, ut_z)` (`:3107`).
  Return value ignored. ("sell" = Nook sells to you; your selling to Nook is the "buy" side.)
- `aSD_ReportGoodsSales` (`ac_shop_design.c:360`) is the single place stock goes away:
  1. `mSP_PlusSales(price)` (`:368`): `sales_sum` for store upgrades.
  2. per type: removes the shown thing: furniture actor `ftrId2extinguishFtr_proc` (`:391`), mannequin goes naked
     (`:383`, FG -> `RSV_NO`), umbrella actor deleted (`:414`).
  3. picks a sold code `RSV_SHOP_SOLD_*` (`m_name_table.h:3949-3959`, 0xFE0E-0xFE18; rare furniture gets
     `RSV_SHOP_SOLD_RARE`, `:392`).
  4. `mSP_ShopSaleReport(item, goods_list, max, rsv)` (`m_shop.c:590`): replaces the **first goods-list entry equal
     to the item** with the sold code; else, if it is `Save shop.rare_item`, that field. Grab bags and Halloween
     candy instead decrement `flowers_candy_grab_bag_count` (`:593-601`).
  5. `mFI_UtNumtoFGSet_common(rsv, ux, uz)` (`:444`): the shelf tile shows the sold sign now.
- **Stationery never sells out in vanilla**: paper returns early (`:427`) before step 4/5, so the tile keeps the
  item. Precedent for the hook below. Diaries do sell out (`SOLD_PAPER`, `:431`).

## Where sold-out state lives

- Save: `Shop_c.items[mSP_GOODS_COUNT=39]` (`m_shop.h:197`, `:17`), `rare_item` (`:198`),
  `flowers_candy_grab_bag_count` (`:200`); bargain-day stock in `event_save_data.special.event.bargin.items`
  (`ac_shop_design.c:217`). A sold entry stays in the list as its `RSV_SHOP_SOLD_*` code (non-zero, so still counted
  by `mSP_CountElementInGoodsList`, `m_shop.c:927`).
- Scene load: `Shop_Design_Actor_ct` (`ac_shop_design.c:246`) lays the list onto the FG reserve points
  (`aSD_MakeGoodsFg` `:169`); sold codes map back to their reserve point (`aSD_ItemName2ReservePointName` `:25`), so
  the sign stands where the item was. Leftover plant points become `RSV_SHOP_SOLD_PLANT` (`:145-158`).
- **Per slot, not per item**: one list entry per shelf item; a sale marks the first entry with that id. Only plants
  repeat an id (several saplings / flower bags, `mSP_SelectPlant` `m_shop.c:1018`); identical items, so no visible
  difference. Other categories are rolled without duplicates (guess: `mSP_GoodsExistAlready` `:206` / the picker's
  exclude list; not traced for every category).
- Display: `ac_shop_goods_data.c_inc:161-173`: 0xFE0E and 0xFE10-0xFE18 draw the "sold out" sign model
  (`obj_soldoutT_*`); cloth (0xFE0F) has no sign, the mannequin is shown naked (`ac_shop_manekin.c:150/184`).
  `aSD_UnitNum2ItemNo` (`:314`) returns `RSV_NO` for sold codes, so Nook won't offer them.

## Restock

`mSP_ExchangeLineUp_InGame` (`m_shop.c:1301`): new list whenever the date differs from `exchange_time`
(`mSP_CheckExchangeDay2` `:1107`, true when *not* equal; any date change, also backwards). Called on game start /
scene changes (`m_start_data_init.c:431-528`), store renewal (`ac_shop_level.c:239/368`), new town
(`pc_ap_newgame.c:122`). With Timesanity (frozen clock) restock only on a date change, so the QoL matters more there.

## Interactions with our port

| Feature | Effect of "never sells out" |
|---|---|
| Catalogsanity picker (`m_shop.c:529`, `pc_ap_catalog_pick` `pc_ap_logic.c:627`) | none on rolls (stock is rolled once per day). Buying the same pool item again registers nothing new: no extra checks. |
| Catalog goal / Store Upgrades catalog mode | counts registrations: unchanged. |
| Store Upgrades sales mode (`mSP_PlusSales` hook `m_shop.c:1317`) | hook goes after `mSP_PlusSales`, so sales still count. Farming sales by buy + resell at 1/4 (`SELL_BUY_RATIO` `ac_npc_shop_common.h:19`) costs 75% of the sales either way and was already possible with stationery: no new exploit. |
| Tools in pool (`pc_ap_shop_tools`, `m_shop.c:965`) | only received tools are stocked; buying a 2nd shovel/axe is harmless (spare axe even helps vs axe wear). |
| Rare slot (`rare_item`) | stays; same hook covers it (rare branch is inside the skipped code). |
| December swap (`mSP_SetSeasonFTR` `m_shop.c:162`) | trees/New Year items are normal list entries: infinite too. Harmless. |
| Grab bags (Jan sale) / Halloween candy | counter-based (`m_shop.c:593`). Grab bags are a Catalog Source (`m_tag_ovl.c:5168`): infinite bags = unlimited new pool-item rolls (still costs Bells). Suggest keeping them vanilla. |
| Bargain day (`mSP_TANUKI_SHOP_STATUS_EVENT`, list = `bargin.items`) | same function, so covered unless excluded. |
| Short Shop Talk | unaffected. |
| Crazy Redd | separate actor/clip: `aBD_ReportFtrSales` (`ac_broker_design.c:100`), `broker.items`. Not touched by the hook; suggest leaving vanilla (one-off art; painting checks later). |
| Able Sisters / Gracie / others | no item sales in the GC version ([`research/catalog.md`](20261012_catalog.md)). |
| Leaflet (rare furniture flyer, `mSP_SetShopRareFurnitureChirashi` `m_shop.c:1175`) | written at restock from the list; unaffected. |
| Selling items to Nook | never adds to his stock (sell path `:2344/2701` only empties the pocket slot): unaffected. |
| Gifted items / mail orders | catalog orders and presents never touch `Shop_c.items`: unaffected. |

## Proposed shape

One decomp hook, in `aSD_ReportGoodsSales` right after `mSP_PlusSales(price)` (`ac_shop_design.c:368`):

```c
#ifdef TARGET_PC
        // QoL: bought items stay on the shelf (like stationery); grab bags keep their counter
        if (pc_ap_qol_shop_never_sells_out() && item != ITM_HUKUBUKURO_BAG) {
            return TRUE;
        }
#endif
```

Skips steps 2-5 above: furniture/umbrella/mannequin stay, list and FG untouched, save unchanged. Covers Nook (all
4 tiers), the twins (DEPART_2 uses the same design actor, `:281`), rare slot, bargain day. Port side: one accessor
`pc_ap_qol_shop_never_sells_out()` (`pc_ap_qol.h`), option + `offline_example.json` entry; no logic impact.

Edge cases:
- **Try-on then buy (clothes)**: trying on makes the mannequin naked; cancel paths re-dress it
  (`ac_npc_shop_common.c:3091`). After a buy the vanilla code calls `change2naked` anyway, so the mannequin may stay
  naked until the room reloads (FG still holds the cloth, so it's still buyable). Guess, check in game; fix would be
  `naked2cloth_proc(ux, uz)` inside the hook for cloth.
- Diaries become infinite too (harmless).
- Halloween candy: `item != ITM_FOOD_CANDY` too if candy should stay limited (Ant logic needs candy only once).
- Old saves: items already sold today stay sold until the next restock (state is in the save).

## Open decisions

1. Where the toggle lives: Settings > AP QoL (slot_data seeds `ap_settings.ini`) or port Settings > Gameplay (no
   logic impact, works without AP). Default on/off?
2. Grab bags (Catalog Source): keep vanilla (suggested) or infinite?
3. Halloween candy and bargain-day items: infinite or vanilla?
4. Redd: leave vanilla (suggested)?
5. Clothes try-on mannequin: accept a naked mannequin until reload, or re-dress in the hook?

## Follow-up 2026-10-16: clothes try-on mannequin (decisions: grab bags limited, candy infinite, fix the mannequin)

Code reading, not run. The naked mannequin after a try-on + buy is real, and the fix is one call.
- Try-on (`ac_npc_shop_common.c:2543`): `change2naked_manekin_proc(ut_x, ut_z)`, the player wears the item
  (`change_cloth = sell_item`, `:2551-2552`). After the yes/no, `CHG_CLOTH_START_WAIT` puts the player's own shirt
  back (`:2428`, `:2593`).
- `aNSC_sell_answer0_init` (`:3089-3095`) re-dresses the mannequin (`naked2cloth_proc`) only when the sale fails
  (no money, pockets full) or was declined. A successful buy leaves it naked: vanilla relies on the sale marking it
  sold anyway (`aSD_ReportGoodsSales` cloth branch, `ac_shop_design.c:381-385`: `change2naked` again, FG -> `RSV_NO`).
- With the hook's early return the FG still holds the cloth (buyable), but the mannequin stays naked until the
  scene reloads (`aSM_ManekinCt` sets `naked` only for `RSV_SHOP_SOLD_CLOTH`, `ac_shop_manekin.c:183`).
- `aSM_Naked2Cloth` (`ac_shop_manekin.c:381`) only sets `naked = FALSE` on the mannequin at (ux, uz); its `item`
  (texture) is unchanged from construction. Idempotent, so calling it also after a buy without a try-on is harmless.
- Fix: in the hook, for clothes, `CLIP(shop_manekin_clip)->naked2cloth_proc(ux, uz)` (clip NULL-checked) before
  returning. Nothing after `aNSC_sell_item_init` (`:3104`) touches the mannequin again.

---
_Migrated from the legacy notes repository (research/shop_never_sells_out.md; first committed 2026-11-19). Original content preserved; links and paths adapted to this records layout._
