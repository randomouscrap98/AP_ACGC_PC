# Nook's shop buy talk (2026-10-15; built as QoL Short Shop Talk, default off, untested in game)

User wants Nook's buy dialogue shorter (the "steal" line, raffle ticket talk); ticket must still be given.

## Code (verified)
- All logic in `src/actor/npc/ac_npc_shop_common.c`, included by shop_master (`_move.c_inc:79`), depart_master
  (`:113`), mamedanuki (`:1073`, `aNSC_MAMEDANUKI`, other msg bases). "sell" = Nook sells to the player.
- `aNSC_get_msg_no(enum)` (`:1001`): Nook enum < 100 -> +0x107B, < 200 -> +0x2BAF. Enum in `include/ac_npc_shop_common.h:28`.
- `aNSC_sell_answer0` (`:2434`): money check, item into pocket (`:2464`), ticket in code (`:2465-2471`,
  `aNSC_check_same_month_ticket` puts it in the pocket, else `aNSC_setup_ticket_remain` mails it later), then
  `next` picks message + action (`:2494-2496`). next 0 = 4253 / SELL_ITEM_WITHOUT_TICKET, 1 = 4270 ticket given,
  2 = 4271 ticket mailed (pockets full); both 1 and 2 go to SELL_ITEM_WITH_TICKET.
- `aNSC_sell_item_with_ticket` (`:2501`): then a random tip 4272-4274.
- Ticket items (`aNSC_check_item_with_ticket` `:945`): furniture, clothes, wallpaper, carpets, umbrellas. Every month;
  raffle day runs its own talk.
- Code-side message jump precedent: `ac_npc_sendo_move.c_inc:543`. Text trim precedent: `pc_ap_msg_patch`
  (`pc/src/pc_ap_strings.c:136`).

## Messages (msg_dump)
- 4249: "That's <item>. The price is <price> Bells." / "It's a steal at that price! Would you like it?" + choice,
  NEXT_0 -> 4251, NEXT_1 -> 4250; DEMO_ORDER idx 9 (waited on by `aNSC_sell_check_before`).
- 4251: "Thanks much!!!" (order 9). 4253: "<price> Bells it is! Thanks much!" (LAST).
- 4270: "<price> Bells! Thanks much!" / "Please take this raffle ticket as a gift. No charge!" -> random 4272-4274.
- 4271: same first page / "...can't carry your raffle ticket, so I'll just mail it to you!" -> random 4272-4274.
- 4272 "With five of those, you get one chance in my monthly drawing!", 4273 "The next raffle date is <m> <d>.",
  4274 "You have to use this month's raffle tickets THIS month."

## Bridge idea
In `aNSC_sell_answer0` before `:2494`: `if (option && (next == 1 || next == 2)) next = 0;` -> 4253 + the no-ticket
action (same payment init, `:3228`). Ticket already given / mail counter already bumped. Flow 4249 -> 4251 -> 4253.
Optional: `pc_ap_msg_patch` drops "It's a steal at that price!" from 4249 (keep the idx 9 demo order code).
Downside: no mention of the ticket at all, also when it's mailed.

## Clothes / carpets / wallpaper (2026-10-15, verified)
`aNSC_show_item_check` (`:2514`) picks the follow-up after the first question (base 0x107B):
- 4237 SHOW_CLOTH: "That's X. It's the height of fashion, or so claims Fauna magazine. Would you like to try it on?"
  (try on / no thanks / not buying). 4259 SHOW_ITEM (carpet/wall): "That's X. It's very nice! Very! Would you like to see it?"
- Follow-ups, all 2 pages, each with DEMO_ORDER idx 9 + buy choice -> 4251/4250 (same as 4249):
  4238 CONFIRM_CLOTH (tried on), 4239 CANCEL_CLOTH (declined), 4260 SHOW_CARPET_OFFER (shown),
  4261 SHOW_CARPET_DECLINE (declined). Each = price + a filler page ("can't beat that price", "secret of the shop trade").
- 4250 (said no): "No...? You're sure? Well, no matter! Feel free to keep browsing, hm?"
- Mamedanuki use aNSC_MSG_3E/3F for the cloth follow-ups (own numbers).
- Idea: with the option on, use BUY_ONE_OFFER (patched 4249) for all four follow-ups (code swap in show_item_check),
  and trim the filler line from 4237/4259 with pc_ap_msg_patch.

## Built (2026-10-15)
Option `short_shop_talk` (apworld ShortShopTalk, slot_data, Settings > AP). Hooks in ac_npc_shop_common.c under
`#if defined(TARGET_PC) && !defined(aNSC_MAMEDANUKI)` (twins excluded until the user sees them): sell_answer0 ticket
cases -> next 0; show_item_check follow-ups -> BUY_ONE_OFFER. Trims in `pc_ap_msg_short_shop_talk`
(pc_ap_strings.c): 4249 (steal page), 4237/4259 (filler line), 4250 -> "Well, no matter!". Trims checked by applying
the same cuts to the ROM bytes with msg_dump.

## Catalog orders (2026-10-17, built, not run in game)
Trims of 4262-4269 in `pc_ap_msg_short_shop_talk` (cuts checked on ROM bytes, test arrays in test_pc_ap_strings.c). Result:
```
=== 4262
Just specify whatever you'd
like to order, all right?<SET_NEXT_MESSAGE_F -> 4263>
<SET_DEMO_ORDER_NPC0 idx=9 val=1><BUTTON2>
<CONTINUE>
=== 4263
That's <PUT_STRING_ITEM1>.<BUTTON>
<CLEAR>
Including<PAUSE 6> shipping and
handling charges,<PAUSE 4> the price
comes to <PUT_STRING_FREE3> Bells.<BUTTON>
<CLEAR>
Would you care to order it?<SET_SELECT_STRING_2 223='PLEEEASE!', 41='Maybe not...'><SELECT_NO_B><BUTTON><SET_SELECT_WINDOW><SET_NEXT_MESSAGE_0 -> 4266><SET_NEXT_MESSAGE_1 -> 4265><SET_FORCE_NEXT>
<CONTINUE>
=== 4264
Oh, dear.<PAUSE 4> <CAPITAL_LETTER><PUT_STRING_ITEM1><PAUSE 4>.<PAUSE 4>.<PAUSE 4>.<BUTTON>
<CLEAR>
Unfortunately,<PAUSE 6> you can't order
that.<BUTTON>
<CLEAR>
Perhaps there is
something else I can do
for you instead?<SET_SELECT_STRING_4 10="I'd like to sell.", 452='See my catalog', 9='Other things', 11='Never mind...'><SELECT_NO_B><BUTTON><SET_SELECT_WINDOW><SET_FORCE_NEXT><SET_DEMO_ORDER_NPC0 idx=9 val=1>
<CONTINUE>
=== 4265
Is there anything else I can
do for you?<SET_SELECT_STRING_4 10="I'd like to sell.", 452='See my catalog', 9='Other things', 11='Never mind...'><SELECT_NO_B><BUTTON><SET_SELECT_WINDOW><SET_FORCE_NEXT><SET_DEMO_ORDER_NPC0 idx=9 val=1>
<CONTINUE>
=== 4266
Thank you muchly!<BUTTON>
<CLEAR>
I'll send your order to you<PAUSE 8>
by mail<PAUSE 4> the moment it
arrives at my store, yes?<BUTTON>
<CLEAR>
So,<PAUSE 12> is there anything else
I can do for you?<SET_SELECT_STRING_4 10="I'd like to sell.", 452='See my catalog', 9='Other things', 11='Never mind...'><SELECT_NO_B><BUTTON><SET_SELECT_WINDOW><SET_FORCE_NEXT><SET_DEMO_ORDER_NPC0 idx=9 val=1>
<CONTINUE>
=== 4267
Uh-oh! <PAUSE 4>.<PAUSE 4>.<PAUSE 4>.<PAUSE 8>Someone's a
little short! <PAUSE 9>And by that I
mean you don't have
enough money!<BUTTON>
<CLEAR>
So,<PAUSE 12> is there anything else
I can do for you?<SET_SELECT_STRING_4 10="I'd like to sell.", 452='See my catalog', 9='Other things', 11='Never mind...'><SELECT_NO_B><BUTTON><SET_SELECT_WINDOW><SET_FORCE_NEXT><SET_DEMO_ORDER_NPC0 idx=9 val=1>
<CONTINUE>
=== 4268
I'm sorry,<PAUSE 4> but my order sheet
is completely full.<BUTTON>
<CLEAR>
Is there something else I
could do for you?<SET_SELECT_STRING_4 10="I'd like to sell.", 452='See my catalog', 9='Other things', 11='Never mind...'><SELECT_NO_B><BUTTON><SET_SELECT_WINDOW><SET_FORCE_NEXT><SET_DEMO_ORDER_NPC0 idx=9 val=1>
<CONTINUE>
=== 4269
Uh,<PAUSE 8> I'm only accepting
orders for furniture at
the moment, yes? <BUTTON>
<CLEAR>
Is there anything else I can
do for you?<SET_SELECT_STRING_4 10="I'd like to sell.", 452='See my catalog', 9='Other things', 11='Never mind...'><SELECT_NO_B><BUTTON><SET_SELECT_WINDOW><SET_FORCE_NEXT><SET_DEMO_ORDER_NPC0 idx=9 val=1>
<CONTINUE>
```

---
_Migrated from the legacy notes repository (research/nook_shop_talk.md; first committed 2026-11-19). Original content preserved; links and paths adapted to this records layout._
