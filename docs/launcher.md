# OpenD2K Launcher (0.0.7)

Requested by MrChaser and strategyfun (YouTube co-op stream 2026-12-14: they had to download the art packs again by
hand and asked for a launcher like OpenC&C's) and the Discord #suggestions thread "Launcher updater"; ROADMAP "0.0.7:
one-click updates". The launcher is the program players start: it shows the installed and the latest version and
what's new, **Update** downloads the new build and only the changed art pack files, verifies everything and installs
it beside the old build before switching, and **Play** starts the game (also offline).

The game still runs on its own: a build started directly (a portable folder, the zip from the release page) keeps
today's Options → Updates notice and Options → Art pack page. Art packs update incrementally either way
(docs/art-pipeline.md "Incremental updates"; the launcher and the game share that code).

## Display size

The launcher uses the current monitor's desktop scaling. At 150% on Windows its initial
client area is 1140 by 810 pixels, equivalent to 760 by 540 at 100%. It fits inside the usable
desktop area and switches to two rows of buttons in narrow windows. On a Retina display,
mouse events stay in window points while text is drawn at the full pixel density.

## Platforms

| Platform | Launcher | Notes |
|---|---|---|
| macOS (11+) | `OpenD2K Launcher.app` in `OpenD2KLauncher-<v>-macos-<arch>.zip` | signed and notarised like the game (0.0.7+; an ad-hoc build from another machine: Gatekeeper asks once, Privacy & Security → Open Anyway) |
| Windows (10+) | `OpenD2K-Launcher.exe` + `SDL3.dll` in `OpenD2KLauncher-<v>-windows-x64.zip` | unsigned: SmartScreen asks once ("More info" → "Run anyway") |
| Linux x86-64 | `opend2k-launcher` + `libSDL3.so*` in `OpenD2KLauncher-<v>-linux-x86_64.tar.gz` | same glibc / libstdc++ needs as the game; HTTPS through the system libcurl (as the game) |
| Android | no launcher | the game's Updates page downloads the APK and the system installer takes over (one tap) |
| iOS / iPadOS / tvOS | no launcher | not possible outside TestFlight / the App Store |

The builds the launcher downloads are written by the launcher itself, so they carry no "downloaded from the
internet" mark (macOS quarantine attribute, Windows Mark of the Web): only the launcher is asked about once.

The desktop launcher carries its own Noto Sans KR and SC subsets with their font licences under
`assets/lang`. The app bundle on macOS keeps this folder in Resources. Both languages work on a fresh install.

## Where things live

The launcher uses, in this order (`src/launcher/launcher_place.*`, `findPlace` in `launcher_main.cpp`):

1. the folder chosen with **Choose folder...** (stored in `launcher.ini`);
2. the folder it is in, when that has the game's portable marker (`portable.txt` or an empty `portable` folder);
3. its own folder below. `--root DIR` names such a folder directly, `--folder DIR` acts like a chosen one for one run.

What a chosen folder means (`placeOf`):

| The folder | What the launcher does |
|---|---|
| has the game (`OpenD2K.exe`, `OpenD2K.app`, `d2k`) or a portable marker | **portable**: the game in this very folder is started and updated in place |
| a launcher folder, or a build inside one | uses that launcher folder |
| empty or new | makes it a launcher folder (`versions/`, `state.ini`) |
| has other files | makes a launcher folder `OpenD2K` inside it, so nothing gets mixed |

If nothing can be written to the folder, the launcher says so and keeps the folder it had. A chosen folder that is gone
(a stick that isn't plugged in) is named in red and nothing is installed elsewhere. `launcher.ini` is in the launcher's
own folder, or beside a portable launcher; a path below it is stored relative, so the drive letter may change.

**Portable games.** Settings, saves and art packs are looked for where that game keeps them: `UserData/` with the marker,
`OpenD2K Data/` for a build with a filled `portable/` folder, else the per-user folder. The installed version comes from
the first heading of the build's `CHANGELOG.md`. An update compares only the files of the release's list with the folder,
fetches the changed ones, builds and checks the new build in `.opend2k-update/new/` and then moves it in file by file
(`installOver`). **No file of the player is deleted or moved**: only program files are replaced, and the replaced ones
stay in `.opend2k-update/previous/` until the next update. Any error or a cancel puts everything back. An
`OpenD2K.app` with game data inside it (`Contents/Resources/portable`) is left alone.

The launcher's own folder:

| Platform | Launcher folder |
|---|---|
| macOS | `~/Library/Application Support/OpenD2K/Launcher/` |
| Windows | `%LOCALAPPDATA%\OpenD2K\Launcher\` (local, not roaming: builds are big and per machine) |
| Linux | `$XDG_DATA_HOME/OpenD2K/Launcher/` (`~/.local/share/OpenD2K/Launcher/`) |

```
<launcher folder>/
  state.ini              current=0.0.7 / previous=0.0.6: what Play starts (written beside, then renamed)
  versions/0.0.7/        a complete build (the archive's top folder unpacked) + installed-files.txt
  versions/0.0.6/        the previous build, kept for one more update
  versions/.new-0.0.8/   a build being assembled (never started; removed when an update fails)
  .download/             a partial archive (resumed) and staged changed files (resumed)
```

Settings, saves, game data, cutscenes, voices and art packs stay in the game's own per-user folder
(`platform/user_data.hpp`: macOS `~/Library/Application Support/OpenD2K/Dune 2000/`, Windows
`%APPDATA%\OpenD2K\Dune 2000\`, Linux `~/.local/share/OpenD2K/Dune 2000/`), which every build shares. Switching builds
never touches it. The launcher reads the game's `settings.ini` only for the language (the launcher's labels are
translated like the game's; Simplified Chinese needs the game's bundled font, so the launcher shows English there).

## How an update works (`src/launcher/launcher_update.*`)

1. **Check** (at start, and "Check again"): `https://api.github.com/repos/OpenD2K/opend2k/releases/latest` (the same
   request as the game's Updates page, `formats/release_info.hpp`; `--release-url` / `D2K_UPDATE_URL` override). The
   build asset is the one the game's own update check would pick (`selectReleaseAsset`); beside it the launcher looks
   for `<build>.files` (the per-file list), `<build>.sha256` and `artpack-manifest.json`. "What's new" is the release
   notes (`body`, Markdown simplified to plain lines). Offline: the check fails quietly and Play still works.
2. **The build** (`Updater::updateBuild`), only when the release is newer than `state.ini`'s current build (or none is
   installed):
   - with a per-file list and an installed build: compare the list with the installed build's files
     (`installed-files.txt`, else hashed), fetch only the new / changed files as Range requests into the release zip
     (`platform/pack_update.*`, exactly as for art packs), then assemble `versions/.new-<v>`: unchanged files copied
     from the current build, the fetched ones from the staging folder;
   - otherwise (first install, no list, more than 70 % changed, a server without Range, a `.tar.gz`): the whole
     archive into `.download/<asset>.part` (resumed with Range), its sha256 checked (from the list or the `.sha256`
     asset; a build without a published checksum is refused), unpacked into `versions/.new-<v>` (zip: Unix modes kept,
     links refused; Linux `.tar.gz`: same-folder links such as `libSDL3.so.0` allowed, `formats/tar_reader.*`);
   - every file of the list is checked again (size + sha256) and the game program must be there; only then is
     `.new-<v>` renamed to `versions/<v>` and `state.ini` switched (written as `state.ini.new`, renamed). Builds other
     than the current and the previous one are deleted. An interrupted or failed update leaves the current build and
     `state.ini` untouched: **never a half-installed game**.
3. **Art packs** (`Updater::updatePacks`): every pack, 3D extra and AI voice set the game's download installed
   (`installed.ini` in `<game folder>/artpacks/<name>` or `Voices/<set>`) that the release's `artpack-manifest.json`
   has a newer copy of (newer version, or the same version republished with another sha256) is updated with only its
   changed files, as the game's Options → Art pack page would (docs/art-pipeline.md "Incremental updates"); `min_engine`
   is checked against the new build. Packs the player has not installed are left to the game (it offers them), and a
   voice set the player generated (no `installed.ini`) is never touched.
4. **Play**: starts `versions/<current>/` (macOS `open -n OpenD2K.app`, Windows `OpenD2K.exe`, Linux `d2k`) detached,
   with the build folder as the working folder, and closes the launcher after a moment. `--play` does the same
   without a window (a desktop shortcut that skips the launcher's window).

Cancel stops at the next block; a cancelled or failed download resumes on the next Update.

## Command line

```
opend2k-launcher [--root DIR | --folder DIR] [--release-url URL] [--pref-dir DIR] [--lang CODE]
                 [--check | --update | --play]
                 [--screenshot FILE.bmp [--preview checking|checked|uptodate|offline|downloading|delta|done|failed|none]]
```

(On Windows the command-line build is `opend2k-launcher-cli.exe`: Windows file names ignore case, so
`opend2k-launcher.exe` would be the same file as the GUI's `OpenD2K-Launcher.exe`.)
`--check` / `--update` run without a window and log to stdout (exit 0 = success); `--pref-dir` is the game's per-user
folder (default: the game's, `D2K_PREF_DIR` honoured); `--screenshot` renders one frame (with `--preview`, a made-up
state without network).

## How release packaging feeds it

`tools/release/package_{macos,windows,linux}.sh` (docs/release.md):

- the game archive as before (`OpenD2K-<v>-<os>-<arch>.zip` / `.tar.gz`) + `.sha256` + **`<archive>.files`**
  (`write_file_list` in `tools/release/common.sh` → `tools/release/file_list.py`);
- the launcher: **`OpenD2KLauncher-<v>-<os>-<arch>.zip`** (`.tar.gz` on Linux) + `.sha256`. Its name deliberately does
  not start with `OpenD2K-`, so no game's update check (0.0.6 and older included) offers it as the game download;
- `tools/release/package_artpack.sh`: every pack zip + `<zip>.files` + `artpack-manifest.json` with `file_list` keys.

Upload all of them to the release. A release without the `.files` lists still works: the launcher then downloads whole
archives (and still needs a `.sha256` for a build).

## Testing on one machine (done for 0.0.7 on macOS)

1. Two fake releases in a folder, each with `release.json` in the GitHub API's shape (`tag_name`, `body`,
   `assets[].name/size/browser_download_url` pointing at `http://127.0.0.1:8765/...`), a build zip made with
   `ditto -c -k --keepParent` (an `OpenD2K.app` whose executable is a script), its `.files` and `.sha256`, and the art
   pack output of two `package_artpack.sh` runs.
2. A local HTTP server with Range support on 127.0.0.1 (plain http is allowed only to localhost).
3. `opend2k-launcher --root R --pref-dir P --release-url http://127.0.0.1:8765/rel1/release.json --update`: whole
   archive, `state.ini` current=0.0.6. Then `rel2`: "changed files only", two Range requests for the build and two
   for the art pack, `current=0.0.7, previous=0.0.6`, the art pack in `P/artpacks` updated in place.
4. `opend2k-launcher --root R --play` started the 0.0.7 build.

game_test covers the pure parts (`testLauncherCore`: state file, asset choice per platform, decisions, pruning, start
commands, release notes, wrapping) and the update engine (`testPackUpdate`); formats_test the file list and the
`.tar.gz` reader.

Portable folders (0.0.8, macOS): the 0.0.6 release zip unpacked with `portable.txt`, a save and a note in the folder, updated
to 0.0.7 from the local server: changed files only, the app's signature still valid, save and note untouched, the pack in
`UserData/artpacks` updated; a first install beside a launcher with the marker; a read-only folder; a folder with other
files. `testLauncherPlace` covers the rules and the way back after an error. Not tested: the folder dialog itself, and
Windows and Linux (replacing a running `OpenD2K.exe` or the shared `SDL3.dll` is a rename there and should work).

**Not tested here:** the Windows launcher only cross-compiled with MinGW (not run: no Windows machine; SmartScreen,
`%LOCALAPPDATA%`, starting `OpenD2K.exe` and replacing a build while an old one runs need a check on the Legion);
the Linux launcher not built or run (the Docker build adds it; libcurl Range requests were checked on macOS with
`D2K_HTTP_BACKEND=curl`); GitHub's real release CDN (Range support is what the game's resumed art pack downloads
already rely on, but the many-ranges case should be watched on the first real release).

## Later

- The first setup (find the game data, offer packs and voices) in the launcher.
- The launcher updating itself (today: a new launcher is a manual download; it keeps working with newer releases as
  long as the asset names and the file list format stay).
- Rollback to the previous build (it is kept on disk already).
