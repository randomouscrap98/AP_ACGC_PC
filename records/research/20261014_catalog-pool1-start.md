# Catalogsanity: is pool 1 completable with nothing received?

Researched 2026-10-14 (decomp + client read, not run). Answer: yes, given a Day/Evening/Night slot (or Shops
Always Open), which the apworld rule already needs. Weak spot: a December start (furniture). Note: the
"start with 0" question was misread here; the user wants 0 pools open at start (catalog_zero_start.md).

- Open pools = 1 + count(Progressive Catalog Pool) (pc_ap_catalogsanity.c:42-47), capped (pc_ap_logic.c:448-452);
  checks use pool < open: pool index 0 open with nothing. Matches world.py:402-410 (pool k needs k).
- Pool categories: furniture, clothes, carpet, wallpaper from the A/B/C lists only (catalog_data.py; generator
  pc/tools/ap/gen_catalog_data.py:52-57). Cranny (level 0) stocks one of each per day
  (l_zakka_goods, m_shop.c:803-815). Progressive store mode: level = count(Progressive Nook Store) = 0 -> Cranny
  (pc_ap_store.c:16-17); every category sold at every level.
- Picker (pc_ap_catalog_pick, pc_ap_logic.c:541-566, hook m_shop.c:531): per slot, New Item Chance (min 5,
  options.py:680) of an unregistered open-pool item of that category, from all of A+B+C, pool clothes ignore season.
  Candidate buffer 400 >= 310 furniture.
- Restock: on load when the date differs from the last exchange (m_shop.c:1301-1311, 1107-1114). Date & Time:
  free day/year stepping inside owned months (pc_ap_timesanity.c:265-290), each date change = reload.
- December: mSP_SetSeasonFTR (m_shop.c:150-175) runs after the picker and overwrites the first 1-2 furniture slots
  (Dec 1-24 trees, Dec 26-31 New Year items, from ftr_listTrain, never pool items). Cranny has 1 furniture slot:
  with only December owned, Nook gives pool furniture only on Dec 25 (alternate 24/25 or step years). Furniture is
  ~half of each pool (310 of 611 eligible). Other sources help if on. Not modelled in the apworld.
- Last day of each month: raffle day, no stock rolled (m_shop.c:1066, 2029-2037).
- Cranny hours 9-22 (m_shop.c:1777/1790): closed all of Morning, Night only 21:00-21:59.
- Other sources: Grab Bags = Black Friday only (November); Wisp = night (inferred); Presents incl. balloons
  (slingshot, inferred). Nook alone covers all four categories (options.py:704-705).

---
_Migrated from the legacy notes repository (research/catalog_pool1_start.md; first committed 2026-11-19). Original content preserved; links and paths adapted to this records layout._
