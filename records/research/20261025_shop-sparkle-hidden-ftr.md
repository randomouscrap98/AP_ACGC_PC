# Shop sparkles hidden by tall furniture (2026-10-25)

Problem: the Hidden Item Hints sparkle over Catalogsanity goods in Nook's (`aSG_pc_catalog_hints`,
`src/actor/ac_shop_goods.c`) never showed over the totem poles (eagle pole). Each sparkle is one `HEM_KIRA`
particle (`eMHK_*`, `src/effect/ef_make_hem.c`: one 16x16 billboard, scale pulse, drifts down 0.2-0.3/frame,
depth-tested), spawned once per `PC_AP_QOL_SPARKLE_PERIOD` per good at 55-70 above the floor, x/z = covered
units' box + `RANDOM2_F(15)` (= +-7.5; `fqrand2` is -0.5..0.5).

## Scan (one-off, reverted)
Temporary code, env var right after `pc_assets_init` (vertex arrays are loaded from the ROM there, native order):
walk every `furniture_quality[]` profile's opaque0/1 + translucent0/1 display lists (G_DL / G_VTX, pointers
direct or `pc_gbi_unpack_runtime_ptr`/in the exe image), vertices x `profile->scale` (0.01). 715 profiles draw
through a keyframe skeleton from the vtable ct/dw: got the skeleton by hooking `cKF_SkeletonInfo_R_ct` and
longjmp-ing out of the ct (calling the ct normally crashes in `cKF_SkeletonInfo_R_play` at boot), then summed
joint translations (no rotations). 129 profile kinds with custom dw stayed unmeasured (TVs, bug/fish models,
mannequins, model buildings, umbrellas, lion/goddess statues...).

Measured per model: max height, x/z extent, x/z extent of vertices at y <= 70 (the sparkle band).

## Result
"Height >= 60 and band width >= spread" flagged 181 models; >= 85 still ~45 (instruments, plants, armor,
lanterns, dolls, clocks, Mario items, fossils, 2x2 event items). User checked in game: those all have gaps the
sparkles show through. Only the totem poles (`FTR_SUM_TOTEMP01-04`: height 120, band width 28, 03: 50) are a
solid column that covers everything, so only they are listed (`pc_ap_qol_sparkle_wide`, now a ring, radius 7.5-18 (tuned in game: +-40 too wide, +-11.25 barely outside, +-15 nearly)).
If another one turns up: add it to that function. Skeleton vs plain models need the hook above to measure.

---
_Migrated from the legacy notes repository (research/shop_sparkle_hidden_ftr.md; first committed 2026-11-19). Original content preserved; links and paths adapted to this records layout._
