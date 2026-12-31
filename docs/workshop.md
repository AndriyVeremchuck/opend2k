# Community workshop and campaign editor

A workshop file (`.d2kwork`) carries a skirmish map, a mission or a whole campaign with its text and
mission links. Each player supplies their own game data. Local play and campaign editing work offline.
In 0.0.8 the Library works locally. Browse, sign-in, ratings and uploads are hidden while the public
catalogue is offline.

## Playing

Open **Community → Library** in either menu style.

- **Import** opens a `.d2kwork` file from another player. **Export** saves a local item as one file.
- **Play** starts a mission or a skirmish with your current difficulty and skirmish settings.
- **Remove...** takes the selected item off this device after confirmation. Saved games that use it
  need it to stay installed. Your own maps and independent copies stay on the device.
- **Choose mission** shows your progress. A victory can open more than one mission. A locked mission
  shows which victory it needs. Each campaign version keeps its own progress in your current profile.
- **Edit a copy** creates an independent user map or starts a separate campaign draft. To edit just
  one map in a campaign, choose the mission first. Save the copy in the map editor. Add that mission
  to a campaign to use the changes. Existing downloads and their progress stay intact.

## Creating and sharing

1. Save a playable user map or mission in the [map editor](map-editor.md). Fix any validation errors.
2. Choose **Share → Save workshop file** to review the saved map and its author name, then save
   the portable file. **Share → Export** writes a classic map folder.
3. For a campaign, open **Community → Library → Campaign editor**. Give it a title and add saved
   missions or installed standalone missions. The campaign keeps its own copy of each. Choose a
   mission for the cover and a colour for the tactical map.
4. New missions link in order. **Routes** sets the later missions a victory will unlock. With two
   links the player has a choice. Leave a mission with no links to end a branch. All missions must
   be reachable from the first. Moving missions swaps their content, keeping links with the numbered
   slots. Check the list again after moving or removing a mission.
5. Under **Briefings**, choose the language, then edit the title, briefing or co-op text. Shift+Enter
   starts a new line. An empty translation uses the English text. English, French, German, Spanish,
   Russian, Ukrainian, Simplified Chinese, Dutch and Korean are supported.
6. **Save campaign** adds a snapshot to the local library. A changed version gets a new identity so
   earlier saves still work. Choose **Export** in the Library to share the saved campaign.

## Online workshop for test servers

These controls are only available with a configured workshop server. They stay hidden in 0.0.8 by default.
**Browse** lists creations by type, date or popularity. **Download and play** installs an item and starts it.
**Rate or report** offers both actions. Ratings need a sign-in. Reports do not.

Before an upload the page shows the website's notice, the text you agree to and a link to the terms.
Tick **I agree** each time, then choose **Publish**. Everything in the package is public: the map grid,
mission records, titles, author name, descriptions, briefings, messages and translations. The game
checks the package first and names the text or the start position that needs a change. In the editor,
**Share** already tells you when the workshop would decline the map. The website checks again and
compares with the original maps and missions; its answer counts.

Once every byte is sent, an upload can't be taken back. If you close the window then, look under
**My workshop** and delete it there.

### Signing in to a test server

**My workshop → Sign in with Discord** shows an address, a QR code for it and a short code. Open the
address on any phone or computer, sign in there and type the code. The game goes on by itself. This also
works on a TV. The page opens in the game's language when the website has it. The website learns your Discord name and user number, nothing else, and the game only
gets a key that you can end with **Sign out**, or on the website.

My workshop lists your creations with their state, downloads and ratings, shows your level and what is
left of your limits, and deletes a creation. The website can also change texts and replace a file.

## Implementation and tests

The website's branch documents the API (version 2), the package format, the limits and every error code in
`website/workshop.md`. Both sides follow it, so change them together.

| File | |
| --- | --- |
| `src/editor/workshop.*`, `workshop_codec.cpp` | the package: story, format 2, checks |
| `src/editor/workshop_text.*` | the text rules; `workshop_text_ranges.inc` comes from `tools/workshop_text_ranges.php` |
| `src/editor/workshop_store.*` | the local library |
| `src/formats/deflate.*` | zlib streams, written the same on every platform and read with a hard size limit |
| `src/platform/workshop_client.*` | the API, one job at a time on a worker thread |
| `src/platform/workshop_account.*` | the website's address and the key file |
| `src/platform/workshop_screen.cpp`, `workshop_online.cpp`, `workshop_campaign.cpp` | the pages |

**Package.** `D2KWORK2`, the lengths of the JSON header and of the unpacked chapters, the header, then one
zlib stream per chapter. A map or mission may unpack to 6 MB, a campaign to 100 MB; the file may have 32 MB.
Reading checks every size in the header before it unpacks anything, unpacks one chapter at a time and stops at
the stated size. In memory a package stays compressed. Saving clears the areas of a mission the game never
reads. `D2KWORK1`, which the 0.0.8 test versions wrote, still opens from the library or an import; exporting
or uploading it writes format 2. Each chapter keeps the eight original language slots in order.
A ninth slot is added only when a chapter has Korean text. This keeps unchanged packages and their
progress compatible with earlier 0.0.8 builds. Korean text requires a reader that supports nine slots.

**Deflate blocks.** A chapter whose stream unpacks to N bytes (`map` + `mis`) may have at most `16 + N / 100` deflate
blocks, rounded down. Every block counts: stored, fixed and dynamic ones, empty ones and the last one. A stream with more
is refused as invalid. Without this rule a small map padded with empty blocks to 32 MB kept the game busy for two minutes.
Ordinary compressors stay far below: zlib needs at least 126 bytes for a block with `memLevel` 1, thousands with the usual 8;
the game writes one block for 32768 symbols. The website must refuse the same files. In PHP `inflate_add` with
`ZLIB_BLOCK` stops after each block and `inflate_get_read_len` tells where to go on.

The library keeps `card.json` beside each file with what the list shows, so a file is read once and not at every opening.
A damaged file is remembered as damaged and stays in the list until the player removes it. **Remove...** deletes
the item's own folder under `.workshop/`, nothing else.

**Copy check.** The game declines a map when more than 95 % of the cells equal an original map of the same
size in the player's own data folder. The website also finds moved, cropped and resized copies.

**Cancelling.** Each job has a state of its own (`Client::Job`). Cancel, Close and leaving the page drop the job at once and
never wait for the transport; WinHTTP and `HttpURLConnection` notice a cancel only when their waiting call returns. The
dropped job ends by itself and changes nothing. A player who does not wait for the answer to a sign-out is signed out here.

**Address and key.** `settings.ini` `workshopServer=` or `--workshop-server URL` (for one run) names another
website for tests: https, or http on this computer. The key lies in `workshop.key` in the user's data folder,
readable for this user only, outside device backups on Apple and Android. It names the address it belongs to and
is never sent to another one. Requests with a key never follow redirects, on any platform
(`platform/http_client.hpp`); downloads, which may lead to the storage service, are sent without it. Neither the
key nor the sign-in code is ever logged. No text of an error answer reaches the player, only our own words for its code.

The game stages a download under `<user maps>/.workshop/` and renames the finished directory to its
full content digest. It builds the playable files locally under names derived from the digest and
chapter number. The loader checks the receipt and reconstructed files before use. Save games resolve
the same package by its generated map name. Keep the matching version installed for a saved game.
The editor creates ordinary user packages for independent edits.

Run `ctest --test-dir build -R 'workshop|editor' --output-on-failure`. The workshop tests use
generated records, a mock HTTP transport and a software-rendered menu. No public server or real
player data is needed. The menu entry points are `--menu-page workshop` (library), `campaign-editor`,
`workshop-browse`, `workshop-account`, `workshop-signin`, `workshop-review` (the first installed item) and
`workshop-rate` (the first listed one). The online ones need some `--frames` for the answer.

### Tests against the website

`workshop_site_test` plays the whole way against the real website code on this computer: sign-in, upload, search,
download, votes, reports, own items, refusals and hostile files. It needs PHP 8.4 and a checkout of the website's
branch. `tools/workshop_site/` starts it on the loopback interface with a fake Discord; no request leaves the machine.

```
export WORKSHOP_SITE=/path/to/checkout/website WORKSHOP_VENDOR=$WORKSHOP_SITE/vendor
export WORKSHOP_DATA=/tmp/workshop-data WORKSHOP_URL=http://127.0.0.1:8137 OPEND2K_WORKSHOP_NEW_UPLOADS=40
php tools/workshop_site/setup.php ["/path/to/Dune 2000/data"]
PHP_CLI_SERVER_WORKERS=4 php -d post_max_size=40M -S 127.0.0.1:8137 -t "$WORKSHOP_SITE/public" tools/workshop_site/router.php &
build/workshop_site_test $WORKSHOP_URL "python3 tools/workshop_site/browser.py" /tmp/workshop-test ["/path/to/user maps"]
build/d2k --user-dir /tmp/player --workshop-server $WORKSHOP_URL
```

`build/workshop_screen_test $WORKSHOP_URL "python3 tools/workshop_site/browser.py"` clicks through the pages. With
`WORKSHOP_DATA` set it also fills the test database (`sqlite3`) to see more than 400 own creations.
`python3 tools/workshop_site/redirect.py build/workshop_site_test redirect` checks that the key does not follow a
redirect. `D2K_HTTP_BACKEND=curl` runs both with the transport of the Linux build.

The file `off` in `WORKSHOP_DATA` switches the workshop off, as on the live site.
