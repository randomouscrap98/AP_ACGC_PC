# msg_dump

Dumps AC (US GameCube) messages from the ROM with control codes decoded. The tool is in the outer repo since
2026-11-19 (`dump_villagers.py` imports it): `pc/tools/ap/dump_msg.py`.

    python3 pc/tools/ap/dump_msg.py 5106-5145 14830     # message numbers or ranges
    python3 pc/tools/ap/dump_msg.py --select 478        # choice strings (select_data)

- ROM: first `build/windows32/bin/rom/*.ciso`. Goes CISO -> FST -> Yaz0 -> RARC.
- `message_data.bin` / `message_data_table.bin` are in `forest_2nd.arc`, choice strings in
  `forest_1st.arc`. The table is big-endian u32 end offsets (message i = [t[i-1], t[i])).
- Message number == `MSG_xxxx` value. Control-code names and sizes are read from
  `include/m_font.h` and `src/game/m_font_main.c_inc`.
- Extracted archive files are cached in the outer repo's `build/msgcache/` (regenerated on demand).
- `out/`: dumps of the continue-game villager (`ac_npc_p_sel2`) messages: `out_5106.txt`
  (look 0), `out_5146.txt` (look 1), `out_14830.txt` (base_message2 range).
