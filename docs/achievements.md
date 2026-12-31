# Achievements

Choose **Achievements** from the main menu. With the original menus, open **Options** first.
Move the pointer, tap a badge or use the arrow keys or D-pad to see its goal.
A lit badge shows the date you first earned it. The numbered squares show which missions
or houses are complete, or how many harvesters a sandworm has eaten.

The 36 goals are split into six rows. You can earn them across campaigns, skirmishes
and multiplayer games. Your player name selects a local record in the settings folder.
Switching names switches records. Use the same spelling and case to come back to one.
No account or network connection is required.

## During play

**Battle notices** controls the small panel at the top of the battlefield.
**Auto** shows notices in Enhanced and both 3D views and stays quiet with Original graphics.
**On** and **Off** override that choice. Progress counts with any of these settings.

An award is saved the moment you earn it, also when you leave, restart or load afterwards. Goals that need
a victory are saved with the result. After a cheat, nothing more counts in that battle. What you earned before
it stays.

- Only your own side counts in multiplayer. To earn a competitive win, play against
  a human opponent. Co-op requires another player.
- Mission variants share a mission number. The Hard award requires nine different
  numbers in one campaign on Hard. Swapping the player's house and taking control
  of another side have separate goals.
- A wandering sandworm retreats below half health. The shot that crosses that
  threshold earns **Back to sleep**.
- A game minute is 1,500 simulation ticks. Changing the speed affects the time you
  spend waiting. Pauses do not count.
- Quitting, restarting or loading clears the progress towards goals you have not reached yet. A loaded game can earn
  new awards and still counts for its mission result. The game clock and match
  statistics such as total spice and losses resume from the save. Counts specific
  to achievements, such as walls placed, start over on load.
- Replays, editor tests, graphics previews and automated captures do not earn awards.

## Local records

The `achievements` subfolder holds a small versioned text file for each player name.
The path encodes the UTF-8 bytes of the name in hexadecimal. This keeps names with
path separators and names that differ only by case separate on disk. A blank name
uses `local.txt`. Back up the entire subfolder to move your records to another computer.

If the game cannot read a record, the page displays a warning and leaves that file
alone. Keep a backup before repairing a record. No achievement data is exchanged
between players or stored in a saved world.
