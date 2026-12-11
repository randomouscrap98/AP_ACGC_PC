// The 0.5.0 pass tables (compat/0.5.0/tables.json, frozen), as a seed's slot_data gives them to the client.
// Tests fill ap_slotdata with these (t_tables_fill) instead of the client's old built-in tables.
// t_fish_passes (per fish, bit p = pass p) and t_fish_river_passes: the old client's tables, reference only;
// t_fish_area_passes: what slot_data fish_passes parses to (one-pass fish: that pass in every area; the
// killifish: river Small, pond Pond).
#ifndef TABLES_0_5_0_H
#define TABLES_0_5_0_H

static const int t_bug_passes[] = { 2, 2, 2, 0, 0, 0, 0, 0, 0, 4, 4, 4, 4, 3, 3, 3, 3, 3, 3, 1, 1, 1, 1, 1, 2, 2, 2, 4, 3, 1, 1, 1, 2, 3, 4, 0, 3, 0, 3, 4 };
static const int t_fish_passes[] = { 2, 8, 4, 4, 4, 2, 4, 4, 2, 8, 8, 4, 4, 2, 1, 1, 1, 2, 2, 4, 4, 4, 4, 1, 2, 4, 2, 2, 2, 1, 1, 16, 8, 8, 9, 16, 16, 16, 16, 4 };
static const int t_fish_river_passes[] = { 1, 1, 2, 2, 2, 1, 2, 2, 1, 2, 2, 2, 2, 1, 0, 0, 0, 1, 1, 2, 2, 2, 2, 0, 1, 2, 1, 1, 1, 0, 0, 2, 1, 0, 0, 2, 2, 2, 2, 2 };
static const int t_fossil_series[] = { 0, 0, 0, 1, 1, 1, 2, 2, 2, 3, 3, 3, 4, 4, 4, 5, 5, 5, 6, 6, 7, 7, 7, 7, 7 };
static const int t_fish_area_passes[AP_CRITTER_NUM][AP_FISH_AREA_NUM] = {
  { 2, 2, 2, 2, 2, 2 },
  { 8, 8, 8, 8, 8, 8 },
  { 4, 4, 4, 4, 4, 4 },
  { 4, 4, 4, 4, 4, 4 },
  { 4, 4, 4, 4, 4, 4 },
  { 2, 2, 2, 2, 2, 2 },
  { 4, 4, 4, 4, 4, 4 },
  { 4, 4, 4, 4, 4, 4 },
  { 2, 2, 2, 2, 2, 2 },
  { 8, 8, 8, 8, 8, 8 },
  { 8, 8, 8, 8, 8, 8 },
  { 4, 4, 4, 4, 4, 4 },
  { 4, 4, 4, 4, 4, 4 },
  { 2, 2, 2, 2, 2, 2 },
  { 1, 1, 1, 1, 1, 1 },
  { 1, 1, 1, 1, 1, 1 },
  { 1, 1, 1, 1, 1, 1 },
  { 2, 2, 2, 2, 2, 2 },
  { 2, 2, 2, 2, 2, 2 },
  { 4, 4, 4, 4, 4, 4 },
  { 4, 4, 4, 4, 4, 4 },
  { 4, 4, 4, 4, 4, 4 },
  { 4, 4, 4, 4, 4, 4 },
  { 1, 1, 1, 1, 1, 1 },
  { 2, 2, 2, 2, 2, 2 },
  { 4, 4, 4, 4, 4, 4 },
  { 2, 2, 2, 2, 2, 2 },
  { 2, 2, 2, 2, 2, 2 },
  { 2, 2, 2, 2, 2, 2 },
  { 1, 1, 1, 1, 1, 1 },
  { 1, 1, 1, 1, 1, 1 },
  { 16, 16, 16, 16, 16, 16 },
  { 8, 8, 8, 8, 8, 8 },
  { 8, 8, 8, 8, 8, 8 },
  { 1, 0, 0, 0, 8, 0 },
  { 16, 16, 16, 16, 16, 16 },
  { 16, 16, 16, 16, 16, 16 },
  { 16, 16, 16, 16, 16, 16 },
  { 16, 16, 16, 16, 16, 16 },
  { 4, 4, 4, 4, 4, 4 },
};

static void t_tables_fill(ap_slotdata* sd) {
  for (int i = 0; i < AP_CRITTER_NUM; i++) {
    sd->bug_passes[i] = t_bug_passes[i];
    for (int a = 0; a < AP_FISH_AREA_NUM; a++) { sd->fish_area_passes[i][a] = t_fish_area_passes[i][a]; }
  }
  for (int i = 0; i < AP_FOSSIL_NUM; i++) { sd->fossil_series[i] = t_fossil_series[i]; }
}

#endif
