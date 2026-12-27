# Imperial Guard tank

The Guard is an optional heavy tank for the Emperor in skirmishes. The **Imperial Guard tank** rule starts off.
Enable it in skirmish setup or have the host enable it in the multiplayer lobby. The host sets the rule for
the whole match. The campaign roster and the other houses keep their existing units.

## Playing the Emperor

Choose tech level 6 or 7. Build an Imperial Heavy Factory and a Research Centre. The Guard costs 1,050 credits
and uses the factory's normal production line. It can queue behind a Combat Tank or build in a second factory
when independent queues are enabled. A computer-controlled Emperor has the same requirements.

The thick hull lets the Guard take more fire than a Combat Tank. Its single gun hits harder and takes longer
to reload. The slow tracks make it a poor choice for pursuing a Raider. The Combat Tank stays available.
The Starport does not sell Guards.

The rule works with any graphics preset. An unmodified copy of the game data is sufficient. There is no
corresponding PC or PlayStation unit. The Guard has its own hull, turret, build card and low-detail model.
In Original, the game converts the new art to your local palette when one is available. The included fallback
palette comes from OpenD2K's own art. The PlayStation model set uses the built-in Guard for the extra slot.

## Playing from the command line

Pass `--imperial-guard on` or `--imperial-guard off` for a local skirmish. For example, with the data folder
configured, start a match as the Emperor with `d2k --skirmish --map 4PLAY1.MAP --skirmish-house 3 --imperial-guard on`.
A command-line multiplayer host can include `imperial-guard` in the comma-separated `--mp-rules` list.
Starting a different game after changing the setting leaves existing saves and replays unchanged.

## Implementation and tests

The game appends one unit group, one unit, one weapon and two art slots after the existing Sardaukar drop.
The Guard inherits its movement and firing rules from the local heavy-factory Combat Tank. Its prototype values
are 4,200 health, 450 base damage, 62 ticks between shots, speed 65,536 and build speed 18. The simulation changes
no existing template. A custom ruleset without the required templates or spare slots cannot offer the tank.

The lobby stores this choice in bit 3 of the second rules word (`kMpProtocol` 59). Save format
44 records an enabled Guard roster with an `IGRD` marker. On a solo load the game also checks whether the
opponent needs Imperial art before creating the sprite caches. Older saves keep their original roster.

- `guard_sprites_test` tests the additional frame indices, colours, palettes, transparency and card.
- `game_test` covers prerequisites, production, template isolation, computer players, save and reload,
  the rule bit and compatibility when the rule is off. Set `D2K_TEST_SARDROP_ONLY=1` for a focused run.
- `tools/models/reimagined_guard.py` builds the two meshes. `tools/render_sprites/machinery.py` renders the
  hull and turret. `tools/render_sprites/guard.py` makes the small atlas and fallback GLB from that output
  and a neutral portrait. Their source is OpenD2K artwork.

The optional art packs can supply more detailed versions. Keep both the muzzle and headlight anchors with
the models. The two strips start at pack frames 2000000 and 2000032. The card uses 2000064. These are pack
identifiers. The runtime allocates its own sprite indices and leaves existing unit and building frames in place.
