# Resetti Instant-text gate: in-game check (2026-12-17)

Question: Instant text still skipped Resetti's lecture in a test seed that "had traps on".

Findings:
- The gate (`pc_msg_instant_blocked`, `src/game/m_msg.c`, called from `mMsg_Check_CancelOrder`) blocks only Resetti/Don
  speakers (`client_actor_p->npc_id`) and only while `pc_ap_trap_resetti_on()` is true.
- `resetti_on` = `trap_counts[Resetti] > 0` or (DeathLink on and the DeathLink Resetti weight > 0). Trap Percent being
  above 0 is not enough: a small percentage spread over the 7 kinds can roll zero Resetti Traps, and then Instant text
  working on him is intended.
- No code path bypasses the gate (no "able to cancel" code in his lectures; B's fast text is a separate 2x speed).
- The slot could not be reached from the agent container, so the seed was not inspected.

Outcome: the user re-tested on a seed/build with the gate on and Instant text no longer skips Resetti. No code change.

Also confirmed on PC in the same session: River Bridge item gives Tortimer's offer, refusing moves him upstream,
accepting builds the bridge the next day. Not tested: Joan (Sun) / K.K. (Sat) still coming, GC build.
