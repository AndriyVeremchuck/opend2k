# Fog of war (0.0.7, not original)

Requested by Mihail (Discord, "dynamic fog" in PvP), snowgoos and strategyfun (YouTube co-op stream). The original's
shroud only ever opens: once a versus player has scouted the enemy base, they see it, and every unit in it, for the
rest of the game. With the fog of war, explored ground that none of your (or your allies') units and buildings sees
right now falls under fog. While it stays there

- enemy units there are not drawn (map, 3D, minimap) and cannot be clicked, selected or targeted;
- enemy buildings there show the state you last saw (health, animation, a building being sold...);
- an enemy building put up out of sight is not shown until you see it;
- an enemy building destroyed (or sold) out of sight stays as a "ghost", as last seen, until one of its cells is seen
  again;
- your own and your allies' units and buildings are never hidden.

## The rule

- **Multiplayer:** a lobby rule, "Fog of war: Off / On" (`mp_rules::kFogOfWar`, bit 31 of the rules word; the host
  sets it for every player). The default is On in versus and Off in the co-op lobbies. A remembered lobby
  (settings.ini `mpLobby*`) keeps it under its own key `fog`, as "Transfers to allies", so a lobby remembered before
  the rule keeps the mode's default. Command line: `--mp-rules fog`.
- **Single player and skirmish:** Options -> Game rules -> "Fog of war" (settings.ini `fogOfWar`), Off in every
  preset. It takes effect at once (also from the pause menu's options).
- Off (and Graphics: Original with the rule off): the original shroud exactly, nothing of the fog is computed.

## Does the simulation need to know? No

The fog is presentation and picking only, per viewer (`game::FogOfWar`, game/fog.hpp; pure, no SDL):

- The simulation never reads it: units still fire at whatever is within their weapon range, as they do into the
  original's black shroud (the original's auto-targeting ignores the shroud; weapon ranges are within sight ranges),
  and the computer players never used the shroud.
- Each peer of a multiplayer game computes its own fog from the World every frame: nothing goes into the orders, the
  sync hash or the save. A game cannot desync over it. Saves keep nothing of it: after a load the memory of enemy
  buildings starts empty (a building out of sight that was never seen since the load is not shown until seen).
- Orders stay those of the original: a click on a hidden enemy is a click on the ground (a move order, as a click on
  the shroud), so no order can name a unit the player cannot see. An order given while the target was visible goes on
  after it leaves the sight (the units follow it), as in other RTS games.

## Sight

The original shroud's own rule (re/notes/shroud.md): every unit of the viewer's side and its allies (diplomacy 0)
with a sight radius, not carried, sees the CIRCLES.BIN circle of that radius around its BlockTo cell
(FUN_0044cff0); every building of those sides sees its template's circle around the centre of its art
(FUN_0044e330). Unlike the shroud's eighth-of-the-units-per-tick reveal, the fog uses every unit every frame.

A cell is **fogged** when it is explored by the viewer (its shroud byte is not fully shrouded) and not seen now.

## Drawing (render/fog_view.hpp)

The session (Session::renderFrame) updates the fog once per frame, applies it to the World for the frame's draw and
undoes it before anything else runs (as the drawn motion of the units):

- hidden enemy units get `kNotDrawn` (every renderer already skips it);
- an enemy building out of sight gets its remembered state (its whole Building copied over the live one, then put
  back);
- a `render::FogScope` hands the fog to the renderers for the frame.

The renderers then:

| Where | What |
|---|---|
| Enhanced 2D and 3D, Sandstorm | The red channel of the soft mask holds sight memory. The alpha channel still controls unexplored ground, terrain lighting and raised dust. Two moving layers of dust and finer streaks drift over explored ground. The colours follow daylight. The 2D texture fallback draws the same layers over the visible part of the map. |
| Soft black shroud | The combined darkness remains 1 − (1 − shroud) × (1 − fog × 0.5). Both soft looks interpolate sight between cell centres and fade it over 0.3 seconds. |
| Original and Classic shroud in 2D | Each explored cell uses the same eight neighbours and edge frames as the shroud. Its fog reaches 50% darkness in the middle and tapers at the boundary. The opaque shroud draws last. |
| Buildings | `fogHidesBuilding` (never seen as it is) skips them in the 2D lists, the 3D model pass and `Renderer3D::buildingHidden`, health bars and picking; the ghosts are drawn by the 2D map (base and sorted passes) and the 3D model pass. |
| Minimap | Both looks omit hidden units and show the last observed buildings. The detailed radar shades remembered ground with a still dust tint so movement stands out. The classic radar keeps half-dark cells. |
| Cursor and clicks | `pickCursor` and `Session::fogHidesAt`: a hidden enemy unit or a never-seen building is as under the shroud (the move cursor, a move order, nothing selected). A remembered building can be clicked and attacked. |

## Fades (render/fog_fade.hpp)

Asked by the owner: the grey fog itself fades over 0.3 seconds (SoftShroud), so enemy objects fade with it instead of
popping. Enhanced 2D and every 3D preset; Graphics: Original keeps the instant switch (no fade is computed there).
`render::FogFade` is stepped once per drawn frame, after `FogOfWar::apply` and after the drawn motion, on the frame
clock (wall time in play, the fixed step in recordings), and handed to the renderers through `FogFadeScope`:

- An enemy unit the fog hid last frame (`FogOfWar::hidUnit`) and shows now fades in over 0.3 s at its real position.
- An enemy unit shown last frame and hidden now leaves a **ghost**: a copy of its Unit as it was last drawn, frozen
  there (it never follows the real unit, which would tell where it went), fading out over 0.3 s from the alpha it had
  (one still fading in fades out from there). Ghosts are draw only: index `FogFade::kGhostIndex` (4000) + n, never in
  the World, never picked or selected, not on the minimap, no selection marks.
- An enemy building the fog hid last frame (never seen as it is) and shows now fades in.
- A remembered building ghost the fog drops because its ground was seen gone dissolves over 0.3 s (one remembered while
  dying, state 17, goes as without the fog). The swap from the remembered to the live state of a building stays instant.
- Anything that appears or disappears for another reason switches at once, as without the fog: a unit built or killed
  in sight, a harvester entering a refinery, the first frame of a game or a load (a new World, the clock going back or
  another viewer starts over).

Where it is drawn: MapRenderer multiplies `fadeAlpha_` (the large maps' flyer fade, blitScreen and drawModelTile) by
the fog alpha for the infantry under vehicles, the building bases, the sorted list (units, buildings, ghosts) and the
flyers; the 3D model pass multiplies the draws' alpha (ground units, flyers, buildings, ghosts; not in the 2D machinery
sheets); Renderer3D's sprite cards multiply `Inst::a` (units, flyers, sprite buildings, which now also show the
remembered ghosts as the model pass does). Picking, the cursor, clicks, targeting and the minimap are unchanged: hidden
is hidden at once. Nothing is saved or hashed. `D2K_FOG_FADE_DEMO=0.5` (checks only) draws one frame with every fade at
that alpha and a ghost at every enemy unit the fog hides.

Not hidden (small leaks, accepted for 0.0.7): projectiles and explosions in the fog (as in most RTS games), and the Enhanced effects that follow a unit (dust, tread marks) of a hidden unit.

Since 0.0.8 the sounds of the world out of sight (shroud or fog) are silent in multiplayer (`game::soundOutOfSight`), except
the sandworm and a mission script's sounds; single player hears them, as the original does.

## Tests

game_test `testFogOfWar` (`D2K_TEST_FOG_ONLY=1`): sight and fogged cells, hidden enemy units and allies, the
remembered building state, a building put up out of sight, the ghost of one destroyed out of sight and its removal
once seen, apply / restore leaving the World and its sync hash untouched, the lobby rule's defaults and the remembered
lobby. `testFogFade` (same switch): the alphas ramp over 0.3 s, a unit gone out of sight leaves a ghost frozen where it
was last drawn while the real unit drives on, no fade on the first frame or for a unit killed in sight, a building
first seen fades in, a remembered ghost seen gone dissolves.

The same test compares classic fog frames with the shroud lookup and checks both soft mask formats.
`large_radar_test` checks remembered terrain under the dust and after sight returns. For a local
capture set `D2K_FOG_DEMO=local` to enable sight over explored cells, optionally together with
`D2K_REVEAL_AT="30 47 5;32 43 7"`. The existing `D2K_FOG_DEMO=1` starts with all terrain explored.
`D2K_HAZE_NO_SHADER=1` exercises the 2D texture path.
