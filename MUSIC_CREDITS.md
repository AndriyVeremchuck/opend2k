# Музика OpenD2K

У таблиці наведено посилання на сторінки авторів і файли в комплекті гри. Усі дев’ять записів і зразки шепоту автори опублікували на OpenGameArt з посвятою [CC0 1.0 Universal][cc0]. Перевірено 27.12.2026. Для цієї добірки дозволені переробка та поширення разом із грою, зокрема комерційне. Інші ігрові ресурси та майбутні заміни мають власні умови.

| Дім і стан | Назва й адреса джерела | Автор | Ліцензія | Файл у `UserData/soundtracks/` |
|---|---|---|---|---|
| Атріди · спокій | [Ending Scene, orchestral](https://opengameart.org/content/ending-scene) | nene | [CC0 1.0][cc0] | `atreides/01-calm.wav` |
| Атріди · бій | [The Sad Battle](https://opengameart.org/content/the-sad-battle) | Eldritch Grim | [CC0 1.0][cc0] | `atreides/02-combat.wav` |
| Харконнени · спокій | [Hardwar](https://opengameart.org/content/hardwar) | James Gargette (cinameng) | [CC0 1.0][cc0] | `harkonnen/01-calm.wav` |
| Харконнени · бій | [KOHLE UND STAHL KEMISCHER KRIEGSPRODUKTION](https://opengameart.org/content/kohle-und-stahl-kemischer-kriegsproduktion) | Spring Spring | [CC0 1.0][cc0] | `harkonnen/02-combat.wav` |
| Ордоси · спокій | [Corrupt Data Stream](https://opengameart.org/content/corrupt-data-stream) | Tsorthan Grove | [CC0 1.0][cc0] | `ordos/01-calm.wav` |
| Ордоси · бій | [Fight or Flee, loop](https://opengameart.org/content/fight-or-flee) | Tsorthan Grove | [CC0 1.0][cc0] | `ordos/02-combat.wav` |
| Імператор · спокій | [A Fallen Dawn](https://opengameart.org/content/a-fallen-dawn) | Umplix | [CC0 1.0][cc0] | `emperor/01-calm.wav` |
| Імператор · бій | [Battle! (Rocky Cliffs)](https://opengameart.org/content/battle-rocky-cliffs) | Umplix | [CC0 1.0][cc0] | `emperor/02-combat.wav` |
| Головне меню | [Frozen Desert](https://opengameart.org/content/frozen-desert-112) | Dizzy Crow | [CC0 1.0][cc0] | `menu.wav` |

Обидві теми Ордосів містять тихий стереошепіт із [Dialog vocal samples](https://opengameart.org/content/dialog-vocal-samples) від MirceaKitsune, [CC0 1.0][cc0], файли `whisper_1.ogg` — `whisper_4.ogg`. Автор Frozen Desert також згадує S. Christian Collins як джерело звуків тайко.

Для гри відібрано фрагменти, зведено стики та вирівняно гучність до −20 LUFS. У Hardwar уповільнено пульс і змінено тембр під час повторів.

## Як замінити музику

У `UserData/soundtracks` заміни потрібний WAV, зберігши назву та папку з таблиці. Для іншого профілю використовуй `soundtracks/` у його каталозі. Рекомендований формат для експорту із Suno — WAV PCM 16 біт, стерео, 44,1 або 48 кГц, до 50 000 000 байтів на файл. Перейменування MP3 на WAV не конвертує запис.

Підготуй петлю без тиші на краях і вирівняй гучність заміни перед копіюванням. Перезапусти гру, щоб вона перечитала файли. Для поширення своїх замін перевір їхні умови та онови цей перелік.

[cc0]: https://creativecommons.org/publicdomain/zero/1.0/
