# Factory queues and the production menu

Open **Options → Game rules → Factory queues** before starting a mission, or choose the rule in Skirmish. The host chooses it in a multiplayer lobby. A saved game keeps the rule it started with.

| Rule | With two Heavy Factories | When the selected building is busy |
| --- | --- | --- |
| **Shared** (default) | One production line at 150% speed. A third factory raises it to 200%. | Orders enter the shared line. **Make primary** changes the preferred exit, including for the current order. |
| **Independent** | Each factory builds at its own normal speed. Both can work at once, including on the same unit type. | Select the other factory to start a second order. Changing the primary leaves both lines intact. |

Power, difficulty, prerequisites, unit limits and available credits still matter. The factories draw from the same funds. A finished unit waits for its own exit to clear in Independent mode. If a producer is sold, destroyed or captured, its former owner gets back the credits already paid for the unfinished order on that line. Waiting orders cost nothing and disappear with the line.

Barracks, WORs, Light and Heavy Factories and the High Tech Factory use this rule. The Construction Yard, upgrades, palace powers, the air strike and Starport deliveries keep their existing rules. The AI uses a free eligible producer when one is available.

## Select a building

In desktop Enhanced 2D and 3D, the production menu opens beside a single selected producer when enabled. Full, Compact and Columns keep the sidebar available, so you can work on a building and train units without changing tabs. The menu shows the units currently unlocked at that producer and their prices. The order in progress shows a percentage. When several matching producers are visible, their small status panels identify active lines. Click one to select that building.

**Make primary** sets the default for orders issued with no matching building selected. The existing second click on a building and the primary hotkey still work. With a matching building selected in Independent mode, orders from the sidebar, touch controls and the gamepad build ring go to that building. This also applies when using the Original interface. If the selection cannot produce that unit, the game uses the primary eligible building.

**Options → Graphics → Production menu** starts on **Auto** for Full, Compact and Columns. Auto opens the menu for Independent queues and leaves the area around the producer clear for rally points with Shared queues. Select **On** for both or **Off** for neither. A mixed selection with units or an armed rally or attack-move command hides the menu. A visible purchase button uses the normal production commands, including right-click and Alt-click. In [Field orders](enhanced-graphics.md#desktop-sidebar), building menus replace the main build list. Select the Construction Yard, Starport or a unit producer to see its orders. The icons under credits launch ready powers. Both queue rules work with all four desktop layouts. The touch, TV and Original interfaces retain their existing layouts.

### Original graphics

Open **Options → Game rules → Factory queues → Independent** before starting a new game.
Both menu styles offer these settings. A change from the pause menu takes effect next game.
For batches and repeating orders, choose **Options → Controls → Production queue → Extended**.
Select a Heavy Factory on the map and click a Combat Tank in the right column. Select the second Heavy Factory
and click the same icon again. Both tanks now build at once. The clock and queue count in the Original sidebar
follow the selected producer. Switch back to the first factory to check its progress. With no producer selected,
the sidebar shows the primary line. The separate **Production queue** setting controls how orders line up
inside each factory.

The production controls are the same in both places.

- With the Extended queue, click once to add one unit or Shift-click for ten. Each Alt-click (Option-click on Mac) adds one turn to a repeating cycle. Ctrl-Shift-click does the same if your window manager uses Alt-click to move windows. Right-click cancels every order for that type on this line and refunds work in progress. Ctrl-right-click or Command-right-click removes one entry, starting at the back.
- With the original queue controls, right-click puts an unfinished order on hold. Click the portrait to resume or right-click again to cancel.

To try Slon’s infantry mix, Alt-click Light Infantry twice and Trooper once at the same barracks. The portraits show **2∞** and **∞**. Two Light Infantry leave, then one Trooper, and the pattern repeats. A normal purchase is built once, before the next unit of the cycle. The unit in progress is finished first, and the cycle then goes on where it was. The shortcut for repeating the last purchase also adds one. The touch popup and gamepad ring keep their repeat toggle. Switching it off cancels the type’s entire cycle.

## Construction Yard

The Extended production queue lets you line up buildings while one is under construction. The yards still share a single order. Click a building to add one or Shift-click for ten. The queue holds up to 99 buildings including the one in progress. Only the current building spends credits.

Click a ready portrait and place the building. A blocked site or a cancelled placement leaves the order ready. Construction of the next item starts after placement. Losing a prerequisite removes affected waiting orders.

Right-click a portrait to remove all waiting copies of that building. Ctrl-right-click or Command-right-click removes one, starting at the back. Touch and gamepad cancellation still remove one waiting copy. The active order stays in place. Once no copies of that type are waiting, right-click the active building to hold construction. Click to resume, or right-click again to cancel and refund. Right-clicking a ready order with no copies waiting cancels it immediately.

The Original production queue keeps the single building slot. The Factory queues option affects unit producers only.

## Compatibility and checks

`factoryQueues=0` and `productionMenu=auto` are the defaults in settings.ini. To try the rule from the command line, use `--factory-queues independent` or `--factory-queues shared`. Choose the controls separately with `--production-queue extended` or `--production-queue original`. The desktop menu switch is `--production-menu auto|on|off`. Existing `0` and `1` settings keep their old meanings.

Multiplayer protocol 37 uses rule bit 23 (`factory-queues` in the host's `--mp-rules` list). All players need compatible versions. The order transmits the producer index, so players can have different local selections. An order addressed to a lost or incompatible producer cannot move to another line. A new match with the rule off omits the independent production data from the simulation hash. Save version 28 stores the rule and active lines. Earlier saves use Shared.

For a quick check with game data, run `D2K_TEST_FACTORY_ONLY=1 ./build/game_test`, then `./build/d2k --mp-selftest --map 4PLAY1.MAP`. The factory tests cover simultaneous orders, power, held orders, blocked exits, producer loss, AI, saving and synchronization. The option clip renderer uses `--sidebar-page demo-factories` on H5V1.

Extended uses the existing multiplayer queue rule. Protocol 37 includes the recurring unit turns and the Construction Yard commands. Save version 28 stores waiting buildings only when there are any. Earlier saves load with an empty waiting list. All players testing a development version should use the same build.

Thanks to X3M on Discord and pouqya on YouTube for suggesting separate production queues, Slon for the repeating mix and for single orders that go first, and James-nb5fd and LongJohnNova for the Construction Yard queue. Theholyark4443 suggested keeping buildings and units visible together.
