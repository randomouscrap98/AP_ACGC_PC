# Villager sleep schedules vs favors (2026-10-15, for review B2)

Source: subagent read + my spot-check of `src/game/m_npc_schedule.c` (girl table, lookup, our hook).

Schedule per personality, `m_npc_schedule.c:11-94`, rows {type, end_time}: FIELD / IN_HOUSE / SLEEP.
| Personality | Asleep | Awake |
|---|---|---|
| Normal (GIRL) | 21:00-5:00 | 5-6 home, 6-12 out, 12-13 home, 13-18:30 out, 18:30-21 home |
| Peppy (KO_GIRL) | 23:30-7:00 | 7-8 home, 8-13 out, 13-14 home, 14-22 out, 22-23:30 home |
| Lazy (BOY) | 22:00-8:00 | 8-9 home, 9-12 out, 12-14 home, 14-19:30 out, 19:30-22 home |
| Jock (SPORT_MAN) | 1:00-5:30 | 5:30-6:30 home, 6:30-12 out, 12-12:30 home, 12:30-23 out, 23-1 home |
| Cranky (GRIM_MAN) | 5:00-10:00 | 10-11 home, 11-15 out, 15-16 home, 16-22 out, 22-23 home, 23-4 out, 4-5 home |
| Snooty (NANIWA_LADY) | 2:30-9:00 | 9-10 home, 10-13 out, 13-14 home, 14-21 out, 21-22 home, 22-1:30 out, 1:30-2:30 home |
First job / Halloween force everyone outside (:228).

Awake personalities (of 6) per Timesanity slot: Morning 4:00 = 1, 8:00 = 4; Day 9:00 = 5, 10:00+ = 6;
Evening = 6; Night 21:00 = 5, 22:00 = 4, 23:30 = 3, 1:00 = 2, 2:30-3:59 = 1.

Favors: asleep at home = door refuses (`ac_house_move.c_inc:103-107`, aHUS_MSG_SLEEP), no talk. Awake at home or
outside: quest pick/occur (`ac_quest_talk_init.c:401,499`) never checks schedule or mood (only snowman 8-16:59).
Villagers Never Sleep hook `m_npc_schedule.c:170-174`: SLEEP -> IN_HOUSE (also keeps house lights on at night).

Conclusion (B2): with a frozen clock the player can set any hour of an owned slot (pause Date & Time), so the
worst single slot (Morning) still gets 4 of 6 personalities at 8:00, Night 5 of 6 at 21:00. No logic rule needed;
Villagers Never Sleep default stays off (in-game toggle exists).

---
_Migrated from the legacy notes repository (research/villager_sleep.md; first committed 2026-11-19). Original content preserved; links and paths adapted to this records layout._
