# AI assistant for the editor (MCP)

Your own AI assistant can build maps, generated terrain and missions in OpenD2K's editor. It works with any app that
speaks MCP (Model Context Protocol): Claude Desktop, Claude Code, ChatGPT's connectors and others. You ask in plain
words ("make a two-player map with a spice field in the middle", "give the Emperor three waves of Sardaukar"), the
assistant calls the editor's tools, and you see each change appear. Every change is one step of the editor's Undo.

It is off by default and the game never connects to the internet for it: the assistant app on your computer starts
OpenD2K's own server (`d2k --mcp`), and that talks to the running game only on this computer.

## Privacy and the original game data

- What the assistant reads (map sizes, terrain letters, a preview picture, mission rules, your texts) is sent to the
  company that runs your assistant. Only use it for maps you are happy to share with that service.
- The original game's maps and missions are your copy of the original game. They are never sent: the assistant sees
  only a count of them, and it cannot open one. To let it work on an original map, open the map in the editor
  yourself, use **Save copy**, and let it open that copy (your own user map).
- Previews are plain colour maps drawn by OpenD2K (sand, rock, dunes, spice, start numbers, objects as squares), never
  the game's graphics. Region reads are letters per cell.
- The assistant can only write into your user maps folder. It never changes the game's files.

## Set it up

1. Add OpenD2K to your assistant app's MCP servers. The editor shows the exact text with the right path
   (Editor, **AI assistant**, **Copy configuration**). It looks like this:

   ```json
   {"mcpServers": {"opend2k": {"command": "/Applications/OpenD2K.app/Contents/MacOS/OpenD2K", "args": ["--mcp"]}}}
   ```

   - Claude Desktop: Settings, Developer, Edit Config (`claude_desktop_config.json`), paste the `opend2k` entry into
     `mcpServers`, restart Claude Desktop.
   - Claude Code: `claude mcp add opend2k -- "/Applications/OpenD2K.app/Contents/MacOS/OpenD2K" --mcp`, or install
     the plugin in `tools/mcp/` (it also brings a short guide to good maps).
   - Windows: the command is the path of `OpenD2K.exe` (or `d2k.exe`); Linux: the `d2k` / `OpenD2K` binary.
2. Without the game running, the assistant already works on files in your user maps folder (headless). Saved maps
   appear in the game next time it lists maps.
3. To watch it work live: start OpenD2K, open the **Editor**, press **AI assistant** in the toolbar and switch the
   connection **on**. The dialog shows a 6-digit code. Tell your assistant: "connect to OpenD2K with code 482 913".
   From then on every change appears in the open editor, mission rules appear one by one on the Mission tab, and
   **test_map** starts a Test game in your window.

The code changes every time you switch the connection on. The game accepts connections from this computer only
(127.0.0.1); five wrong codes make a new one. Switching the connection off (or closing the editor) ends it.

## What the assistant can do

| Tool | What it does |
|------|--------------|
| `list_maps`, `open_map`, `new_map`, `save` | your user maps; a new map (32 up to the build's limit; 128 and below also work in the original game); save as a user map |
| `map_info`, `get_region`, `preview`, `check_map` | read the map: sizes, terrain shares, starts, objects, a region as letters, a schematic picture, Check map |
| `paint_terrain`, `place_spice` | sand, rock or dunes (borders made automatically), thin / thick spice; rectangles, ellipses, circles or cell lists; optional symmetry |
| `set_start`, `place_object`, `remove_object` | start positions, units, buildings, worm spots, spice blooms |
| `generate`, `generator_options` | the map generator from a recipe (`size=96x96,players=2,layout=mirror-lr,seed=7`) or a map code |
| `resize`, `set_map_info` | map size; name, author, description / briefing in any of the 8 languages |
| `mission_set_sides`, `place_base` | missions: the player's side, each side's house, credits, tech, computer player, teams; a ready base from the start kits |
| `mission_get`, `mission_add_event`, `mission_edit_event`, `mission_remove_event` | mission rules as sentences; add / change / remove "when ... do ..." rules (reinforcements, messages in 8 languages, win / lose, timers, ...) |
| `undo`, `redo` | the editor's own Undo / Redo |
| `test_map` | live link only: starts the editor's Test game |
| `connect_game`, `disconnect_game` | the live link |

Repeating events use the original **Interval** condition: first after a wait, then every so often, a given number of
times (for example `{"type": "interval", "start": "2:00", "every": "3:00", "times": 3}`).

## Worked example (the 0.0.7 video)

The prompt:

> I want to create a mission where House Harkonnen fights against the Emperor. The Emperor should receive a few waves
> of Sardaukar reinforcements during the battle.

What the assistant does (the calls our test makes, `tests/mcp_test.cpp`; an assistant chooses its own coordinates):

1. `connect_game {"code": "482913"}` (live only)
2. `new_map {"width": 64, "height": 64, "kind": "mission", "name": "Harkonnen against the Emperor"}`
3. `paint_terrain {"class": "rock", "ellipse": {"x": 2, "y": 40, "w": 22, "h": 22}}` and the same at x 40, y 2:
   rock plateaus for the two bases; `paint_terrain {"class": "dunes", ...}` in the middle
4. `place_spice {"kind": "thick", "circle": {"x": 20, "y": 22, "r": 5}}`, a thin field near the Emperor
5. `mission_set_sides {"player_side": 0, "sides": [{"side": 0, "house": "Harkonnen", "credits": 5000, "tech": 5},
   {"side": 1, "house": "Emperor", "credits": 8000, "tech": 6, "computer": true}]}`
6. `place_base {"x": 12, "y": 51, "side": 0, "kit": 1, "army": 4}` (an outpost for the player) and
   `place_base {"x": 51, "y": 12, "side": 1, "kit": 3, "army": 3}` (a full Emperor base). A new mission already has
   the rule "destroy every enemy to win, lose when you have nothing left", so win and lose are covered.
7. `mission_add_event {"action": "reinforcements", "side": 1, "units": ["Sardaukar", "Sardaukar", "Sardaukar",
   "Sardaukar"], "x": 50, "y": 14, "deploy": "attack", "when": [{"type": "interval", "start": "0:30", "every": "0:40",
   "times": 3}]}`
8. `mission_add_event {"action": "message", "message": {"en": "The Emperor's Sardaukar are coming. Hold the line!"},
   "when": [{"type": "time", "at": "0:30"}]}`
9. `set_map_info {"description": "Destroy the Emperor's base. Sardaukar will arrive in waves."}`
10. `check_map` (0 errors), `save {"name": "Harkonnen against the Emperor"}`: the mission now appears in **Custom
    missions**.
11. `test_map` (live): the mission starts in the game window.

`mcp_test` plays the saved mission headless: three waves of four Sardaukar land for the Emperor.

## Testing and scripted runs

- `./build/mcp_test`: the protocol, every tool on synthetic data, the IP rule, the live link over 127.0.0.1, and (with
  game data) the example above played headless. `ctest -R mcp` also runs `mcp_stdio`, a session piped into
  `d2k --mcp` (`tests/mcp/session.jsonl`).
- `D2K_EDITOR_LINK_CODE=123456` gives the game a fixed code (scripts only); `d2k --mcp --mcp-code 123456` connects at
  start. `D2K_ASSISTANT_SHOTS=DIR` saves a screenshot of the editor after every step the assistant applied.
- `D2K_EDITOR_STAGE=ai:on` with `--menu-screenshot ... --menu-page editor` shows the dialog in one frame.
- `--user-dir DIR` keeps everything (settings, user maps, `editor-link.txt`) away from your own folders.

Files: `src/editor/mcp/` (protocol, tools, headless host; no SDL), `src/net/local_link.*` (the 127.0.0.1 socket),
`src/platform/editor_link.*` (pairing, one request per frame), `src/platform/editor_assistant.cpp` (the game's host and
the dialog), `src/platform/mcp_main.cpp` (`d2k --mcp`), `tools/mcp/` (plugin, guide). Design:
`docs/superpowers/specs/2026-12-19-editor-mcp-design.md`.
