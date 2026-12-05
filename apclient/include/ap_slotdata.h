#ifndef AP_SLOTDATA_H
#define AP_SLOTDATA_H

#include "ap_common.h"

#ifdef __cplusplus
extern "C" {
#endif

// slot_data format this client reads (apworld SLOT_DATA_VERSION). Bump rules: SLOT_DATA_VERSION in apworld/animal_crossing/world.py
#define AP_SLOTDATA_VERSION 8

#define AP_LOAN_NUM     5 // starting, medium, basement, large, upper (upgrade order)
#define AP_BELLCREDIT_NUM 3 // small, modest, large
#define AP_NPC_NUM      236 // NPC_NUM in the game (villager npc indices)
#define AP_HOUR_NUM     24  // hourly town themes (songs 1-24)

#define AP_GOAL_STATUE  (1 << 0)
#define AP_GOAL_MUSEUM  (1 << 1)
#define AP_GOAL_FROGGY  (1 << 2) // froggy chair in the catalog
#define AP_GOAL_CATALOG (1 << 3) // catalog_goal_count Catalogsanity items in the catalog
#define AP_GOAL_FURNITURE_SET (1 << 4) // every furniture_set_items piece in the house
#define AP_GOAL_CHESS_SET     (1 << 5) // a chess board's pieces in the house
#define AP_GOAL_RADIO         (1 << 6) // radio_goal_count songs of the Radiosanity subset listened to

#define AP_FURNITURE_SET_MAX 15 // pieces in the largest Furniture Set (apworld FURNITURE_SETS: Instruments)

// Museumsanity check modes (bits, per category). 0 = no checks for that category.
#define AP_MUSEUM_FIND   (1 << 0) // bugs/fish: catching it (journal). Fossils: digging it up (pre-appraised)
#define AP_MUSEUM_DONATE (1 << 1) // donating it to the museum

#define AP_FOSSIL_NUM 25 // museum fossils (mMmd_FOSSIL_NUM)
#define AP_CRITTER_NUM 40 // bugs, and fish, in the museum (PC_AP_CRITTER_NUM)
#define AP_BUG_PASS_NUM 5 // Bug Availability items (PC_AP_BUG_PASS_NUM)
#define AP_FISH_PASS_NUM 5 // Fish Availability items (PC_AP_FISH_PASS_NUM)
#define AP_FOSSIL_SERIES_NUM 8 // Progressive fossil series items (PC_AP_FOSSIL_SERIES_NUM)
// Fish spawn areas of the fish_passes table (slot_data names "river", "waterfall", "river_mouth", "lake", "pond",
// "sea"; "" = all). The client maps the game's aSOG_SPAWN_AREA_* onto these.
#define AP_FISH_AREA_RIVER       0
#define AP_FISH_AREA_WATERFALL   1
#define AP_FISH_AREA_RIVER_MOUTH 2
#define AP_FISH_AREA_LAKE        3
#define AP_FISH_AREA_POND        4
#define AP_FISH_AREA_SEA         5
#define AP_FISH_AREA_NUM         6

#define AP_BEACH_PER_MONTH_MAX 20 // Shellsanity: apworld BEACH_PER_MONTH_MAX
#define AP_TREE_PER_FRUIT_MAX 20  // Treesanity: apworld TREE_PER_FRUIT_MAX
#define AP_TRAP_NUM 7 // trap kinds, apworld traps.TRAP_NAMES order (Bee, Gyroid Face, Resetti, Pitfall, Weed,
                      // Cockroach, Color); the trap items themselves are item ids 0x10380-
#define AP_RADIO_SONG_NUM 55     // Radiosanity: K.K. songs, ITM_MINIDISK00-54 (apworld SONG_COUNT_MAX)
#define AP_CATALOG_MAX 575 // Catalogsanity: eligible catalog items (apworld CATALOG_ELIGIBLE)
// catalog_sources: sources besides Nook that can give new pool items (bits, apworld CATALOG_SOURCES order)
#define AP_CATALOG_SOURCE_FAVORS     (1 << 0)
#define AP_CATALOG_SOURCE_TRADES     (1 << 1)
#define AP_CATALOG_SOURCE_LOST_FOUND (1 << 2)
#define AP_CATALOG_SOURCE_DUMP       (1 << 3)
#define AP_CATALOG_SOURCE_LETTERS    (1 << 4)
#define AP_CATALOG_SOURCE_TREES      (1 << 5)
#define AP_CATALOG_SOURCE_PRESENTS   (1 << 6)
#define AP_CATALOG_SOURCE_GRAB_BAGS  (1 << 7)
#define AP_CATALOG_SOURCE_WISP       (1 << 8)

// nook_store_upgrades: what upgrades Nook's store
#define AP_STORE_VANILLA     0 // offline / missing: the game's own rules
#define AP_STORE_PROGRESSIVE 1 // Progressive Nook Store items
#define AP_STORE_SALES       2 // total sales reach store_thresholds (Bells)
#define AP_STORE_CATALOG     3 // catalog entries reach store_thresholds
#define AP_STORE_LEVELS      3 // upgrades: Nook 'n' Go, Nookway, Nookington's

// critter_odds (bugs + fish)
#define AP_CRITTER_ODDS_VANILLA    0
#define AP_CRITTER_ODDS_NORMALIZED 1 // every species equally likely
#define AP_CRITTER_ODDS_DYNAMIC    2 // wanted ones (unsent check / missing) more likely
// bug_availability (which bugs can spawn)
#define AP_BUG_AVAIL_ALL          0
#define AP_BUG_AVAIL_PROGRESSIVE  1 // a bug only once its bug pass item is received
// fish_availability (which fish can spawn)
#define AP_FISH_AVAIL_ALL         0
#define AP_FISH_AVAIL_PROGRESSIVE 1 // a fish only once one of its fish pass items is received
// fossil_availability (which fossils a dug-up one can be)
#define AP_FOSSIL_AVAIL_ALL           0
#define AP_FOSSIL_AVAIL_SEASON_LOCKED 1 // only fossils of the current season (fossil_seasons)
#define AP_FOSSIL_AVAIL_PROGRESSIVE   2 // series fossils only once their series item is received
// fossil_odds (how likely each available fossil is)
#define AP_FOSSIL_ODDS_VANILLA    0 // the game's: half singles, half dinosaur parts
#define AP_FOSSIL_ODDS_NORMALIZED 1 // equal
#define AP_FOSSIL_ODDS_DYNAMIC    2 // normalized, wanted ones (unsent check / missing) more likely

typedef struct {
  // Base data (not necessarily set)
  char player_name[9];
  char town_name[9];
  int house;
  int gender;
  int face;
  int starting_shirt; // ITM_CLOTH000 + n; 16 (or missing) keeps the game's pick
  int town_fruit;
  int grass_shape;    // mFM_BG_TEX_* index
  int train_station;  // station_type (0-14), -1 if unset
  int town_day;       // day in July, never 4
  int letter_paper;   // stationery for AP letters: paper_type 0-63, -1 = random per letter
  char letter_sender[33]; // signature (footer) of AP letters, max MAIL_FOOTER_LEN
  char loan_letter_text[193]; // body of the "loan ready for payoff" letter, max MAIL_BODY_LEN, '\n' = line break
  unsigned char villager_blacklist[AP_NPC_NUM]; // 1 = this npc index never moves in
  unsigned char starting_villagers[AP_NPC_NUM]; // 1 = starts in a new town (pool; blacklist wins)
  unsigned char hourly_music[AP_HOUR_NUM]; // Shuffle Hourly Music: song (1-24) per hour; all 0 = the game's
  // QOL
  int skip_intro;
  int shops_always_open;
  int global_storage;         // Global Storage: 200 extra item slots in the pause menu: 0 off, 1 indoors only, 2 anywhere
  int no_weeds;
  int more_favors;            // villagers (almost) always offer a favor
  int villagers_dont_leave;   // no move-outs, no "thinking of moving" talk
  int villagers_never_sleep;  // asleep in the schedule = awake at home
  int turnips_never_spoil;
  int arachnophobia;          // spiders never spawn, no spider checks / donation item
  int no_falling_stalks;      // stalk market never rolls the falling pattern
  int skip_hra_talk;          // Nook never gives the Happy Room Academy talk
  int shop_never_sells_out;   // bought shop items stay on the shelf (not grab bags)
  int coconuts_wash_up;       // town shells are sometimes coconuts
  int normalized_time_travel; // date changes count as one day passing
  int river_bridge;           // Tortimer's 3rd bridge waits for the River Bridge item (then he comes daily)
  // Goal / checks
  int goal;                          // AP_GOAL_* bits; all set goals are required
  int instant_goal_release;          // send the goal as soon as it's done, not when K.K. plays (Instant Goal Release)
  int loansanity;                    // nonzero: loan checks + Progressive House gates upgrades
  int loans[AP_LOAN_NUM];            // loan amounts in bells
  int loan_checks[AP_LOAN_NUM];      // checks sent when each loan is paid off
  int favorsanity;                   // number of favor checks (slot_data favor_pools x favors_per_pool, 0 when off)
  int favors_per_pool;               // favor checks per pool (first pool open, Progressive Favor Pool opens the next)
  int tools_in_pool;                 // nonzero: net, rod, shovel are items (shop/lost and found only after received)
  int store_upgrades;                // AP_STORE_*
  int store_thresholds[AP_STORE_LEVELS]; // per upgrade: Bells (SALES) or catalog entries (CATALOG)
  // Museumsanity: donations are items, museum shows received ones
  int museumsanity;                  // nonzero: museum donation items + the check modes below
  int bug_checks;                    // AP_MUSEUM_* bits
  int fish_checks;                   // AP_MUSEUM_* bits
  int fossil_checks;                 // AP_MUSEUM_* bits (FIND = pre-appraised)
  int painting_checks;               // AP_MUSEUM_* bits; always 0 for now (apworld only has "Disabled")
  int museum_goal_count;             // Museum goal: donation items to receive (apworld computes it from its % option)
  // Spawns: also without museumsanity and offline
  int critter_odds;                  // AP_CRITTER_ODDS_*
  int bug_availability;              // AP_BUG_AVAIL_*
  int fish_availability;             // AP_FISH_AVAIL_*
  int fossil_availability;           // AP_FOSSIL_AVAIL_*
  int fossil_odds;                   // AP_FOSSIL_ODDS_*
  int fossil_seasons[AP_FOSSIL_NUM]; // per museum fossil index: 0 spring (Mar-May), 1 summer, 2 autumn, 3 winter (Dec-Feb)
  // Which item opens what (the seed's own tables, so later apworld changes can't change a seed). -1 / 0 = nothing
  // needed (missing key or bad entry; real seeds always send them)
  int bug_passes[AP_CRITTER_NUM];        // per museum bug: its Bug Availability item (0..AP_BUG_PASS_NUM-1)
  // per museum fish and area: bit p = Fish Availability item p opens its spawn rows there (any one). A fish with
  // no bit anywhere isn't gated; a gated fish with no bit in an area never spawns there
  int fish_area_passes[AP_CRITTER_NUM][AP_FISH_AREA_NUM];
  int fossil_series[AP_FOSSIL_NUM];      // per museum fossil: its series item (0..AP_FOSSIL_SERIES_NUM-1)
  // Timesanity
  int timesanity;                    // nonzero: frozen clock, months and time slots are items
  int starting_month;                // 0-11
  int starting_time;                 // 0-3: Morning 4-8, Day 9-15, Evening 16-20, Night 21-3
  int start_year;                    // year of the frozen clock (seed generation year, 2001-2100)
  // Catalogsanity: catalog items split into pools, registering an open-pool item is a check
  int catalogsanity;                 // nonzero: catalog checks + Progressive Catalog Pool items
  int catalog_count;                 // items in all pools (entries used in the two arrays below)
  unsigned short catalog_items[AP_CATALOG_MAX]; // game item ids, pools flattened in order
  unsigned char catalog_pool[AP_CATALOG_MAX];   // pool (0-based) of each item; pool k opens with k + 1 Progressive Catalog Pools
  int new_item_chance;               // percent: a random item from a source is a needed open-pool item
  int catalog_sources;               // AP_CATALOG_SOURCE_* bits (Nook is always a source)
  int beach_per_month;                // Shellsanity: checks per month washing up on the beach, 0 = off (slot_data
                                      // beach_checks_per_month, 0 with shellsanity 0)
  int beach_hint_count;               // Beach hints: AP Hints to find this save (slot_data beach_hint_count)
  int beach_hint_letter;              // Beach hints: also put the hint in a pocket letter (beach_hint_letter)
  int shellsanity_item_chance;        // Shellsanity: percent of washed-up shells that are AP items
  int tree_per_fruit;                 // Treesanity: checks per fruit borne by its trees, 0 = off (slot_data
                                      // tree_checks_per_fruit, 0 with treesanity 0)
  // Radiosanity: "Radio: <Song>" song items (into the home's music box) and their "Aircheck: <Song>" checks, for
  // the seed's song subset
  int radiosanity;                    // nonzero: radiosanity_songs are items and checks; 0 = off (older seeds)
  int radiosanity_aircheck;           // the check also sends when the song plays in a villager's house (out of logic)
  int radio_count;                    // songs in the subset: entries used in radio_songs (0 with radiosanity 0)
  unsigned char radio_songs[AP_RADIO_SONG_NUM]; // song indices 0-54 (ITM_MINIDISK00 + n), in song order
  int radio_goal_count;               // Music goal: songs listened needed (apworld computes it from its % option)
  int catalog_goal_count;            // Catalog goal: pool items to get into the catalog (apworld computes it from its % option)
  int bell_credits[AP_BELLCREDIT_NUM]; // bells per small/modest/large bell credit
  int furniture_set_count;           // Furniture Set goal: pieces in furniture_set_items (0 without the goal)
  unsigned short furniture_set_items[AP_FURNITURE_SET_MAX]; // game item ids of the set's pieces
  // Traps / DeathLink: the trap items are item ids (0x10380 in apworld traps.TRAP_NAMES order); nothing to read there
  int death_link;                    // nonzero: this seed shares deaths (a received one applies a trap below)
  int death_link_trap_weights[AP_TRAP_NUM]; // per trap: weight of being the one a death applies; all 0 = the message
  int accumulate_resetti;            // trap / DeathLink Resettis add to the permanent reset count
  int trap_counts[AP_TRAP_NUM];      // trap items of each kind in the seed's pool (0s in older seeds / offline)
  char world_version[16];            // apworld version the seed was generated with ("" if missing)
  // Whether the struct has valid data
  int valid;
} ap_slotdata;

// Read-only for the game: only the DLL fills it (ap_slotdata_writable)
AP_API const ap_slotdata * ap_getslotdata(void);
AP_API void ap_slotdata_init(ap_slotdata *);

#ifdef __cplusplus
}
#endif

#ifdef __cplusplus
#include <nlohmann/json_fwd.hpp>
// Old slot_data -> the current format, before ap_slotdata_fill. 0 = the seed needs a newer client.
int ap_slotdata_upgrade(nlohmann::json& slot_data);
// The same with explicit steps and target version (unit tests); 0 = slot_data is newer than current
int ap_slotdata_apply_upgrades(nlohmann::json& slot_data, const nlohmann::json& steps, int current);
void ap_slotdata_fill(ap_slotdata * sd, const nlohmann::json& slot_data);
// The slot_data the DLL fills (ap_getslotdata is the game's read-only view)
ap_slotdata * ap_slotdata_writable(void);
#endif

#endif
