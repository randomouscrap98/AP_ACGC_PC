# Start reference sheet (faces, shirts), 2026-10-16

Data paths (subagent trace, checked by decoding):
- forest_1st.arc / forest_2nd.arc: uncompressed RARC at the disc root (list: `aram_resName`, src/static/jsyswrap.cpp:372).
- Faces: passport icons `boy1-8.bti` / `girl1-8.bti` (2nd), CI8 32x64 = two 32x32 frames (top eyes open, bottom
  blink), picked by gender + face (m_card.c:4899/6910). Raw face textures: `face_boy.bin` (1st), record
  `sex*8 + face` x 0xE20: 8 eye + 6 mouth 32x16 CI4 frames + 16-colour palette (also the skin TLUT).
- Shirts: `tex_boy.bin` + `pallet_boy.bin` (1st, both genders): shirt i = item 0x2400 + i, 32x32 CI4 + 0x20 palette.
  Starting shirts 0-15 (boys 0-7, girls 8-15, m_private.c:200); names `itemName_cloth` 16 bytes each (checked: order
  = yaml order). One texture wraps torso + arms (no front/back regions).
- Inventory shirt icon is one generic icon (`inv_mwin_fuku3`), not per shirt.
- Airmail letter (`lat_letter01`): 16x16 corners (MIRROR), 16x32 side / 32x16 top-bottom stripes (repeat along),
  interior = one quad of the 64x32 stamp tile with CLAMP (stamp only lands top right; rest = edge texel), lines in
  `_sen_model`. Rebuilt at any size by keeping texel density and moving right/bottom pieces.
- Font: `FONT_nes_tex_font1` I4 192x256 (16x16 cells of 12x16), glyph = left 12 - offset_data[c] columns.

---
_Migrated from the legacy notes repository (research/start_reference.md; first committed 2026-11-19). Original content preserved; links and paths adapted to this records layout._
