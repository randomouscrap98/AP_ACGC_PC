// The DLL's text client log (ap_messages.cpp): line splitting, kinds, the AP_MSG_MAX cap, AP colour names, the
// game name lists for completion.
#include "test.h"
#include "../../apclient/src/ap_messages.cpp"

static std::string seg(size_t line, size_t s, int* color = NULL) {
  const char* t = ap_msg_segment(line, s, color);
  return t ? t : "(null)";
}

int main(void) {
  // Colour names (AP's TextColors), lists, unknown
  CHECK(ap_msg_color("plum") == 0xAF99EF);
  CHECK(ap_msg_color("bold;salmon") == 0xFA8072);
  CHECK(ap_msg_color("") == AP_MSG_DEFAULT_COLOR);
  CHECK(ap_msg_color("bold") == AP_MSG_DEFAULT_COLOR);
  // Item / hint / player colours (AP's text client): progression wins over the other flags
  CHECK(ap_msg_item_color(AP_ITEM_PROGRESSION | AP_ITEM_TRAP) == 0xAF99EF);
  CHECK(ap_msg_item_color(AP_ITEM_USEFUL) == 0x6D8BE8 && ap_msg_item_color(AP_ITEM_TRAP) == 0xFA8072);
  CHECK(ap_msg_item_color(0) == 0x00EEEE);
  CHECK(ap_msg_hint_color(AP_HINT_FOUND) == 0x00FF7F && ap_msg_hint_color(AP_HINT_PRIORITY) == 0xAF99EF);
  CHECK(ap_msg_hint_color(99) == 0xEE0000);
  CHECK(ap_msg_player_color(true) == 0xEE00EE && ap_msg_player_color(false) == 0xFAFAD2);

  // One message, segments kept with colours
  ap_msg_add({ { "Alice", 0xEE00EE }, { " found ", AP_MSG_DEFAULT_COLOR }, { "Net", 0x00EEEE } }, AP_MSG_OTHERS);
  CHECK(ap_msg_count() == 1 && ap_msg_total() == 1);
  CHECK(ap_msg_segment_count(0) == 3);
  int color = 0;
  CHECK_STR(seg(0, 2, &color).c_str(), "Net");
  CHECK(color == 0x00EEEE);
  CHECK(ap_msg_segment(0, 3, NULL) == NULL && ap_msg_segment(5, 0, NULL) == NULL);

  // Line breaks split a message into lines (colour carries on, \r dropped, empty parts skipped)
  ap_msg_add({ { "a\r\nb", 1 }, { "c\n", 2 }, { "d", 3 } }, AP_MSG_CHAT);
  CHECK(ap_msg_count() == 4 && ap_msg_total() == 4);
  CHECK_STR(seg(1, 0).c_str(), "a");
  CHECK(ap_msg_segment_count(1) == 1);
  CHECK_STR(seg(2, 0).c_str(), "b");
  CHECK_STR(seg(2, 1, &color).c_str(), "c");
  CHECK(color == 2);
  CHECK(ap_msg_segment_count(3) == 1);
  CHECK_STR(seg(3, 0).c_str(), "d");
  // every line of a message keeps its kind
  CHECK(ap_msg_kind(0) == AP_MSG_OTHERS && ap_msg_kind(1) == AP_MSG_CHAT && ap_msg_kind(3) == AP_MSG_CHAT);
  CHECK(ap_msg_kind(99) == AP_MSG_SYSTEM);

  // An empty message is still a (blank) line
  ap_msg_add({}, AP_MSG_SELF);
  CHECK(ap_msg_count() == 5 && ap_msg_segment_count(4) == 0);

  // Cap: the oldest go, the total keeps counting
  ap_msg_clear();
  CHECK(ap_msg_count() == 0 && ap_msg_total() == 0);
  for (int i = 0; i < AP_MSG_MAX + 5; i++) { ap_msg_add({ { std::to_string(i), AP_MSG_DEFAULT_COLOR } }, AP_MSG_SYSTEM); }
  CHECK(ap_msg_count() == AP_MSG_MAX && ap_msg_total() == AP_MSG_MAX + 5);
  CHECK_STR(seg(0, 0).c_str(), "5");
  CHECK_STR(seg(AP_MSG_MAX - 1, 0).c_str(), std::to_string(AP_MSG_MAX + 4).c_str());

  // Game names: sorted, per list, nothing past the end or for an unknown list
  CHECK(ap_game_name_count(AP_NAMES_ITEMS) == 0 && ap_game_name(AP_NAMES_ITEMS, 0) == NULL);
  ap_game_names_set(AP_NAMES_ITEMS, { "Shovel", "Bug Net", "Progressive House" });
  ap_game_names_set(AP_NAMES_LOCATIONS, { "Favor 1" });
  ap_game_names_set(7, { "x" });
  CHECK(ap_game_name_count(AP_NAMES_ITEMS) == 3 && ap_game_name_count(AP_NAMES_LOCATIONS) == 1);
  CHECK_STR(ap_game_name(AP_NAMES_ITEMS, 0), "Bug Net");
  CHECK_STR(ap_game_name(AP_NAMES_ITEMS, 2), "Shovel");
  CHECK(ap_game_name(AP_NAMES_ITEMS, 3) == NULL && ap_game_name_count(7) == 0 && ap_game_name(7, 0) == NULL);
  TEST_DONE();
}
