# Unit veterancy

Enable **Veterancy** in **Options → Game rules** for new campaign missions and custom games, in the skirmish setup or in a multiplayer lobby. It starts off. New games with Original graphics leave it off. A save retains its rule and a multiplayer game follows the host, even when players choose different local graphics.

## Earning stripes

A ground combat unit earns a stripe whenever it destroys enemies worth three times its base price. The score is cumulative. A 700-credit combat tank reaches Trained at 2,100 credits, Veteran at 4,200 and Elite at 6,300. Excess value carries into the next rank. The score stops at Elite.

- The surviving unit that finishes a hostile unit or building gets its base value. Crushing counts. Damage alone, friendly fire, captures, walls, worms, the frigate and targets with no price award nothing. Discounts and difficulty do not change the score.
- Only sides that were enemies of each other at the start of the impact count. If a neutral becomes hostile during the impact, credit can start with the next one. When either unit is temporarily under another player's control, its home side must also be an enemy of the opposing side. This prevents a unit from earning stripes by destroying its own army.
- Armed infantry with no listed cost, such as palace Fremen, earn ranks at the price of the closest paid combat infantry by base health. In the standard data the Fremen threshold is 270 credits per stripe. Defeating them still earns zero.
- In skirmish and multiplayer skirmish, the Emperor's newly trained Sardaukar and the palace drop start with one stripe. Preplaced troops, campaign troops and scripted reinforcements start normally.
- Humans and the computer use the same rules. A transferred unit keeps its score. Its current owner's house supplies the bonuses.

## Reading the battlefield

In Enhanced 2D and 3D, gold chevrons above your units show rank. A new stripe briefly lifts and settles. For other sides, a stripe only appears with a visible health bar. Hover over your unit to see its score and active bonuses. With touch or a gamepad, select a single unit. The three segments show progress to Elite. The numbers show the total earned and the threshold for the next stripe.

## Initial balance

Each row gives the **change per stripe**. Multiply by two for Veteran or three for Elite. Bonuses add linearly. A negative attack interval means less time between attacks. A negative damage taken modifier reduces incoming damage. The game rounds the resulting values to integers. Elite units recover one hit point every four simulation ticks until they reach half health. Units with native self-repair still recover at the same rate.

| Current house | Range | Move speed | Damage dealt | Damage taken | Attack interval |
|---|---:|---:|---:|---:|---:|
| Atreides | +5% | +2% | — | −2% | — |
| Harkonnen | — | — | +6% | −4% | — |
| Ordos | +2% | +5% | — | — | −3% |
| Emperor | — | — | +4% | −3% | −2% |
| Fremen | +3% | +4% | +3% | — | — |
| Smugglers | — | +4% | — | −2% | −3% |
| Mercenaries | — | +2% | +4% | — | −3% |

## Compatibility and tests

The setting is `veterancy=0|1`. Use `--graphics-preset 3d --veterancy on` for a new local game or include `veterancy` in the host's `--mp-rules` list. Multiplayer requires matching builds. Protocol 36 introduced veterancy and the current build uses protocol 37. Saves from before version 27 start with the rule off.

The shared table lives in `src/game/veterancy.hpp`. The simulation stores the value destroyed in each live unit and derives rank and bonuses. A shot keeps the bonuses it had at launch. A replacement in a reused slot cannot earn the previous occupant's kill. The optional `VETS` section holds experience, in-flight bonuses and pending Imperial drops in slot order. The promotion animation is local. With the rule off, the world bytes and sync hash retain their previous layout.

Run `game_test` with `D2K_TEST_RULES_ONLY=1` for scoring, combat and a two-peer promotion sequence with mid-flight reloads. Use `D2K_TEST_SARDROP_ONLY=1` with game data for the palace drop. The application's `--mp-selftest` covers the settings, lobby and lockstep paths.

The proposal came from pouqya and [morfidon, issue #51](https://github.com/OpenD2K/opend2k/issues/51). The community polls chose Luca's value threshold and X3M's house bonuses. TAK02 discussed final-hit credit and Tempgame raised the pace of progression. The percentages and later thresholds are starting values for playtesting.
