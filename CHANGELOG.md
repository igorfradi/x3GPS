# Changelog

What is new, changed and fixed in each release of x3GPS. The release workflow publishes a
version's section here as that release's notes, so add the section before pushing the release
branch.

## 0.3.3

### Added

- **Arrows on mission routes.** When a mission shows a route on the minimap and you have no waypoint
  of your own, the arrows lie along the mission's route, in a colour of their own (Race pink to start
  with). The route itself stays the game's. Two new menu rows: on or off, and the colour. Which slot
  a mission's route is in was learnt from Route Arrows by SpysyWeeb. Thanks to @AJarland (#16).

### Fixed

- **Taxi and RydeMe rides.** x3GPS changed the waypoint's route whoever was driving, so during a
  ride it allowed wrong-way roads, planned trial routes and re-aimed the route at a blip of its
  own. It now leaves the route to the game while you are on foot or a passenger, and plans it
  again when you take the wheel. The route arrows show only when you drive.
- **RydeMe stuck on "Confirm Destination".** The better-side search used GPS slot 2, which RydeMe
  uses for its fare and its driver's route. It now uses slot 3. Thanks to GTAVIMap by sizzlins,
  which found this, and to @AJarland for both ride fixes (#10, #16).
## 0.3.10 (fork by igorfradi)

### Changed

- **`route_min_gain_share` default 10 % -> 3 %** (the absolute `route_min_gain` 60 m stays). The log
  of a test run showed the share discarding routes that were both shorter and straighter: 3875 m and
  15.9 rad kept over 3626 m and 14.2 rad (gain 6.7 %), and 9178 m and 18.6 rad kept over 8906 m and
  15.9 rad (gain 4.0 %). A share of 10 % of a 9 km route is 1 km, so long trips could never be
  improved by a few hundred metres.

### Added

- **Early stop when every trial ends far from the pin.** When the helper blip snaps to a road far
  from the pin (a pin off the road network), no trial of that batch can win; after `route_stop_every`
  such trials in a row the search stops instead of reading the remaining candidates (saves 8 to
  11 s on such pins). The log says so, and the "kept the game's route" line now shows the gain in
  metres and per cent.

## 0.3.9 (fork by igorfradi)

### Added

- **`log_trials`** (ini only, default 0): writes one line per trial candidate to `x3gps.log` (ring,
  angle, metres, distance to the pin, plain radians, weighted turn, cost, or "(not read)" when the
  prefilter skipped it). It answers why a candidate with fewer bends did not win: whether it was
  ever tried, what its turn measured, and what its cost was.

### Fixed

- README: a right angle is worth about 94 m of detour with the default weights (1.57 rad plus 80 %
  of the part above 34 degrees), not 63 m, which was the plain-radians figure of 0.3.5.
- `docs/gps-notes.md`: the early stop is after every `route_stop_every` (default 4) candidates when
  a gain is found, not "after the near ring of eight".

## 0.3.8 (fork by igorfradi)

### Added

- **Every fork addition is now a setting**, in `x3gps.ini` and as a row in the menu (the menu now
  scrolls: 14 rows on screen, PgUp/PgDn page, the header shows `row / 43`):
  - `arrows_opacity` (0..100 %, default 100): how see-through the arrows are.
  - `curve_penalty`, `curve_sharp_deg` (34), `curve_sharp_extra` (80 %), `curve_uturn_deg` (109),
    `curve_uturn_extra` (250 %), `curve_end_distance` (1): the fewer-curves scoring.
  - `route_min_gain` (60 m), `route_min_gain_share` (10 %), `route_clear_gain` (25 %),
    `route_stop_every` (4), `route_ring_near` (14 m), `route_ring_far` (28 m), `route_trial_ms`
    (2500), `route_curve_samples` (96), `route_end_slack` (30 m), `route_too_short` (150 m): the
    search around the pin.
  - `zoom_speed_full` (45 m/s), `zoom_speed_share` (40 %), `zoom_turn_reach` (100 m),
    `zoom_turn_share` (22 %), `zoom_turn_full_deg` (69), `zoom_ease` (35 %): the dynamic zoom.
  - `arrows_lane_offset` (175 cm), `arrows_lane_reach` (120 m), `arrows_lane_turn_deg` (26): the
    lane arrows.
- Rows whose feature is off are dimmed (e.g. the zoom rows when `minimap_zoom_dynamic` is 0).
- `gps` in x3Console lists and sets all of them (`gps arrows_opacity 60`).

### Changed

- `route_score.hpp` takes its weights as a `Weights` struct and `cost()` takes a `charge_end` flag;
  `zoom_plan.hpp` takes a `Plan` struct. Unit tests cover the settings.

## 0.3.7 (fork by igorfradi)

### Added

- **Dynamic minimap zoom while driving** (`minimap_zoom_dynamic = 1`, menu row "Dynamic zoom (speed,
  turns)"). The driving zoom (the `minimap_zoom_driving` setting, 100 % by default) is now a base:
  the zoom pulls out with speed (up to 40 % further out at 45 m/s) and a little further out again as
  a turn of the route comes within 100 m (up to 22 % more, scaled by how sharp it is), so the lane
  for the turn is in view. It eases toward the target instead of jumping. On foot the zoom stays
  `minimap_zoom`. Set it to 0 for the old fixed zoom.
- **Arrows in the lane of the next turn** (`arrows_lane = 1`, menu row "Arrows in the turn's lane").
  The chevrons sit 1.75 m to the right of the route's line (right-hand traffic), and move to the
  left lane within 120 m of a left turn, so the arrows point from the lane the turn needs. Turn
  detection sums the heading change along the route (a bend of 0.45 rad or more is a turn).

### Changed

- `x3gps.log` prints the dynamic zoom's inputs once when driving starts ("minimap zoom dynamic:
  speed ... m/s, driving setting ... %").

## 0.3.6 (fork by igorfradi)

### Changed

- **Fewer curves scores the route it should.** Turn cost now weighs sharp turns more per radian
  (a right angle costs 2.35 weighted radians instead of 1.57) and charges an extra 2.5 for an
  about-turn, so two gentle bends are preferred to one right angle and a U-turn is only taken when
  nothing else comes close. The metres from the route's end to the pin are now part of the cost when
  `fewer_curves` is on, so a trial cannot win just by ending farther from the pin.
- **Faster search.** Trial destinations are placed relative to the road's heading at the pin
  (nearest-node heading), so the two sides of the road are tried first whatever the street's
  bearing: the two perpendicular sides on both rings, then along the road, then the diagonals. The
  search stops as soon as a gain is found at every 4 candidates. A trial whose length alone is
  already at least the game route's cost is dropped without reading its route points, and the turn
  is measured on at most 96 points per route (was 240).
- `x3gps.log` now prints the pin's road heading/lanes, how many trial destinations are used, and the
  game route's distance from its end to the pin; a new `route_score` test checks the weights.

## 0.3.5 (fork by igorfradi)

### Fixed

- **LMB 0.9 native setup (converted `larp.exe`).** larp-more-better's v0.9 native setup rewrites the
  title exe into `larp.exe`, which is larger than the stock 1.0.2.1 image (SizeOfImage 0xB545000
  instead of 0xB06D000). x3GPS found the title by that size alone and sat on "waiting for the game"
  (no better side, minimap zoom or arrows). It now also accepts an image of a converted size when
  the bytes it hooks at the stock RVAs match their hashes, and reads the real image size for the
  "inside the title" check.

## 0.3.4 (fork by igorfradi)

Rebased on upstream 0.3.3 (mission route arrows, taxi/RydeMe ride fixes, trial route in GPS slot 3).

### Added

- **Fewer curves.** New `fewer_curves` setting (menu row "Fewer curves (longer if needed)", or
  `fewer_curves = 1` in `x3gps.ini`). When on, a route is scored as its metres plus
  `curve_penalty` metres for every radian of turn (default 40, so a right angle is worth about
  63 m of detour), and the trials pick the lowest score instead of the shortest route. The log
  now prints the total turn of each route in radians and the score of the game's route and the
  chosen one.

## 0.3.2

### Added

- **x3Console.** With [x3Console](https://github.com/Alexr03/x3Console) installed, `gps` in the
  console lists x3GPS's settings, `gps <setting> <value>` sets one and `gps preset smart` picks a
  preset and `gps menu` opens or closes x3GPS's menu; the console's Mods menu has an "Open the menu" button for x3GPS. Without x3Console
  nothing changes.

### Fixed

- **No tick beside PandaMart v7.** PandaMart hooks the place where the game's scripts call every
  native, so the calls x3GPS ticks from reached it from PandaMart's code, and x3GPS took them for
  PandaMart's own calls and ignored them: no better side, minimap zoom or arrows, and a change of
  settings did nothing. It now ticks through such a hook (that one, or another mod's hook on the
  tick natives themselves), and `x3gps.log` names the mod once. Thanks to @VVYRSCH (#7).
- **Settings changes with no tick.** When no tick came at all, changing a setting did not plan the
  route again. The pause-map fallback now does that whenever there is no tick, paused or not.

### Changed

- `x3gps.log` gets its first line as soon as x3GPS loads, and says when it is waiting for
  ViceHook.dll. Before, nothing was written until that wait was over, up to two minutes with VISE
  loaded, so x3GPS did not show in x3Console until then.
- `x3gps.log` says after one minute, not five, when no tick has come and where the game's natives
  were called from instead.

## 0.3.1

### Changed

- **Ticks from ViceHook when it is loaded.** With `ViceHook.dll` in the game (ViceHook's own, or
  the one VISE brings) x3GPS runs on its script thread and no longer detours natives for its
  tick, which is where it got in the way of other mods. Without one it ticks as before.
  `x3gps.log` says which. x3GPS still needs no script extender. Thanks to @Solilord (#2).
- `x3gps.log` says so when x3GPS's own tick has not come within five minutes, and where the
  game's natives were being called from instead.

### Fixed

- **No better side, minimap zoom or arrows beside VISE or ViceHook.** With a script extender in
  the game x3GPS's own tick never came, so only the routing rules worked. It now ticks from the
  extender, as above.
- **Settings changed on the pause map.** The route to your pin is now planned again at once,
  where before it changed only when the map was closed. The better-side search still waits until
  the game runs again.

## 0.3.0

### New

- **Route arrows on the road.** While you drive, the game's own race chevrons lie along the route
  to your waypoint, on the road and following its slope, so you can follow the route without
  watching the minimap. They fade as you reach them and after ten seconds standing still.
- Five new menu rows for them: on or off, colour (ten, Blue to start with), spacing (3 to 10 m),
  distance (50 to 600 m) and pulse. With the pulse off the arrows lie still.

### Fixed

- **Clashes with other mods that hook `PLAYER_PED_ID`.** x3GPS no longer detours that native.
  With PandaMart loaded, one mod blocked the other or the game crashed with a stack overflow;
  the same detour is what made the rotating-quicksave mod refuse to start. Thanks to
  @zenaura-eng (#5).

### Changed

- **Less work on the game's thread.** Settings are kept in memory and `x3gps.ini` is read again
  only after it was written. Before, the file was opened and parsed about twenty times a second.
  A change in the menu or by hand still takes effect within half a second.
- `x3gps.log` now says once a minute what x3GPS costs each tick, and how much of that is the
  arrows.

### Good to know

- The arrows follow your own waypoint's route only, not a mission's or a race's.
- **Vodka 0.7.0 and later** reads mods from the `mods` folder beside `vodka.exe`, not from
  `%LOCALAPPDATA%\larp\mods`. If x3GPS stopped loading after a Vodka update, move `x3GPS.dll` and
  `x3gps.ini` there.
- How the game's chevrons work was learnt from [Route Arrows](https://github.com/SpysyWeeb/route-arrows)
  by SpysyWeeb (MIT). x3GPS's arrows are its own code and need no script hook.
