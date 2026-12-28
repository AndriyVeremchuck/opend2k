<p align="center"><img src="docs/media/dusha/cover.jpg" alt="Dusha fork OpenD2K" width="100%"></p>

<h1 align="center">Dusha fork OpenD2K</h1>
<p align="center">Dune 2000, яку ви памʼятаєте, із супер зброєю, живою погодою, чотирма Домами й новим виглядом.<br><b><a href="#english">English</a> · <a href="README.OpenD2K.md">README оригінального OpenD2K</a></b></p>

> **Стан, 27.12.2026.** У гілці `main` код форка на основі OpenD2K 0.0.7: 142 файли змінено, 53 додано ([список](FORK_CHANGES.txt)). Збірка на Linux проходить, із 14 тестів проходять 13; `game_test` ще розбираємо. Готових файлів для завантаження поки немає.

## 28 грудня · [Ілюстрована історія оновлень](docs/dusha-updates/README.md)

[![Прибуття імперського флоту над пустельною столицею](docs/dusha-updates/images/fleet-art.jpg)](docs/dusha-updates/README.md)

**[154 зміни для гравця](docs/dusha-updates/FEATURES.md)** · [Кампанія Імператора й українське озвучення](docs/dusha-updates/README.md#today) · [Перевірка балансу](docs/dusha-updates/README.md#tests)

Від керування загоном і видобутку спайсу до тронної зали. Хроніка описує локальну збірку Dusha Fork і містить знімки гри та художні ілюстрації. Ця публікація оновлює документацію. Код і завантаження ігрової збірки залишаються без змін.

## Спершу подяка

**Westwood Studios** разом із **Intelligent Games** подарували нам *Dune 2000* у 1998 році. Видавали її Westwood Studios та **Virgin Interactive**, а версію для PlayStation **Electronic Arts**. Ця гра навчила багатьох із нас стратегіям, і за чверть століття вона не постаріла. **Френк Герберт** вигадав світ, у якому все це відбувається.

**Розробники [OpenD2K](https://github.com/OpenD2K/opend2k)** зробили майже неможливе: відтворили гру з нуля сучасною мовою C++, дослідивши оригінал аж до його випадкових чисел і відомих дивацтв. Вона працює на Linux, Windows, macOS, Android та iOS, має 3D, мережеву гру, редактор мап і українську мову. **Без їхньої роботи цього форка не існувало б.**

- **[Aleksei Poponin](https://github.com/Alexpop2)**, автор і супровідник OpenD2K. Його можна [підтримати](https://github.com/sponsors/Alexpop2).
- Код: [morfidon](https://github.com/morfidon), [Rodion Dolin](https://github.com/rodion-dolin), [Kyrylo Liehotin (nitogel)](https://github.com/nitogel), якому окремо дякуємо за **українську мову й озвучення**, [akiamuradev](https://github.com/akiamuradev), [petik3](https://github.com/petik3), [aurimasAPG](https://github.com/aurimasAPG), [fritzone](https://github.com/fritzone), [zhouyq](https://github.com/zhouyq).
- Усі, хто допомагав ідеями, перевірками та звітами: повний список у [CONTRIBUTORS.md](CONTRIBUTORS.md).

Це неофіційний некомерційний фанатський форк. Він не повʼязаний з Electronic Arts, Westwood Studios, спадкоємцями Герберта чи командою OpenD2K. **Файлів оригінальної гри тут немає: потрібна ваша власна копія Dune 2000.**

## Оригінальна гра

*Dune 2000* це стратегія в реальному часі про пустельну планету Арракіс. Дім Атрідів, Дім Харконненів і Дім Ордосів змагаються за спайс, найціннішу речовину всесвіту. Ви будуєте базу, збираєте спайс, тренуєте армію і стежите за піском: там живуть черви.

![Оригінальна графіка 1998 року та Enhanced 2D від OpenD2K](docs/media/original-vs-enhanced.jpg)
*Ліворуч графіка 1998 року, праворуч та сама битва в OpenD2K. Знімок команди OpenD2K; оригінальна графіка © Westwood Studios / Electronic Arts.*

![3D у сутінках](docs/media/3d-dusk.jpg)
*3D-режим OpenD2K, на якому побудовано форк. Знімок команди OpenD2K.*

---

# Що нового у форку

<p align="center"><img src="docs/media/dusha/poster-hero-a.jpg" alt="Постер Dusha fork OpenD2K" width="32%"> <img src="docs/media/dusha/poster-hero-b.jpg" alt="Постер Dusha fork OpenD2K" width="32%"> <img src="docs/media/dusha/poster-hero-c.jpg" alt="Постер Dusha fork OpenD2K" width="32%"></p>

Постери нижче це ілюстрації. Знімки з позначкою «кадр гри» зроблено у грі.

- [Супер зброя](#супер-зброя) · [Стихія](#стихія) · [Туман війни](#туман-війни)
- [Доми](#чотири-доми) · [Юніти](#нові-юніти) · [Будівлі](#будівлі)
- [Бій і командування](#бій-і-командування) · [Вигляд](#вигляд)

## Супер зброя

### Іоносферний щит Атрідів

<p align="center"><img src="docs/media/dusha/poster-ion.jpg" alt="Постер Іоносфера" width="44%"> <img src="docs/media/dusha/poster-ion-2.jpg" alt="Постер Іоносфера" width="44%"></p>

Ворожа ракета вже над базою. Атріди віддають готовий наліт і накривають ділянку захисним полем.

- шкода палацової зброї, нальоту й важких влучань **−25 %**
- радіус **3 клітинки**, тривалість близько **8 секунд**
- потрібні: другий рівень дослідницького центру, повна енергія, готовий наліт
- ракету щит не збиває, він лише послаблює удар

<br clear="right">

![Кадр гри: щит тримає ракету](docs/media/dusha/game-ion.jpg)
*Кадр гри.*

### Рука Смерті

<p align="center"><img src="docs/media/dusha/poster-death-hand.jpg" alt="Постер Рука Смерті" width="44%"> <img src="docs/media/dusha/poster-death-hand-2.jpg" alt="Постер Рука Смерті" width="44%"></p>

Ракета Харконненів отримала вибух, гідний своєї назви: спалах, дві ударні хвилі, стовп диму.

- спалах **1,31 с**, було 0,85
- вогняна куля **0,94 с**, було 0,52
- дим тримається до **6 секунд**, було до 4

<br clear="right">

### Наліт Атрідів

<p align="center"><img src="docs/media/dusha/poster-raid.jpg" alt="Постер Крила Атрідів" width="44%"> <img src="docs/media/dusha/poster-raid-2.jpg" alt="Постер Крила Атрідів" width="44%"></p>

- **4 орнітоптери**, було 3
- **72 бомби** однією смугою, було 54
- збитий літак забирає із собою бомби, яких не встиг скинути
- напрямок заходу обираєте самі, на другому рівні досліджень
- у мережевій грі правила не змінено

<br clear="right">

![Кадр гри: наліт](docs/media/dusha/game-raid.jpg)
*Кадр гри.*

## Стихія

### Торнадо

<img src="docs/media/dusha/poster-tornado.jpg" alt="Постер Око бурі" align="right" width="270">

Над полем збирається грозова хмара, і смерч підіймає танки в повітря.

- триває **8 секунд**, було 5
- захоплює техніку в радіусі **3 клітинок**
- приходить раз на 10 хвилин, у перших чотирьох місіях частіше
- блискавки бʼють із хмари по всій площі

<br clear="right">

![Кадр гри: торнадо](docs/media/dusha/game-tornado.jpg)
*Кадр гри.*

### Черв'як, який не зупиняється

<img src="docs/media/dusha/poster-worm.jpg" alt="Постер Паща пустелі" align="right" width="270">

Раніше після здобичі черв'як завмирав, і ви встигали втекти. Більше ні.

- пауза після ковтка: **0 тактів**, було 50
- за один вихід ковтає **1–3 машини**
- в одиночній грі має **втричі більше** здоровʼя
- мережева гра й оригінальні правила руху не змінені

<br clear="right">

## Туман війни

Нерозвідане тепер по-справжньому темне: чорна імла з рухомим димом і відблисками грози. Розвідані місця поза оглядом затінені. Правила видимості ті самі, змінився вигляд.

<img src="docs/media/dusha/promo-fog-3.jpg" alt="Туман війни: межа світла" width="100%">

<p align="center"><img src="docs/media/dusha/promo-fog-1.jpg" alt="Туман війни: силуети" width="49%"> <img src="docs/media/dusha/promo-fog-2.jpg" alt="Туман війни: засідка" width="49%"></p>

![Туман війни до і після](docs/media/dusha/game-fog-before-after.jpg)
*Кадр гри. Ліворуч було, праворуч стало.*

## Чотири Доми

У виборі Дому поруч з Атрідами, Харконненами й Ордосами стоїть **Імператор**: червоний із золотом, зі своїм оздобленням будівель, вступом і фіналом. Він грає кампанію «The Hidden Hand», яку створила команда OpenD2K.

![Кадр гри: вибір Дому](docs/media/dusha/game-houses.jpg)
*Кадр гри.*

## Нові юніти

### Мінометник

<p align="center"><img src="docs/media/dusha/poster-mortar-1.jpg" alt="Постер Мінометник" width="48%"> <img src="docs/media/dusha/poster-mortar-2.jpg" alt="Постер Мінометник, дуга польоту" width="48%"></p>

![Кадр гри: мінометник](docs/media/dusha/game-mortar.jpg)
*Кадр гри.*

Піхотинець із важким мінометом. Бʼє далі за будь-яку наземну зброю місії, але сам бачить лише на 4 клітинки: йому потрібен розвідник.

| Шкода | Здоровʼя | Дальність | Доступний |
|---|---|---|---|
| 115 | 850 | найбільша серед наземних | місії 6–9 |

### Чотири спеціалісти

По одному на Дім, у місіях 7–9, після другого рівня досліджень. Кожен має власну 3D-модель, зроблену за постерами.

<p align="center"><img src="docs/media/dusha/poster-dew.jpg" alt="Постер Роса" width="24%"> <img src="docs/media/dusha/poster-ember.jpg" alt="Постер Жар" width="24%"> <img src="docs/media/dusha/poster-mirage.jpg" alt="Постер Марево" width="24%"> <img src="docs/media/dusha/poster-bastion.jpg" alt="Постер Бастіон" width="24%"></p>

| Юніт | Дім | Уміння | Здоровʼя | Ціна |
|---|---|---|---|---|
| **Роса** | Атріди | коли стоїть, лагодить одну машину поруч: до 36 одиниць за раз, до ¾ міцності | 1050 | 650 |
| **Жар** | Харконнени | втратив половину міцності, стріляє приблизно на чверть швидше | 2850 | 940 |
| **Марево** | Ордоси | у русі отримує на чверть менше шкоди | 1050 | 540 |
| **Бастіон** | Імператор | забирає на себе пʼяту частину шкоди піхоти поруч, доки має понад 950 міцності | 1900 | 960 |

### Харвестер

<img src="docs/media/dusha/poster-harvester.jpg" alt="Постер Харвестер" align="right" width="270">

Нова 3D-модель із маяком і фарами. У кожного Дому тепер свій харвестер: крилатий в Атрідів, завод на гусеницях у Харконненів, броньована комаха в Ордосів і палац на колесах в Імператора.

- наказ охорони тримає навколо нього захист
- простій понад 20 секунд гра показує сама

<br clear="right">

<p align="center"><img src="docs/media/dusha/poster-harvester-atreides.jpg" alt="Постер Жнива Атрідів" width="24%"> <img src="docs/media/dusha/poster-harvester-harkonnen.jpg" alt="Постер Жнива Харконненів" width="24%"> <img src="docs/media/dusha/poster-harvester-ordos.jpg" alt="Постер Жнива Ордосів" width="24%"> <img src="docs/media/dusha/poster-harvester-imperial.jpg" alt="Постер Імперські жнива" width="24%"></p>

![Кадр гри: вісім нових машин](docs/media/dusha/game-fleet.jpg)
*Кадр гри: чотири харвестери, під ними «Роса», «Жар», «Марево» і «Бастіон».*

![Кадр гри: харвестер на спайсі](docs/media/dusha/game-harvester.jpg)
*Кадр гри.*

## Будівлі

<p align="center"><img src="docs/media/dusha/poster-three-centres.jpg" alt="Постер Три центри" width="44%"></p>

Дослідницькі центри й Імперський палац отримали нові 3D-моделі, а центри ще й **панель досліджень**: два рівні за 500 і 650.

| | Що відкриває |
|---|---|
| <img src="docs/media/dusha/poster-atreides.jpg" width="190" alt="Центр Атрідів"> | **Центр Атрідів.** Рівень 2: гренадери, напрямок нальоту, іоносферний щит, «Роса». |
| <img src="docs/media/dusha/poster-harkonnen.jpg" width="190" alt="Центр Харконненів"> | **Центр Харконненів.** Рівень 2: наймані сардаукари, до чотирьох, і «Жар». |
| <img src="docs/media/dusha/poster-ordos.jpg" width="190" alt="Центр Ордосів"> | **Центр Ордосів.** Рівень 2: приховані рейдери, до двох, і «Марево». |
| <img src="docs/media/dusha/poster-palace.jpg" width="190" alt="Імперський палац"> | **Імперський палац.** Нова модель, висадка сардаукарів у сутичці. |

**Захоплені казарми** тренують піхоту того Дому, якому належали.

![Кадр гри: казарми](docs/media/dusha/game-barracks.jpg)
*Кадр гри.*

## Бій і командування

- **Оборона периметра.** Загін стає кільцем навколо того, що треба захистити.
- **Атака групою.** Весь загін бʼє вказану ціль, а не розсіює вогонь.
- **Відступ на ремонт**, коли міцність нижча за чверть.
- **Нові постріли:** лазер, плазма, імпульс.
- **Камера** відходить на 20 % далі, нахиляється, а <kbd>W</kbd><kbd>A</kbd><kbd>S</kbd><kbd>D</kbd> рухає відносно погляду, навіть після повороту.
- <kbd>R</kbd> повертає будівлю під час розміщення, <kbd>Shift</kbd>+<kbd>R</kbd> назад. <kbd>Del</kbd> знищує вибране своє, а для кількох перепитує.

![Кадр гри: оборона периметра](docs/media/dusha/game-perimeter.jpg)
*Кадр гри.*

## Виправлені помилки

Є і в оригінальному OpenD2K 0.0.7:

- комп'ютерний суперник із машиною-базою, але без двору, міг ніколи не поставити базу. Тепер ставить завжди
- гравця з 3D-графікою викидало з мережевої гри, бо відлік ішов, поки вантажились моделі
- 3D-камера біля країв карти смикалась або впиралась у стіну. Тепер будь-який край можна поставити в центр екрана з будь-якого боку й нахилу

Для мережевої гри всім потрібна однакова версія форка (протокол 53).

## Перший запуск

- українська мова з першого екрана, іншу можна вибрати в налаштуваннях
- чотири режими графіки з прикладами
- кольорова смуга завантаження: окремий колір для моделей, текстур, звуків та іншого, під нею файл, що вантажиться зараз
- камера 3D на старті ближча в півтора раза

## Вигляд

Вибухи тримаються довше й мають ударну хвилю. Пошкоджені будівлі горять короткими язиками з іскрами, а вітер збиває полумʼя. У головному меню йде ролик облоги.

![Кадр гри: облога](docs/media/dusha/game-siege.jpg)
![Кадр гри: вибухи](docs/media/dusha/game-explosions.jpg)
![Кадр гри: пожежа](docs/media/dusha/game-fire.jpg)
*Кадри гри.*

## Ще в роботі

- новий кінематографічний ролик головного меню
- рух гусениць на нових моделях
- музика спокою й бою поза кампанією

## Запуск

```sh
git clone https://github.com/AndriyVeremchuck/opend2k
cd opend2k
./play.sh
```

> Випуск із готовою грою зараз готується. До його появи `play.sh` скаже, що не бачить випуску; тоді гру можна [зібрати з коду](docs/building.md).

`play.sh` сам завантажить готову гру, графічний пакет, нові моделі, музику й ролик меню, а потім запустить. У систему нічого не ставить: усе лежить у теці `game/`. Наступного разу стартує одразу. Працює на Linux.

Першого разу гра попросить файли **Dune 2000**: диск 1998 року, встановлену гру чи інсталятор Gruntmods Edition. Вкажіть його у вікні, далі вона розпакує все сама. Ці файли належать Electronic Arts, тому в репозиторії їх немає.

Замість готової гри зібрати з коду: `./play.sh --build`. Windows і macOS: [docs/building.md](docs/building.md).

## Ліцензія

Код: [GPL-3.0-or-later](LICENSE) з [додатковим дозволом](LICENSE-EXCEPTION.md), як в OpenD2K. Графіка OpenD2K та похідна від неї: [CC BY-NC-SA 4.0](LICENSE-ART.md). Моделі транспортника й харвестера містять адаптації [Kenney Space Kit](https://kenney.nl/assets/space-kit) (CC0). Права на Dune 2000 належать їхнім власникам.

---

<a id="english"></a>

## English

**An unofficial, non-commercial fan fork of [OpenD2K](https://github.com/OpenD2K/opend2k)**, the open-source rebuild of *Dune 2000* (1998, Westwood Studios and Intelligent Games; published by Westwood Studios, Virgin Interactive and Electronic Arts). All credit for the engine goes to [Aleksei Poponin](https://github.com/Alexpop2) and the [OpenD2K contributors](CONTRIBUTORS.md). You need your own copy of Dune 2000; no game data is included.

**What the fork adds:** an Atreides ion shield, a heavier Death Hand blast and a four-ornithopter strike; an 8-second tornado with lightning; a sandworm that no longer pauses after a kill; darker, living fog of war; the Emperor as a fourth playable house in the menu; a long-range mortar trooper and four house specialists; research centres with two upgrade levels; new 3D models for the research centres, the Imperial Palace and the harvester; perimeter defence, focused group attack, repair retreat and camera-relative WASD.

**Status, 27 Dec 2026:** `main` holds the fork's source code, based on OpenD2K 0.0.7. It builds on Linux; 13 of 14 tests pass (`game_test` is being investigated). No binary releases yet.
