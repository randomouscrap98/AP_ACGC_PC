# tools/ap

ROM dumpers, probes and research helpers for this fork. Caches and dumps go to `ignore/out/tools/<tool>/`.
Generators of committed code live in [`pc/tools/ap/`](../../pc/tools/ap/) (list in
[`docs/reference.md`](../../docs/reference.md) "Generated code").

- `item_gen/`: game item names/ids from `foresta.rel` (`game_items.py`; one-off, not in `gen_all.sh`).
- [gc_disc.py](gc_disc.py): shared GameCube disc library (`CISO/FST/Yaz0/RARC`, assets, GX decode, BTI, game font).
- [gc/](gc/index.md): GameCube probe tools (`strip_pc.py`, `unit_diff.py`, hook scanners, `diag_addr.py`, ...).
- [msg_dump/](msg_dump/index.md): how to dump messages (the tool is `pc/tools/ap/dump_msg.py`), saved dumps.
- `paper_dump/`, `save_dump/`, `nes_dump/`, `start_ref/`, `event_schedule/`, [ground_map/](ground_map/index.md).
- `crash_decode/`: decode a player's `crash_*.txt` against the release's symbols.
- `ap_peek/`: read-only look at a live AP slot.
- [wiiload.py](wiiload.py): sends a .dol to the Homebrew Channel over the network (default: the loader build in
  `ignore/out/ac_nin_out`).
- [wii_ram.py](wii_ram.py): Wii kernel server check: ping, find the mailbox, game tick twice, the kernel log
  (`log` = log only).
- [wii_iso.py](wii_iso.py): uploads a disc image to the start screen (`ISO <size>` + bytes, = `/wii_iso`); prints MB/s.
- [wii_card.py](wii_card.py): plays the AP client side of the Nintendont fork start-screen handshake (`CARD <name>`)
  for Wii tests.

Obsolete one-offs (PAL probing, flyby frame compares, logo previews, GPU probe, item textures, wiki link check,
etc.) were moved to the gitignored `ignore/probes/` for reference.
