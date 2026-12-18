# Changelog

Versions follow the apworld `world_version` (`apworld/animal_crossing/archipelago.json`), which the
client also shows. Newest first.

Compatibility: 0.5.0 is the last breaking version. Yamls, seeds and saves from 0.5.0 on keep working with later
versions.

## 0.7.0 (rc4)

Seeds from 0.7.0 need a 0.7.0 client (slot_data version 8 since rc5; rc3 seeds, version 6, and rc4 seeds, version 7,
keep working). Yamls, seeds and saves from 0.5.0 on keep working.

### GameCube / Wii (new)

- GameCube / Dolphin version: the GC build runs the same AP code as the PC version; every AP feature's game hooks
  are in it. New "Animal Crossing GameCube Client" in the Archipelago launcher connects it (needs Archipelago 0.6.1
  or newer for dolphin-memory-engine). AP state is kept in its own memory card file next to the town save. The
  title refuses Start when the card's town isn't this slot's (no AP file or another slot's), or when a new town
  would leave no block for the AP file; the reason shows on the status line.
- New "Animal Crossing GameCube Patcher" in the Archipelago launcher: pick your own Animal Crossing (USA) disc image
  (.iso or .ciso; convert .rvz to ISO in Dolphin first) and it saves a patched ISO (about 28 MB) to play in Dolphin
  or on a Wii. The patch is inside the apworld, so the patched game always matches the client. It also runs from the
  command line for scripts: `Launcher "Animal Crossing GameCube Patcher" <disc> [out.iso]` (without an output it
  writes "Animal Crossing AP <version>.iso" next to the disc; errors print and exit with code 1).
- Wii (work in progress, connection tested on a real Wii, no full play session yet): "Animal Crossing AP" loader in
  the Homebrew Channel, a modified Nintendont (GPLv2) that boots the patched disc image. Start screen shows the
  Wii's address and waits for the AP client and a chosen disc image (A picks one; remembered); each seed gets its
  own emulated memory card. Fixed settings (no Nintendont menu, no updater), its own config file, so a stock
  Nintendont keeps its settings. The client finds the Wii on the local network by itself (`/wii <address>` if the
  network blocks that), names the seed's memory card and reaches the game through the loader (port 38291); a
  reconnecting client always gets in and the loader keeps retrying when the network comes up late. The loader keeps
  a short log in `/acap_kernel.log`. `/wii_iso <path>` sends a disc image to the Wii's start screen, which boots it
  once (debug). Release zip `AnimalCrossingAP-<version>-wii.zip` (apps/AnimalCrossingAP/ for the SD card or USB
  root) plus the loader's source zip.
- GameCube pause menu: Start while holding Z, or Z while the pockets are open; Start or B closes it. Opened over the
  open pockets, Save and Date & Time work too: the pockets close first (a held item goes back). The AP pages,
  Storage, Date & Time and Save like on PC (no Quit); the game stops while it's open. Save and Date & Time save to
  the memory card and reload the town; a Date & Time change starts a real new day (weather, daily events,
  villagers). Settings: Gameplay (Resetti, instant text, bite sound, no cockroaches, no fishing trash, easier
  critters, hidden bug / item hints, short shop talk, less mail, Map divination, Plant vision), Overlay and AP tabs;
  Gameplay and Overlay are kept by the client on your PC (`animal_crossing_gc_settings.json` in the Archipelago
  folder) and come back each time it connects.
- GameCube gets the PC version's small gameplay improvements: Bells go straight to the wallet, the D-pad switches
  tools, moves in menus and speeds up text (L / R too), the net and rod no longer stop tree shaking, the museum
  donation picker shows only what Blathers takes, mail can be deleted indoors, hold X to mark several items. The PC
  version's vanilla bug fixes (insect list, sapling neighbours, tree bugs, ...) and crash guards are in too. (C-stick
  camera stays PC-only.)
- The AP status line, toasts, tracker and version text sit inside the picture (the GameCube shows only the middle
  of its frame).
- GameCube client: Items and Checks tabs like the PC text client's (search; checks grouped with "N left of M" and a
  "Show checked" box), in the regular client window and in ArchipelagoLite's terminal client. A connection tab named
  after the system the game runs on ("Dolphin" in blue, "Wii" in amber, "Game" while looking) with the address,
  state, sync timings and a log of connection events (on a Wii also the loader's log every 30 s). It finds the game
  on a Wii even while Dolphin is open with another game. Writes Archipelago's usual log file
  (`logs/AnimalCrossingGCClient_<date>.txt`) and a diagnostics log (`logs/AnimalCrossingGCDiag_<date>.txt`: scene,
  acre, pause menu, controllers, weather, date, and where it stopped on a freeze or crash). Send both with freeze /
  softlock reports; setup guide "Reporting a freeze, crash or softlock".
- GameCube client: each sync sends all its writes in one go (two network round trips, was up to ~7) every 0.5 s
  (was 1 s), so checks and toasts arrive faster, especially on a Wii. A check the client read but never got to the
  server (client closed or crashed at that moment) is sent again once a new client connects.

### New options

- Radiosanity (new group, off): K.K. songs are items ("Radio: <song>") that go straight into your house's music
  list; playing a song for 2 seconds on a stereo at home is a check ("Aircheck: <song>"). Radiosanity Song Count
  (1-55, default all) picks a random subset; Radiosanity Aircheck (off) also counts songs playing in villagers'
  houses, out of logic. K.K. gives no songs from the subset, and your seed's songs can't be taken out of the stereo.
  The stereo's song grid shows the AP logo on owned songs you still need to listen to. New Music goal (% of the
  subset listened, default 85). Tracker line "Radio: listened / received / total".
- Traps / DeathLink (new group, all off): Trap Percent (0-80) of your items become traps (Bee, Gyroid Face, Resetti,
  Pitfall, Weed, Cockroach, Color), Trap Weights picks the kinds; Accumulate Resetti (on). A trap shows a toast with
  the sender and the trap name in red, and every trap but the (buzzing) Bee plays the villagers' worried sound. The
  Color Trap's tint is already there when you step outside (it used to appear once you could move). A
  birthday postpones a Resetti trap to the next load. DeathLink: a bee sting is your death ("<name> was stung by a
  bee"); a received death shows a toast and applies one trap by Death Link Trap Weights (at most 3 waiting).
  While Resetti can come as a trap (Resetti Traps in the seed, or a Resetti weight with DeathLink), Instant text
  doesn't skip his lectures. PC and GameCube / Wii.
- Beach Hint Percentage (default 10, 0 = off): now and then an AP Hint washes up on the town beach (3% of shells,
  one at a time) until that percent of your own locations has been hinted. Picking it up makes a real server hint
  for a random one of your unchecked, unhinted locations. Beach Hint Gives Letter (on): a letter from AP with the
  item and location also goes into your pocket letters. It can't be picked up while disconnected, with the letter
  on and no free pocket letter slot, or while the previous hint is still on its way ("can't" sound). AP only.
- Instant Goal Release (Goal group, off): the goal is sent as soon as every chosen goal is done, no K.K. show
  needed (no "go see K.K." letter; with Timesanity his hours are no longer required in logic).
- Shuffle Hourly Music (Town Generation, off): each hour in town plays a different hour's theme, fixed by the seed,
  with no theme at two hours; rain, snow and cherry blossom versions still apply. Offline: `hourly_music` in the
  offline json (24 numbers).
- Letter Paper `random_per_letter` (Town Generation): every letter from Archipelago uses a random one of the 64
  stationery papers instead of one paper picked for the seed.
- Arachnophobia (off, next to Turnips Never Spoil): spiders never spawn (town and island), and nothing needs one: no
  spider catch / donate checks, no spider donation item, no spider row on the Bugs page, tracker totals without it.
  The spiderweb shirt and the spider furniture stay. Also offline (`arachnophobia` in the offline json). (rc5)
- River Bridge (on): a useful "River Bridge" item takes the first filler slot. Until it arrives Tortimer never
  offers the third river bridge; with it he comes every day (any town size, never on Gulliver's day, not while one
  is waiting to be built) until you accept. Refusing moves him one spot upstream the next day, so you pick the
  place. Off, offline and older seeds: vanilla (weekly, full town). (rc5)
- New item group "Museum Items": `!hint Museum Items` hints a museum donation item you don't have yet, so the Museum
  goal's "any X%" doesn't need item names.

### Menus and gameplay (PC + GameCube)

- Pause menu "Goals" page in every AP seed: a Go mode checklist of what's left for each goal ("Register 98 more
  catalog items", "Pay off loan 2 of 5 (...)"), then "Listen to K.K." and "Done!" once the goal is sent. New
  "Other" page above it with tabs Furniture Set, Chess Set, Radio (two columns: locked / received / listened),
  Shells and Trees, each only when it applies; the separate Shells / Trees entries are gone from the AP list.
- Menus: L / R switch tabs from any row (Settings, Bugs / Fish months, Fossil seasons, Catalog pools, Other). PC:
  your L / R bindings (keyboard Q / E, pad triggers by default), PageUp / PageDown always.
- Mail: unread letters can be thrown away too, one at a time ("Throw Away", now also indoors) or marked with X for
  "Throw All Away", in pockets, the house mailbox and letters saved at the post office. Letters with a present are
  never thrown away (also fixes the post office offering "Throw Away" for a read letter with a present).
- Easier Critter Catch: banded dragonflies fly at half speed (as fast as common dragonflies) and stay in their acre
  (they used to fly out of it within seconds of you walking in).
- Settings > Overlay "Screen margin" (0-10%): moves the status line, tracker, messages and version in from the screen
  edges for TVs that cut them off (CRTs), and shrinks the full-page menus toward the middle to fit; corner marks show
  the edge while choosing. When the tracker would then cover the pause menu, the pause and AP lists sit further left.
- Title screen: the tracker box no longer shows "Waiting on save..." before a save is loaded.

### PC

- Settings > Audio: Music and Sound effects volume (0-100%, live) on top of Master volume. Music covers background
  music, K.K. and the stereo; Sound effects covers effects, ambience, gyroids and villager voices. NES games follow
  Master only. `music_volume` / `effects_volume` in `settings.ini`.
- Settings > Video > Textures has a help line, and the README a note: preloading a big texture pack (like the HD
  pack) can crash at startup on some graphics drivers; On Demand (the default) is safe.
- Crash reports from a crash during window / graphics setup include the OS and loaded libraries (they were empty);
  later reports also list the graphics driver libraries.
- A long connection status (bottom left; e.g. a long error) no longer runs into the version box: it stays on one
  line and scrolls sideways, pausing at each end.
- On widescreen PC windows, the tracker, toasts, connection status, seed and version use the actual screen edges
  instead of staying around the centered 4:3 pause menu. Runtime stays above the version.

### Fixes

- GameCube: changing the date (or saving) from the pause menu while a Gyroid Face trap was active deleted the
  tool in your hand. (rc4 hotfix)
- After closing the pause menu you could be stuck unable to move if a controller rested on a button (an analog
  trigger slightly pressed, or a drifting C-stick). Now only the buttons held when the menu closed are ignored, each
  until you let go of it. PC + GameCube.
- GameCube / Wii: the game could freeze (picture stops, music keeps playing) when walking into another acre (the
  wishing well overwrote part of the building next to it in memory).
- GameCube / Wii: sound came out with left and right swapped; sound commands (music changes, fades, effects) were
  sometimes lost.
- GameCube / Wii: every rainy day loaded sunny after a Date & Time change and the HRA never started after the intro
  skip; existing towns recover at their next date change.
- GameCube / Wii: picking up several AP tree or beach items quickly no longer loses a check; AP beach shells and
  tree items send their check when picked up (they went into the pockets); favors no longer fail right after you
  accept them under Timesanity.

### Since rc4

Arachnophobia is new (slot_data version 8: rc5 seeds need an rc5 client).
Instant text no longer skips Resetti's lectures while he can come as a trap. River Bridge is new (on by default; same
slot_data version 8).

### Since rc3

Radiosanity, Traps / DeathLink, Instant Goal Release, Letter Paper `random_per_letter`, the "Museum Items" group, the
Goals / Other pages, L / R tabs, unread mail deletion, slower banded dragonflies and the GC diagnostics log are new;
the four fixes above for pause-menu input, the acre freeze, swapped stereo and GC Date & Time weather / HRA too.
Also: beach hints can't lose a letter (second AP Hint blocked while the first is on its way) and an AP Hint that
found nothing no longer counts toward the total on GameCube; GameCube resends checks a closed client never sent;
the title tracker box waits for a save. GameCube / Wii need the rc4 patch and client together (mailbox version 7).

## 0.6.0

Same seeds and slot_data as 0.5.x. Saves from 0.5.x upgrade on first load; once played on 0.6.0 they no longer
load in older clients.

- AP text client, Checks tab: the "checks left" line also shows how much is done, e.g. "29 checks left of 336 (91.4%)".
- Fix (original game bug): a bagworm or spider hiding in a Christmas-lights tree or a fruit tree never came out
  when you shook it (the Hidden Bug Hints wiggle kept going). Shaking any tree now brings it out.
- Fix: Favorsanity broke when another player's goal collected one of your favor checks. A collected
  Favor 11 made the game count 11 favors done when only 8 were, so the tracker showed 10 / 10 and your next favor
  sent nothing (and caught up on the real gaps, 9 and 10, instead). Now a favor always sends the lowest unsent
  favor check in your open pools, whatever its number, and the tracker counts every checked favor (it can pass the
  open number when others collect ahead). Favors done while disconnected wait and go out on reconnect. Old saves
  carry over without losing favors. A red +N after the tracker's Favors line shows how many favor checks others
  checked ahead of yours (past the first unsent one).
- Fix: menus (pause menu and its AP pages, title menu, Settings) ignored your keybindings and always used the
  GameCube layout (A right, B bottom). They now confirm with your A and cancel with your B, and your movement /
  D-pad bindings move; arrows, Enter, Esc, the D-pad and Back / Start still work as before.
- AP tracker (top right): goals get their own section at the bottom, below the checks with a thin gray line between: Loan Goal (was Loans Paid,
  Statue goal), Museum Goal (was Museum), Catalog Goal, and new lines for Froggy Chair, Furniture Set and Chess Set
  (pieces in the house / needed, red X when every piece is placed but the basement isn't built). A goal line turns gold when that goal is done
  (same gold as the Bugs / Fish / Fossils / Furniture Set pages).
- ROM check: when a disc image is found but can't be used, the "Missing ROM" box now lists each file and why
  (not a GameCube image, wrong game / region with its game id, or a Dolphin .rvz / .wia / .gcz / NKit image that
  needs converting to ISO). The game now tries every image in the folders instead of giving up on the first, and
  only accepts the USA disc (GAFE01); other GameCube games and PAL / Japanese discs used to get further and fail later.
- Settings > Gameplay: the Easier critters help line now reads "Easier fish, calmer bugs, more bug spots" (it used
  to say bugs flee).
- Fix: a crash (or quiet memory damage) when coming back to town with a building model (Nook's, post office,
  museum, police box, igloo, tent, ...) placed outdoors nearby: its light-up state kept pointing at memory freed on
  leaving town.
- Easier Critter Catch: ladybugs, mantises, snails and butterflies now also spawn on tulips (before: pansies
  and cosmos only).
- Easier Critter Catch: bugs can also spawn in the outer 2 rows of an acre (vanilla never) on sides that face
  another town acre, except the side you walked in from and anywhere within 4 squares of you.
- Fix: with Critter Odds normalized or dynamic, the last fish of a spawn table could never spawn (its rolls came up
  empty instead), depending on which fish were wanted or locked. Seen with angelfish on October nights; any fish
  could be hit.
- Without OpenGL 3.3 (old GPU or driver, Windows' built-in GL 1.1) the game now shows a "Graphics error" box
  naming the GL version it found and how to switch to Vulkan (`renderer = 1` in `settings.ini`) instead of
  crashing. Other startup failures (window, GL context) also show a box instead of closing silently.
- The game now uses SDL3 instead of SDL2 (windows, input, audio). Windows builds ship `SDL3.dll` instead of
  `SDL2.dll`; an old `SDL2.dll` left over from updating in place is unused and can be deleted. Same Windows/GPU requirements as before.
- Gamepad face buttons now default to the Nintendo positions on every controller: A is the right button, B the
  bottom, X the top, Y the left (Xbox-style pads included). Settings shows face buttons by position (Bottom /
  Right / Left / Top) since labels differ per pad; the PC menus confirm with the right button too. In
  `keybindings.ini` the names `a` / `b` / `x` / `y` now mean the bottom / right / left / top button. An existing
  `keybindings.ini` with the old default face buttons is moved to the new ones once (custom face bindings are
  kept); the file now has a `Version` line. Only
  media/browser keys bound on the keyboard (Play, Mute, Calculator, ...) changed names in SDL3.
- Settings > Video "Precompile" (on by default, `precompile_shaders` in `settings.ini`): builds the shaders seen so
  far at startup, so new effects don't stutter the first time; off = build them when first used. Takes effect on
  restart. Vulkan remembers new ones in `vulkan_pipelines.bin` next to the game.
- Settings > Video "Renderer": OpenGL (default) or Vulkan. Vulkan is in development: it draws the game and its
  menus and NES games with render scale and MSAA like OpenGL, about as fast as OpenGL (prebuilt shaders for the
  game's usual effects), and the AP text client; it needs a restart (offered on the title screen, from the pause menu it
  waits for the next launch). If Vulkan can't start, the game uses OpenGL. Also `renderer` in `settings.ini` and
  `--renderer opengl|vulkan` for one run.
- Crash reports name the graphics card and driver on Vulkan too (line `gpu`, was `gl`; Vulkan used to say only
  "SDL_GPU vulkan").
- Vulkan: texture pack preloading (`preload_textures` 1 / 2 in `settings.ini`) works; it was skipped, so packs
  only loaded on demand.
- Timesanity: bugs now follow the time slots exactly. Day bugs (e.g. purple butterfly, longhorn beetle, common
  dragonfly) used to keep spawning at 4 PM, the first hour of Evening, and at 8 AM, the last hour of Morning, though
  the Bugs page and logic only list them for Day; those hours now spawn Evening / Morning bugs.
- Linux: Wayland is used when available, X11 otherwise.
- Tracker (top right): new Shells line (found / checks in owned months, all months without Timesanity / total).
  Catalog and Trees now show three numbers like the others: Catalog = in catalog / items of the open pools / all
  pool items (the Catalog goal moved to its own "Catalog Goal" line), Trees = sent / checks of fruit you have / total.
- Fix: with Instant text on, skipping a villager's page could show "¡¡¡¡¡¡" (looks like "iiii") instead of words the
  page fills in, e.g. your birthday and star sign. The fill now waits a frame for the villager to set them.
- Fix: `favor_pools: random` together with `favors_per_pool: random` (or one random and the other set) no longer
  fails generation when the two multiply past 100: the random one is re-rolled to fit (with both random,
  Favors per Pool). Two set numbers past 100 still give the error. Same for random Catalog Pools / Catalog Pool
  Size past the catalog's item count (set numbers still lower the pool size).
- `goal: random` leaves out goals whose Loansanity / Museumsanity / Catalogsanity is off (and never rolls no
  goal), instead of failing generation.
- Fix: pushing or pulling outdoor furniture can no longer carry you into another acre (it won't budge). Crossing
  that way left the new acre half loaded (e.g. houses missing). Pick the piece up and place it on the other side.
- New pause page AP > Fossils, like Bugs and Fish: every fossil under its series ("= Tricera Fossils =", ...),
  gray until found, white with a star for one check sent (or on display without fossil checks), gold for both.
  Progressive fossils: a series without its item shows "(Locked)". Season Locked: one season at a time (left/right,
  title like "< Autumn (Sep Oct Nov) >"),
  opening on the current one; a season with no owned month under Timesanity shows "Locked".
- Fix: with Normalized Time Travel, the May windsocks stayed up after changing the date away from May 1-5 (only a
  jump to May 6 took them down). They now come down on any date change that leaves May 1-5.

## 0.5.5

Same seeds, slot_data and saves as 0.5.4.

- New setting Map Divination (Settings > Gameplay, on by default): the acre bubble on the town map also shows a
  smile after residents who are home, "Dig Spots: N" for the buried things there (the crack marks: fossils, gyroids, things you buried), and "Walking:" with the
  villagers outdoors in that acre. The bubble grows downward to fit (it can run past the bottom of the map).
- New setting Window Size (Settings > Video): pick an exact windowed size (640x480 up to 3840x2160; sizes bigger than
  the desktop are left out). Applies right away; grayed out in fullscreen and borderless. A size from resizing the
  window by hand still works and shows as it is.
- Logic fix: without Tools in Pool the net, fishing rod and shovel come from Nook, so with Timesanity and shops
  keeping their hours, catching bugs and fish, digging up fossils, donating them and planting non-town fruit
  (Treesanity) now need a time slot when the shop is open. The Starting Tool is exempt. Before, a Morning-only start
  could expect bug catching with no way to buy a net.

## 0.5.4

0.5.3 seeds play the same (Global Storage off). Seeds from this apworld need this client; saves from it can't be
loaded by older clients.

- New option Global Storage (Game Options: off, indoors only (default) or anywhere): 200 extra item slots per player,
  in a new pause menu page "Storage" (pockets left, storage right, A moves an item across; the newest stored item is
  at the top, and the list jumps there when you store one). Opens in your own town wherever the inventory could
  open: inside buildings (houses, shops...), and outdoors too with "anywhere" (not on the island, not visiting
  another town, not during talk). No presents, quest items or turnips (turnips only with Turnips Never Spoil). Kept
  with the save's AP data, so a vanilla save doesn't have it. Works offline too (`global_storage` in the offline
  json: 0 off, 1 indoors only, 2 anywhere; missing = off).
- Outdoor furniture: in your own town, furniture in the item menu has a new "Place" next to "Drop". A placed
  piece shows as the real furniture instead of a leaf, in the spot you're looking at and facing you (like placing
  it indoors), pops up with the indoor bounce and dust once its leaf lands, blocks walking (already while the leaf falls; it's
  never placed where a villager stands), and B picks it back up
  as usual (it shrinks away with a puff and the indoor clean-up sound). The leaf of a placed piece lands silently,
  like indoors. 1x2 and 2x2 pieces work too; their extra spots hold
  a single sheet of paper so nothing else lands there, removed again when you pick the piece up. "Drop" still drops
  a leaf. Animated fish tanks and bug cases animate outdoors too, and about 110 pieces with their own behaviour work
  as well: clocks (showing the time), fireplaces and campfires, the train set, birdcage, hamster cage, insect cages,
  building models, Mario items, TVs, fans, statues and more, with their sounds. Pieces with a switch (TVs, train
  set, fan, lighthouse...) turn on and off with a tap of A (nothing in hand, standing or walking): you grab the piece like indoors and let go, and they stay that way
  across saves.
  Holding A on a placed piece and flicking the stick sideways turns it a quarter turn, like indoors (a 1x2 piece
  swings around the end you hold; it won't turn into something in the way). Holding the stick away from you pushes
  it one step at a time, toward you pulls it (you need room to step back), like indoors.
  Chairs, stools, sofas and the toilet can be sat on outdoors, like indoors: walk into the seat's front (stools
  from any side), with their sit and stand-up sounds.
  If Nook's store grows over a placed piece, the piece goes to the Lost & Found (or, if only a corner of it was
  in the way, stays behind as a normal leaf), like other dropped furniture.
  Drawers and wardrobes, stereos and instruments, the record player, NES games, mannequins, umbrellas and gyroids
  only have Drop. Not on the island or in another
  town. The save keeps the item as a normal leaf (plus the papers), so a vanilla game shows those; which ones are
  shown as furniture, and their facing, is kept with the save's AP data.
- Settings > Video > Render scale: new "Integer": the largest whole multiple of 640x480 that fits the window,
  shown 1:1 (never scaled, sharp) in the game's original 4:3 with black bars around it.
- F12 takes a screenshot: the full render resolution (no window bars, no AP text client) as a PNG in
  `screenshots/` next to the exe; a toast shows the file name once it's written.
- Menus: holding a direction now repeats (after 400 ms, then every 70 ms) in every pause menu page, the title
  menu and Settings. Timing in settings.ini [Input] (`menu_repeat_delay`, `menu_repeat_rate`, not in the menu).
- Timesanity: things that waited for minutes to pass on the frozen clock now count time played instead: beach
  shells wash up again every 10 minutes, balloon presents float by again, and the train passes through town.

- Pause menu: a small "Runtime h:mm:ss" box above the version (bottom right) shows how long you've been playing
  since launch (from entering your town; pause time counts). Storage now sits above Save.
- Settings > Gameplay > Less mail (off by default): no letters from Mom without a present, no HRA hint letters,
  no Nook's rare item ads, "new store" or sale day leaflets, no Crazy Redd's leaflets, and no letters from villagers
  who moved to another town. Mom's
  letters with a present, HRA score reports and everything else still arrive.
- Settings: leaving with unapplied changes now asks Apply / Discard / Keep editing (Apply selected), so you don't
  have to scroll down to Apply first.
- Timesanity: Nook's sells the two Christmas trees only Dec 18-24 instead of all of Dec 1-24. They take the first
  two furniture slots, so with December owned the smaller shops sold no other furniture. Without Timesanity
  unchanged.
- Hidden item hints: the sparkle over goods in Nook's starts higher, so it's visible over tall items like the stove
  and clothes (wallpaper and carpets unchanged). Around the totem poles, which hid every sparkle, they spread wider.
- Hidden bug hints: the ground over mole crickets and in front of pill bug rocks now churns: besides the
  dirt clod every second or so, more clods pop up around it three times a second, flying off at random angles
  and speeds (close by). The pill bug's clods come up right at the rock's edge instead of well in front of it.
- Catalogsanity: checks another player collects or releases now go into your catalog too, like caught fish and
  bugs already did: the Catalog page and tracker count them, Nook stops offering them as new items, they no longer
  sparkle, and they count toward the Catalog goal. Also items whose check another player of your town already sent.
- `--debug` writes its files (debug_log.txt and the probes) into a new `logs` folder next to the exe, and adds a fog
  probe (fog_probe.txt). Crash reports stay where they were.
- Offline json without a `shops_always_open` key now means off, like the apworld default (was on).
- Fixed the scene briefly getting brighter during some camera moves (most visible in the evening, e.g. after
  reeling in): fog was switched off whenever the camera zoomed, not only when turned with the C-stick.

## 0.5.3

- Furniture Set goal: new set Instruments (15 pieces: folk, country and rock guitar, ivory and ebony piano,
  violin, bass, cello, harp, biwa lute, vibraphone, taiko, conga, timpano and djimbe drum). Random can pick it.
  Seeds from this version need a 0.5.3 client.
- Catalogsanity: asking for more catalog items than there are (Catalog Pools x Catalog Pool Size, fewer with the
  Furniture Set / Chess Set goals) now lowers the pool size to fit instead of failing generation.
- Settings > Gameplay > Bite sound (off by default): a small sound each time a fish nibbles the bobber and a splash
  when it (or trash) pulls the bobber under, so you can hear when to press A.
- No cockroaches, No fishing trash, Easier critter catch, Hidden bug hints, Hidden item hints and Short shop talk
  are game settings now (Settings > Gameplay, for all your saves; same defaults), no longer per-seed options. Their
  yaml options are still accepted but ignored (now in a collapsed "Deprecated" group, default off), and a save's old
  Settings > AP values for them don't carry over.
- Settings > Gameplay shows a line at the bottom saying what the selected setting does, like the AP tab.
- Controllers: every connected controller is read at once (buttons from any, sticks from whichever is pushed
  furthest). Fixes adapters that show up as several controllers, like the Mayflash GameCube adapter in PC mode
  (one per port), where the game could read an empty port and ignore the real controller.
- Settings > Gameplay > Shop upgrade now defaults to Singleplayer (Nookington's without a shopper from another
  town) for new settings files; an existing settings.ini keeps its value. Plant vision shows On / Off like the rest.

## 0.5.2

- New option Treesanity (own group, off by default) with Tree Checks per Fruit (1-20, default 3): a bearing
  fruit tree shows and drops AP items in place of its fruit while that fruit has checks left (up to 3 per harvest,
  real fruit for the rest; the AP logo on the ground, picked up like the AP shells). The 4 fruit your town doesn't
  grow are progression items (Fruit Filler or not): plant one to grow its trees (with Tools in Pool, logic also
  wants the shovel for that). Pause > AP > Trees shows found /
  total per fruit, the tracker a "Trees" line. Fruit from presents, villagers, letters, mom, Wisp and passwords is
  only fruit you've received (or your town's). Seeds from this version need a 0.5.2 client.
- Nook's plain sapling slots sometimes sell fruit you have: with Treesanity, one slot always sells a fruit that
  still has tree checks while there is one; otherwise (also without Treesanity, and offline) each slot is 33% a
  fruit you have.
- Settings > Gameplay > Instant text (off by default): pressing A or B while text is still appearing shows
  the rest of the page at once (skips its pauses and the voice).
- Normalized Time Travel: a date change grew trees, flowers and weeds two days' worth when it landed after
  6 AM; now one, like the day it counts as.
- Fixed an original game bug: a sapling on the bottom row of an acre could die because of a tree in a
  different acre.
- Settings > Gameplay > Plant vision (off by default): on the empty ground within 2 squares of you, a faint red
  X marks where a planted sapling would die (the ground kills it, almost half the town does, or a tree right next to
  it would) and a yellow ! where it would never grow past a small tree. The marks fade in and out as you walk.

## 0.5.1

- New option Fruit Filler (on by default): one of each fruit your town doesn't grow is in the pool (useful
  items, in filler slots after Extra Bells), mailed with the sender's name. Seeds from this version need a 0.5.1 client (an older one refuses them).
- AP text client: while the pause menu is open, an "AP" box in the top left corner opens a text client window
  (move, resize, close back to the box): every server message in AP's colours (last 3000 lines), a line for chat
  and server commands (!hint, !help, ...), the connection status and a size control. Keys go to it only while
  its text line is active; Esc still closes the menu. Remembers its place and size (ap_ui.ini). Settings > Video >
  AP text client turns it off. Not shown in offline mode. Its font covers Latin (incl. Vietnamese), Greek,
  Cyrillic and common symbols (♀ ♂ ★ ♪ arrows ...); no Chinese / Japanese / Korean yet.
  Log filters (Everyone: other players' item and hint messages; Chat; System), right-click a line to copy it,
  Up/Down for lines you sent before, and a list of your game's item / location names while typing !hint or
  !hint_location (Tab or click to take one). Your own chat and commands stand out (name magenta, text orange).
  When the game window gets smaller, the text client window shrinks to fit in it.
  Tabs: Hints (your hints as a table, sorted by status, which you can change for your own items), Items (everything
  you received, searchable), Checks (your missing checks by kind, searchable, optionally with the checked ones).
- Universal Tracker on a 0.5.0 seed tracks it as generated: Fruit Filler off, Extra Bells 6 (0.5.0 seeds
  don't record either). Old seeds are upgraded to the current format when loaded, the same way in the tracker and
  the client.
- Simpler default game for new players: Goal is Statue only, Timesanity / Catalogsanity / Shellsanity / Tools in
  Pool / Fossil Loans / Shops Always Open are off, and favors come in 3 pools x 5 (was 5 x 3). About 135 checks
  instead of 246. The old defaults are the new example yaml docs/example_yamls/expert.yaml. A yaml that leaves
  any of these out now gets the new default: set them explicitly to keep the old game. Seeds already generated
  are not affected.
- Version (bottom right of the title / pause screen): a seed from another compatible apworld version is no longer
  shown as an error: white version with the seed's in gray, e.g. v0.5.1 (0.5.0). Red only for seeds from before
  0.5.0, which this client can't play correctly. Green still means the versions match.
- Title screen menu: "Options" is now "Settings", the same name as in the pause menu and the docs.
- Letter Paper defaults to random (was airmail paper).
- Letter Sender and Loan Letter Text default to empty (the yaml / options page show a blank field); empty still
  means "Archipelago" and the usual loan letter.
- Option descriptions reworded (shorter).
- Options page: Goal and Catalog Sources list their entries in the same order as their descriptions (were
  alphabetical).

## 0.5.0

Breaking (the last one: see Compatibility above): 0.4.0 yamls need these changes.
- Filler Bells Percent is now Loan Credit Percent (yaml `filler_bells_percent` -> `loan_credit_percent`).
- Shellsanity is now a toggle (on by default) in its own group under Favorsanity, with the checks per month in
  the new Beach Checks per Month (1-20, default 3; yaml `shellsanity: 5` -> `beach_checks_per_month: 5`,
  `shellsanity: 0` -> `shellsanity: false`).
- Museum names now use the game's spelling (lowercase but proper nouns), like every other game item: "Museum:
  tricera skull", "Catch bass", "Donate T-rex tail", "Dig up amber" (were "Museum: Tricera Skull", "Catch Bass",
  ...). Yamls naming them (start inventory, local items, excluded locations, ...) need the new spelling.
- Item names: the school desk, bus stop and spring medal you can actually get now have the plain names ("Catalog:
  school desk", was "Catalog: school desk (0x3208)"); the game's unobtainable copies are "school desk (unused)",
  "bus stop (unused)", "spring medal (unused)", "fall medal (unused)" and "scary painting (unused)".
- Item names: no more id numbers in names ("axe (0x223d)" etc.): worn axe 1-7, design umbrella 1-8, golden
  net/axe/shovel/rod present, exercise card (1 stamp)-(12 stamps), spirit x2-x5, organizer (diary), NES grab bag,
  Legend of Zelda (Disk System). The bass instrument is "bass (instrument)" (was "bass (furniture)"), the bass
  fish model "bass (furniture)" like the other fish models.
- New option Favorsanity (on by default) in a new "Favorsanity" group with Favor Pools and Favors per Pool, above
  Loansanity. Favor Pools now starts at 1: use `favorsanity: false` instead of `favor_pools: 0`.

- First run creates `ap_config.ini` next to the game. A missing, unfilled or broken config (or offline json) no
  longer stops the game with an error box: the title screen status says what to fix (`EDIT ap_config.ini: fill in
  host and slotname`, `... offline: file not found`, ...). Spaces around `=` now work (`host = ...`).
- New option Fossil Loans (Loansanity group, on by default): the loans after the first (Medium, Basement, Large,
  Upper) and the Statue goal also expect the shovel (with Tools in Pool) and one dinosaur fossil item (with
  Progressive fossils; Single Fossils doesn't count), so you can dig fossils to sell. Off = as before.
- Fix (Timesanity): Nook's store never renovated (no leaflet, no closing) while the clock was frozen in the Morning
  slot or at 9:00. The renovation is now scheduled whatever the hour.
- New installs: Borderless acres is off and Mr. Resetti is disabled by default (Settings > Gameplay; an existing
  settings.ini keeps its values). Settings > AP: "Easier catching" is now "Easier critters".
- Settings > AP can be used from the title screen as soon as the slot connects (or the offline json loads), not
  only after Start. Until then the AP tab is shown grayed out instead of hidden.
- Critter Odds / Fossil Odds Dynamic: wanted bugs, fish and fossils are 6 times as likely (was 4). Normalized and
  Dynamic: in the river's lake acre the lake-only fish (giant catfish, brook trout) get 3/4 of the spawns, at the
  waterfall the large char does (they were competing with every river fish there).
- Critter Odds Normalized / Dynamic: an acre without a bug now spawns one at least half the time (vanilla winter
  17%, spring nights about 20%, November 15-22%); busier times unchanged.
- Fix: butterflies (any kind, purple ones on top of their tree) could get stuck circling one spot forever.
- Fix: in rain, splashes on the ground could be drawn as another model for a frame (Linux: Nook's fruit stands
  flying across the title screen).
- Versions: a seed made for a newer client is refused with "Seed needs a newer client" (update the game), and a
  save written by a newer version stops the game with a message before it's touched. Older seeds, yamls and saves
  keep working from here on.
- Offline json: a value out of range (or of the wrong type) now falls back to that option's default with a log
  line, instead of wrapping to another value (`house: 5` was the top-right house) or going through unchecked.
  `true` / `false` work for on/off options.
- New option Extra Bells (Matters of Money, x10,000 Bells, 0-100, default 6): real Bells on top of the Bell
  Credits, as 10,000 and 30,000 Bell bags (10,000 three times as likely), mailed to you with
  "<player> sent you some Bells!". They take filler slots before the Bell Credits; with too few slots you get as
  close as fits and no credits.
- New goals Furniture Set and Chess Set (off by default; option Furniture Set in Goals, random by default, picks
  one of 11 ten-piece series: Exotic, Lovely, Classic, Ranch, Cabana, Blue, Modern, Regal, Green, Cabin, Kiddie).
  Furniture Set: every piece of the series somewhere in your house. Chess Set: a full board's pieces (8 pawns,
  2 rooks/knights/bishops, queen, king per colour). Each piece (one per kind for chess) is an item, mailed to you
  ("<player> sent you some furniture!"); before it arrives no shop, Redd, raffle, Wisp, villager, password or prize
  gives it. Their pieces leave the Catalogsanity pool (Catalog Pools x Size max drops to match). Both need the
  basement (2nd Progressive House with Loansanity) and an open-shop slot in logic (to re-order lost pieces).
- Pause menu: Catalog, Bugs, Fish and Shells moved into a new "AP" page, right under Resume (greyed until a save
  is loaded), with a Back entry at its bottom.
- New AP pages "Furniture Set" and "Chess Set" (only with their goal): every piece, gray until received, white +
  star once received, gold + key once in your house (live, also while inside). Chess shows "in house / needed" per
  piece. The status line says when every piece is in (and asks for the basement if it's missing).
- Logic fix: with Tools in Pool, the Mole Cricket and Pill Bug also need the shovel (the shovel is progression
  whenever bug checks exist).
- Loansanity: with a loan paid off but the next Progressive House not here yet, Nook greets you with "I'm still
  waiting on the building permit" instead of his plain greeting (sale days keep the sale greeting).
- Museumsanity without the Museum goal: no museum donation items in the pool any more (more filler instead), and
  the museum works as in vanilla: your donations fill it, Blathers takes anything not on display yet, and each
  donation still sends its donate check (also for things donated while disconnected or by another player in town).
  With the Museum goal nothing changes.
- New QoL option Shop Never Sells Out (off by default, also in Settings > AP as "Never sells out"): things you buy
  in Nook's shop stay on the shelf. Grab bags still sell out. A mannequin you tried clothes on gets its outfit back
  after the buy.
- Offline: the json's readme and the setup guide say which options are only read on a save's first load (the
  Settings > AP ones) and which always follow the file.
- Docs: README settings and command line brought up to date (Render scale, no Resolution, debug-only
  `--time` / `--date`), offline mode links the setup guide; game info covers Fossil Loans, the AP pause page,
  Hidden Item Hints, the Extra Bells default (60,000) and a new "Updating" section.
- Example yamls moved to `docs/example_yamls/` (linked from the game info page) and checked by the tests.
- Options page: new "Matters of Money" group (loan amounts, Loan Credit Percent; they apply without Loansanity
  too), above Loansanity.
- Options page: new "Goal" group with Goal, Museum Goal Percent and Catalog Goal Percent (moved out of the
  Museumsanity / Catalogsanity groups; yaml keys unchanged).
- Clearer generation error when no check is doable at the start (names Availability All / Starting Tool for
  museum checks, Shops Always Open for a Morning start).
- New Settings > Video > Render scale (Auto by default; 1x-6x; Window): the game draws at a whole multiple of
  480 lines and is scaled down to the window. 2D elements (text boxes, menus) now have even pixel sizes and no
  single-pixel holes, also with texture filtering off; 3D gets supersampled. Window is the old behaviour (drawn
  at the window size).
- MSAA is off by default (Auto already smooths edges) and now applies right away, no restart. An existing
  `settings.ini` keeps its value.
- Menu backgrounds and screen transitions grab the screen on the GPU (no CPU readback stall).
- Settings > Video: no more Resolution row (and no "Keep this resolution?" prompt). Fullscreen always uses the
  desktop resolution, Borderless fills the screen, and in Windowed the game remembers the size you drag the window
  to (`window_width` / `window_height` in `settings.ini`, default 640x480). Render scale is the quality setting.
- Tool letters break the line after the sender's name ("<player>\nsent your fishing rod!"), like the Bells and
  furniture letters.

## 0.4.0

Breaking: 0.3 seeds and yamls don't carry over.
- Fossil Spawns is now two options, Fossil Availability and Fossil Odds (yaml key `fossil_spawns` is gone).
- Favorsanity is now Favor Pools x Favors per Pool (yaml key `favorsanity` is gone), with Progressive Favor Pool items.
- Critter Spawns is now Critter Odds (yaml key `critter_spawns` -> `critter_odds`).
- New defaults: Fossil Availability Progressive (8 new items), Fish Availability Progressive (5 new items),
  Bug Availability Progressive (5 new items),
  Shellsanity 3, Critter Odds Dynamic, loans 15k / 45k / 30k / 60k / 80k (were 10k / 30k / 20k / 40k / 50k),
  Filler Bells Percent 70 (was 80).
- New option Bug Availability (with Museumsanity bug checks; Progressive by default): a bug only spawns once you
  have its item: "Tree Bugs" (cicadas, Bagworm, Spider, Purple Butterfly, Bee), "Beetles", "Flower Bugs"
  (butterflies, ladybugs, Mantis, Snail), "Ground Bugs" (crickets, Grasshopper, locusts, Mole Cricket, Pill Bug,
  Ant, Cockroach) and "Flying Bugs" (dragonflies, Mosquito, Firefly, Pond Skater). No bee trees until Tree Bugs.
  The pause menu Bugs page splits the bugs by these items ("(Locked)" under a missing one). Island unchanged.
- New QoL option Hidden Bug Hints (on by default, also in Settings > AP): about once a second a small dirt clod pops
  up where a mole cricket is buried or in front of a rock with a pill bug under it, and a tree with a bagworm or
  spider in it does the gentle bump wiggle (no sound, about every 1.3 s). Only near you. Bee trees show their hive
  behind the leaves.
- New QoL option Hidden Item Hints (on by default, also in Settings > AP, right under Hidden Bug Hints): the day's
  money rock twinkles (small sparkle about once a second) when you're near, and so do the leaves of trees with
  furniture, a present or the golden shovel in them (not the 100 Bell trees). With Catalogsanity, goods in Nook's
  shop that would send a catalog check (open pool, not in your catalog yet) sparkle too.
- Easier Critter Catch: running near fish no longer scares them (tools, the bobber landing on them and the rest
  still do).
- Easier Critter Catch: sea fish face the beach while idling (they faced out to sea, against the sea's flow).
- Easier Critter Catch: bees chase you at half speed (they still sting on contact).
- Easier Critter Catch: purple butterflies fly as low as the other butterflies (they kept their height over the
  tree tops, out of net reach).
- No Weeds, Easier Critter Catch and Turnips Never Spoil are now on by default.
- Bugs and Fish pause pages: small gray text in the bottom corners shows the acre score (left) and the town rating
  (0-6) with the bug/fish spawn rate it gives (right; 50% at rating 0 up to 100% from rating 3). Updates once a day.
- Stacked toasts sit closer together (1 px gap, was 2).
- Fish Availability x Dynamic Critter Odds: fish whose pass you don't have no longer get the "wanted" boost, so
  rivers don't fill up with empty rolls late in a pass (island unchanged).
- Menus: after marking an item or letter with X, keep holding X for a quarter second and move the cursor to mark
  (or unmark, if the first press unmarked) every slot you pass over. Works wherever X marks (selling, mail, ...). A page-turn sound plays when the
  hold is ready.
- New QoL option Short Shop Talk (off by default, also in Settings > AP): Tom Nook skips the sales talk when you
  buy (price and "would you like it?" only, shorter try-on / show offers for clothes, carpets and wallpaper) and
  gives raffle tickets without talking about them. Buying a net, axe, shovel, rod or signboard skips the how-to-use talk. After trying on / seeing an item (or not), he doesn't name it
  again: just "The price is ... Bells. Would you like it?"
  Catalog orders are shorter too: one line each for the catalog intro, the item and price, and every answer (ordered,
  not enough Bells, can't order, order sheet full, ...), then the menu.
- Tracker: with Bug / Fish Availability Progressive, the Bugs / Fish lines read sent / open / total checks (open =
  bugs or fish whose item you have and, with Timesanity, that can be caught in a month and time slot you own),
  like Fossils.
- Title screen: the Start / Options / Quit menu shows up about a second sooner after the logo settles and fades
  in over 0.2 s (it takes input once fully shown).
- Pause menu Bugs / Fish pages: "x / y caught" is now "x / y found" (it also counts donated ones).
- Pause menu Shells page: with Timesanity, months you don't have show "(Locked)" in place of the name, with no count.
- Pause menu: the cursor stays on its entry when Catalog/Shells appear while paused, and "No" on Quit returns to
  Quit Game instead of Resume.
- Config: an empty `offline=` line in ap_config.ini now shows the malformed-config error instead of trying
  to connect to an empty host.
- Client: if the server comes back with a different seed under the same slot name, the client refuses to
  connect (status line says why) instead of sending checks you made while disconnected into the new room.
- Saves: the town save and its AP data (`ap_state.ini`) are now saved together: if writing the AP data fails,
  neither changes (before, the town could be saved without its AP data), and their `.bak1`-`.bak3` backups
  always belong to the same save.
- Saves: a leftover `ap_state.ini` (save file deleted, sidecar kept) no longer carries into the new town.
- Client: slot_data the client can't read (e.g. a mismatched apworld) now shows an error on the status line
  and in the AP log instead of sitting on CONNECTED with Start blocked.
- Player name: an empty Player Name with a slot name of no plain (ASCII) characters now gives "-" instead of a
  blank name, which broke every "is this you" check (no AP checks or items at all).
- Bell Credits: with few filler Bells per item, Large (then Modest) Bell Credits are left out of the pool, so a
  Small one is worth at least 100 Bells while that's possible; below that its exact share (never 0 Bells, which
  happened at low percents). Filler Bells Percent minimum is now 1.
- Generation: options where no check can be done at the start (e.g. only tool-gated museum checks without a
  starting tool, or only shop checks with a Morning start under Timesanity) now stop with a clear options error
  instead of a FillError.
- Game info: a picture of the faces and starting shirts with their option keys.
- Setup guide: connect the Archipelago Text Client to the same slot for the full message log, chat and
  `!hint`. The `licenses` folder now includes
  SDL2's licence.
- Item links (sharing items between players in a multiworld) no longer crash generation.
- Offline mode: options left out of the json now use the apworld defaults (intro skip, no cockroaches, shops
  always open, more favors, Dynamic Critter Odds, loans 15k / 45k / 30k / 60k / 80k). The example json uses
  Dynamic Critter Odds.
- New option Coconuts Wash Up (on by default, offline too): about 2% of town beach shells are coconuts
  (roughly one per two to three full beach walks). Plant them on the beach row to grow palm trees.
- Favorsanity is now gated by pools: Favor Pools (default 5, 0 = off) x Favors per Pool (default 3). The first pool
  is open; each Progressive Favor Pool item opens the next. Favors done while every open pool is used up still
  count and send their checks once the next pool opens. The tracker's Favors line reads sent / open / total.
- Shellsanity beach item: new hand-drawn texture (`pc/res/ap_shell.png`): six round orbs in a ring around a hole.
- Instant fossils: the "Dig Up" check is sent when the "You got" message shows, not as the shovel starts to dig.
  Toasts have a small gap between them, fade in (0.1 s) and out (0.5 s), and the ones below slide up when one goes.
- Overlay boxes (tracker, toasts, connection status, seed) and the title menu box have rounded corners; overlay
  text has a bit more room left and right.
- New Settings > AP tab (once a town is loaded): the Quality of Life options, plus Normalized Time Travel, Critter
  Odds, Fossil Odds, New Item Chance and Shellsanity Item Chance, can be changed in game. The yaml (or offline json)
  only sets their starting values: the first load of a save writes them to `ap_settings.ini` in its save folder,
  and from then on that file is used, whatever the server sends. Shops Always Open and Turnips Never Spoil change
  the logic, so they stay fixed and moved out of Quality of Life into the main options.
- Fix: with Normalized Time Travel, a date change a month or more after the last forced move-out no longer
  writes an invalid move-out date into the save (forced move-outs in a full town could stop or misbehave).
- Normalized Time Travel: villagers no longer greet you with "long time no see" after a date jump (each jump
  counts as one day since you last talked; days you really skipped talking to them still count).
- Normalized Time Travel: Nook's renovation countdown also counts a date change as one day. Before, going back
  in time cancelled a pending renovation and the game started a new 2-day countdown from the new date.
- Critter Odds (was Critter Spawns) now defaults to Dynamic (was Normalized), offline too.
- New option Fish Availability (with Museumsanity fish checks; Progressive by default): a fish only spawns once you
  have one of its items: Small / Medium / Large River Fish (river, waterfall and river mouth, by the size of its
  shadow), Pond Fish (ponds and the fish that live only in the river's lake) or Sea Fish. A locked fish's spot just
  stays empty. The fishing tourney needs the river items for its basses. The pause menu Fish page splits the fish by
  these items ("(Locked)" under a missing one). Critter Spawns is renamed Critter Odds (bugs and fish together).
- Fossil Spawns is now two options. Fossil Availability (which fossils can come out): All, Season Locked, or
  Progressive (the new default): each dinosaur series (Tricera, T-rex, Apato, Stego, Ptera, Plesio, Mammoth)
  only digs up once you have its item ("T-rex Fossils", ...); "Single Fossils" opens Amber, Dinosaur Track,
  Ammonite, Dinosaur Egg and Trilobite. No fossils are buried until you have one of these items. Progressive needs Fossil Checks; without them (and offline) it's All. Fossil Odds
  (how likely each available fossil is): Vanilla (the game's), Normalized or Dynamic (default). Any mix works,
  e.g. Season Locked with Dynamic odds. With Progressive the tracker's Fossils line reads sent / open / total checks.
- New option Shellsanity (checks per month, 0-20, default 3, 0 = off): Archipelago items (with the AP logo)
  sometimes wash up on the town beach in place of shells. Picking one up sends a check for that month.
  Shellsanity Item Chance (default 20%) is the chance per shell. They never go into your pockets. They are named
  "AP Shell Jan" through "AP Shell Dec". The pause menu has a Shells page with the checks found per month.
- Pause menu Save (outdoors in your own town, like Date & Time): saves and loads again, like changing the date
  without the date change, then shows "Game saved". You start again outside your house.
- New option No Fishing Trash (on by default, offline too): fishing never hooks an empty can, boot or old tire.
- New option Skip HRA Talk (on by default, offline too): Tom Nook never stops you in his shop to talk about the
  Happy Room Academy; the Academy starts judging your house the day after you move in.
- New option Easier Critter Catch (off by default, offline too): one more second to press A once a fish bites,
  and bugs take twice as long to notice you moving near them. Tree shakes and net swings still scare them.
- Tracker: the Fossils / Bugs / Fish lines count the museum checks you have sent (find and donate) out of
  that category's checks, instead of the donation items received. The Museum line still counts received items.
- Catalogsanity: no catalog pool is open at the start any more; the first Progressive Catalog Pool opens pool 1
  (one Progressive Catalog Pool per pool). Add one to start_inventory to start with pool 1 open. Catalog checks
  can't be the only checks (needs Loansanity or Favorsanity).
- Setup guide: use the Archipelago Text Client next to the game for the message log, chat and hints.
- Licence texts for glad, fixNES and SDL2 (Windows) are now shipped in `licenses/`.

## 0.3.0

- Universal Tracker support: the tracker rebuilds the seed from its slot data (no yaml needed), so catalog pools,
  options and the museum goal match the real seed. Older seeds track with default values for anything missing.
- A letter arrives once all your goals are done, telling you to listen to K.K. Slider on a Saturday night to
  finish the game (once per town).
- New defaults: loans 10k / 30k / 20k / 40k / 50k (were 5k / 10k / 10k / 20k / 30k), Filler Bells Percent 80
  (was 50), New Item Chance 50 (was 75), Museum Goal Percent 65 (was 70). Option descriptions reworded.
- Native Linux build (`-linux.tar.gz`): 32-bit, needs glibc 2.36+ and the 32-bit OpenGL driver (Steam
  installs it). Crash reports (`crash_*.txt` + error box) work on Linux too. The window has the game icon;
  on Wayland, run `install-desktop-entry.sh` once to get the icon in the taskbar/launcher.
- Linux: fixed the in-game clock jumping back 7.6 minutes every 7.6 minutes of play. Windows had the same bug
  after 12.6 hours.
- Linux: saves now use the same layout as Windows, so saves can be copied between them (Windows saves used
  to crash the Linux build on load). Saves made by earlier Linux builds no longer load.
- First boot shows the red Nintendo logo again instead of a silent black wait (and starts about 2.5 s faster).
- The window is black during startup instead of showing garbage on some graphics cards.
- Pause submenus (Catalog, Bugs, Fish, Date & Time, Settings, ...) no longer show the connection status, seed
  or version over the page, like the mini tracker.
- No audio output device no longer leaves the game stuck on a black screen: it runs silently instead.
- Pause menu: the main page is now vertically centered (it sat low on the screen).
- Fossil Spawns Dynamic: every fossil now starts equally likely (was the game's odds, where each single
  fossil is 4x as likely as a dinosaur part); missing ones are still 4x as likely. About 43 digs for all 25 (was 55).
- New goal Froggy Chair: get the froggy chair into your catalog, any way you can (no logic).
- Museum goal: only the donation items it needs (Museum Goal Percent) are progression, picked at random; the
  rest are useful. Every donation item you receive still counts toward the goal in game. Museum Goal Percent
  now defaults to 70 (was 85).
- Shops Always Open is now on by default (with Timesanity, a Morning start had no open shop: no catalog or
  loan checks at the start). Catalog Pools / Catalog Pool Size default to 5 x 15 (were 10 x 10): a bigger
  first pool and no long chain of small pools at the end.
- New goal Catalog (not on by default, needs Catalogsanity): get Catalog Goal Percent (new option, 85) of the
  Catalogsanity items into your catalog; only items of unlocked pools count. The mini tracker shows
  Catalog (have / needed) under Catalog Pools.
- (In progress: checks are sent, but items still come from the game's normal luck.) New option Catalogsanity (on): catalog
  items split into Catalog Pools (10) of Catalog Pool Size (10); getting a pool item into your catalog is a check.
  Pool 1 is open, each Progressive Catalog Pool unlocks the next. The froggy chair is never in a pool. With
  Timesanity (and Shops Always Open off) these checks need Day, Evening or Night Hours. New Item Chance (75)
  is for the client's item picker (not used yet). An item of an open pool already in your catalog is sent as soon as
  its pool opens. Offline: off. Nook's daily stock now offers items you still need from open pools (New Item
  Chance per slot; the rare slot always when one is left); every other random item in the game (trees, favors,
  dump, ...) no longer gives pool items you haven't got, and ignores the old rarity odds. New Item Chance is now 5-100 (0 left most checks unreachable). Diaries and stationery
  are not part of Catalogsanity (diaries: only Nookway and up sells them; stationery: reading any letter adds its
  paper to your catalog), nor is the inventory background shirt: at most 575 checks.
  New option Catalog Sources (all on): Favors, Trades, Lost and Found (daily item), Dump, Letters (reply presents
  and letter-quality rewards), Trees, Presents (tree and balloon), Grab Bags, Wisp can also give items you still
  need (New Item Chance; presents, grab bags and the best letter rewards always when one is left; Wisp always).
  Turned off they never do. Wisp never hands out pool items you can't check yet.
  Passwords for catalog items you still need are invalid, and villagers never hand over one from their house
  or off their back (favors, trades): they give another item of the same kind instead.
  The mini tracker shows Catalog Pools (open / total) when Catalogsanity is on.
  New pause menu page Catalog (Catalogsanity on): page through the pools with left/right, scroll with up/down;
  items you have are starred and bright, the rest dim. Locked pools don't show their items.
- New pause menu pages Bugs and Fish (always there, need a loaded save): left/right picks the month (opens on the
  current one), up/down scrolls. Each line is a species catchable that month: name, time slots (Mn Dy Ev Ni),
  the days (fish only, when it's only in one half of the month or the halves differ), and a droplet (rain only) or
  sun (not in rain). Gray = you have neither, white with a star = one, gold = both: catch + donate checks sent with
  Museumsanity (one check mode: that check = white), else in your journal + in the museum. Months you don't own
  under Timesanity show "Locked".
- Options Creator: options inside each section now show in the same order as on the website (e.g. the
  Loansanity checkbox above the loan amounts).
- New option Nook Store Upgrades (AP only; offline stays vanilla): Progressive (default, 3 Progressive Nook Store
  items, useful), Sales (total Bells spent, default 15k/40k/75k, Vanilla preset 25k/90k/240k) or Catalog
  (catalog entries of the current player, default 30/70/120; the bug/fish journal doesn't count). Nookington's
  never needs a visitor. The usual 2-day renovation stays, one level at a time. Its options have their own "Nook's Cranny"
  section (after Museumsanity).
- Crash reports: on a crash the game writes `crash_<date>_<time>.txt` next to the exe (exception,
  stack, last scene/date/weather/player position, recent scene changes with free game heap, loaded
  modules, recent AP log) and shows an error box asking to send it. `--crash-test` crashes on
  purpose to check it. Decode with `tools/ap/crash_decode/crash_decode.py`.
- Critter Spawns Dynamic now starts from Normalized odds (was vanilla odds), then makes wanted bugs
  and fish 4 times as likely. In simulation on the spawn tables it fills a month's list about twice
  as fast as Normalized or the old Dynamic (rare fish no longer stay rare).
- Loan amount options: a dropdown with Default and Vanilla presets plus a custom slider (YAML also
  takes `default` / `vanilla`). The maximum is now 999,999 (was 9,999,999) so the slider is usable.
- Fixed three original-game memory bugs (PC build only): the insect spawn list overflowing in early
  August during the day, the fish spawn water check reading past the acre's data, and a looping-sound
  slot counter writing past its array.

## 0.2.2

- Player docs: setup guide (`docs/setup_en.md`) and game info page (`docs/game_info_en.md`, with
  the fossil season table), linked from the README.
- Logic: with Turnips Never Spoil and Timesanity on, the ant needs October (candy is its only
  source then) and, unless Shops Always Open, Day, Evening or Night Hours to buy it.
- Logic: with Timesanity on and Shops Always Open off, the Snail needs Day, Evening or Night Hours.
  It spawns on flowers, new towns have none, and only Nook sells seeds (closed in Morning).
- Weather is fixed per date (vanilla odds; the roll comes from the town and the date, not the
  RNG), and the Date & Time page shows the picked date's weather (today: the actual weather) as a
  colored symbol after the weekday: sun, raindrop (plus lightning for thunderstorms) or snowman.
- The mini tracker hides while a pause submenu (Settings, Date & Time, Quit) is open.
- It always rains on the 13th from February to November (vanilla never rains in January or
  December). Logic: the Coelacanth no longer counts December (it can't rain then), which made a
  December-only Coelacanth unwinnable.
- New QoL option Villagers Never Sleep (off by default, also offline): when a villager would sleep,
  they stay awake at home instead, so their door opens and favors can be handed in at any hour.

## 0.2.1

- Fossil Spawns now defaults to Dynamic (was Season Locked); Season Locked is opt-in.
- Logic: with Timesanity on and Shops Always Open off, loan checks need Day, Evening or Night
  Hours. In Morning only Nook 'n' Go is ever open (from 7), so a Morning-only start couldn't sell
  for bells.
- Mini tracker shows unlocked months (`JFMAMJJASOND`), time slots (`Mn Dy Ev Ni`) with
  Timesanity, and tools (`Nt Rd Sv`) with Tools in Pool; owned in white, missing in gray.
- Option descriptions: Player Name, Town Name, Gender, Face and House say they only apply with
  Skip Intro.
- The game now runs from its own folder, so launching it from elsewhere (shortcut, terminal) still
  finds the ROM, saves, settings and `ap_config.ini`.
- New QoL options (off by default, also offline): Turnips Never Spoil (no weekly spoil, no spoil
  for going back in time) and No Falling Stalks (the stalk market never rolls the falling pattern;
  an existing town changes from its next Sunday).
- New QoL option Villagers Don't Leave (off by default, also offline): no villager moves out and
  nobody talks about moving; a full town (15) stops getting new villagers.
- Fix: with Normalized Time Travel, a Date & Time jump of 10+ days with a full town no longer makes a
  villager move out right away; each date change counts as one day toward the move-out countdown.
- No Weeds now defaults to off.
- Fix (borderless acres): creeping with the net out, and dash turns, now cross acre lines instead of
  stopping short of them.
