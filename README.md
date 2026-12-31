**[Відкрити Арракіс у браузері](https://andriyveremchuck.github.io/opend2k/)** · Галерея, довідник чотирьох Домів і відео

## Спершу подяка

**Westwood Studios** разом із **Intelligent Games** подарували нам *Dune 2000* у 1998 році. Видавали її Westwood Studios та **Virgin Interactive**, а версію для PlayStation **Electronic Arts**. Ця гра навчила багатьох із нас стратегіям, і за чверть століття вона не постаріла. **Френк Герберт** вигадав світ, у якому все це відбувається.

**Розробники [OpenD2K](https://github.com/OpenD2K/opend2k)** зробили майже неможливе: відтворили гру з нуля сучасною мовою C++, дослідивши оригінал аж до його випадкових чисел і відомих дивацтв. Вона працює на Linux, Windows, macOS, Android та iOS, має 3D, мережеву гру, редактор мап і українську мову. **Без їхньої роботи цього форка не існувало б.**

- **[Aleksei Poponin](https://github.com/Alexpop2)**, автор і супровідник OpenD2K. Його можна [підтримати](https://github.com/sponsors/Alexpop2).
- Код: [morfidon](https://github.com/morfidon), [Rodion Dolin](https://github.com/rodion-dolin), [Kyrylo Liehotin (nitogel)](https://github.com/nitogel), якому окремо дякуємо за **українську мову й озвучення**, [akiamuradev](https://github.com/akiamuradev), [petik3](https://github.com/petik3), [aurimasAPG](https://github.com/aurimasAPG), [fritzone](https://github.com/fritzone), [zhouyq](https://github.com/zhouyq).
- Усі, хто допомагав ідеями, перевірками та звітами: повний список у [CONTRIBUTORS.md](CONTRIBUTORS.md).

Це неофіційний некомерційний фанатський форк. Він не повʼязаний з Electronic Arts, Westwood Studios, спадкоємцями Герберта чи командою OpenD2K. **Для запуску потрібна власна копія Dune 2000.**

<p align="center"><img src="docs/media/dusha/cover.jpg" width="99%" alt="Dusha Fork OpenD2K"></p>

# Dusha Fork OpenD2K

**Ще десять секунд — і спайсу вистачить на перший танк. Але пісок під комбайном уже ворушиться.**

Наказати екіпажу повертатися чи ризикнути? На Арракісі війна починається з такого вибору. Очольте один із чотирьох Домів, зведіть фортецю на скелях і підкоріть найціннішу планету Імперії.

**[Запуск](#start)** · [Що нового](#news) · [Керування базою](#base-orders) · [Суперзброя](#superweapons) · [Юніти й заводи](#roster) · [Бій](#orders) · [Галерея](#art) · [English](#english)

> Це неофіційний некомерційний форк [OpenD2K](https://github.com/OpenD2K/opend2k). Для гри потрібна власна копія **Dune 2000**. Нижче показано локальну версію форка. Код у цій гілці може відрізнятися від неї.

<a id="news"></a>
## Що нового у форку

<p align="center"><img src="docs/media/dusha/feature-0.jpg" width="32%" alt="Шолом Атрейдесів серед кристалів спайсу"> <img src="docs/media/dusha/poster-hero-b.jpg" width="32%" alt="Головний постер 2"> <img src="docs/media/dusha/feature-1.jpg" width="32%" alt="Дівчина знаходить перший паросток серед руїн"></p>

**[Ілюстрована хроніка](docs/dusha-updates/README.md)** · [154 зміни для гравця](docs/dusha-updates/FEATURES.md) · [Перевірки балансу](docs/dusha-updates/README.md#tests)

<!-- OPEND2K-GUIDE -->
<a id="base-orders"></a>
## Керуйте базою просто на полі бою

Коли ворог проривається до заводу, часу гортати списки немає. Виберіть завод на мапі й замовте танки просто біля воріт. У казармах так само можна навчити піхоту, а на будмайданчику — вибрати споруду. Щойно вона готова, з’являється кнопка **«Розмістити»**.

**Більше місця для бою.** «Панель &gt;» біля шестерні ховає список виробництва. Радар і меню біля споруд залишаються під рукою. «Панель &lt;» повертає список.

**Дослідницький центр Ікс** можна побудувати з шостої місії кожного Дому. Зведіть радарний пост і поліпшіть завод важкої техніки. Виберіть центр і натисніть «Дослідити». Перше поліпшення за 500 кредитів відкриває снайпера й важку техніку Дому, друге за 650 — особливу машину Дому. Кнопка **×** або <kbd>Esc</kbd> закриває вікно. Дослідження триває, його стан видно при повторному виборі центру.

### Розверніть завод виїздом до фронту

Уявіть вузьку смугу скелі між казармами й урвищем. Поверніть завод так, щоб танки виїжджали просто на дорогу. Разом зі спорудою повертаються виїзд і ділянка, яку вона займає. В одиночній 3D-грі під час розміщення <kbd>R</kbd> повертає споруду на 90°, а <kbd>Shift</kbd> + <kbd>R</kbd> — у зворотний бік. Стіни, бетон і вежі мають фіксоване положення.

**Огляд з будь-якого боку.** У сучасному 3D-режимі <kbd>Q</kbd> і <kbd>E</kbd> обертають камеру, <kbd>Z</kbd> наближає, <kbd>X</kbd> віддаляє. Мінікарта повертається слідом і зберігає масштаб.

<p align="center"><img src="docs/dusha-updates/images/qhd-atreides.webp" width="49%" alt="Форпост Атрейдесів у каньйоні"> <img src="docs/dusha-updates/images/qhd-emperor.webp" width="49%" alt="Імперська база біля покладів спайсу"></p>

*Кадри гри. Ліворуч база Атрейдесів у дев’ятій місії, праворуч позиції Імператора в сьомій.*

### Загін, який можна перебудувати на ходу

Проведіть колону між скелями й розгорніть її в лінію перед ворожою базою. На нижній панелі є ще клин, каре, фланги й розсип. Затисніть <kbd>Shift</kbd>, щоб прокласти маршрут через кілька точок і додати атаку в кінці.

**Інженери працюють окремо.** Якщо в рамку потрапили і бійці, і інженери, першими виділяються інженери. <kbd>Ctrl</kbd> + <kbd>A</kbd> збирає бойові частини по всій мапі. Інженер на привалі потроху лікує пораненого піхотинця поруч. На пізніх місіях він може повернути в стрій покинуту машину.

<p align="center"><img src="docs/dusha-updates/images/qhd-tornado.webp" width="49%" alt="Торнадо між двома частинами бази"> <img src="docs/dusha-updates/images/vortex-art.jpg" width="49%" alt="Художня ілюстрація смерчу біля захисного купола"></p>

*Ліворуч торнадо проходить крізь базу в грі. Праворуч художня ілюстрація смерчу над промисловим комплексом.*

<details>
<summary><strong>Як керувати військами, камерою й панелями в оновленій збірці</strong></summary>

- **Будмайданчик.** <kbd>B</kbd> центрує камеру на будмайданчику й відкриває «Будівлі». На вкладці «Особливе» зібрані поліпшення та доступні дії палацу. У схемі WASD команда «Стоп» переходить на <kbd>O</kbd>.
- **Виробництво.** Натисніть на казарму чи завод і замовте підрозділ. Кожна споруда має власну чергу, тож два заводи можуть одночасно випускати однакову техніку. Наведіть курсор на картку, щоб побачити назву над ціною й часом виробництва.
- **Від четвертої місії.** Поліпшення будмайданчика відкриває велику плиту 3×3. Після будівництва казарм доступна гарматна вежа.
- **Панелі.** Журнал місії та «Підсумки бою» можна згорнути в один рядок. Гра запам’ятовує цей вибір для наступної місії. Стан правої панелі зберігається окремо. Згорніть праву панель, щоб звільнити поле бою. Під збільшеною мінікартою залишаться кнопки команд, ліворуч — шкала енергії.
- **Завантаження.** Найсвіжіше доступне автозбереження стоїть першим і вже виділене. Щоб його відкрити, зайдіть у список з головного меню або на паузі й натисніть <kbd>Enter</kbd>. Решта збережень іде за датою.
- **Вибір бійця.** Клік на типі військ розкриває окремі картки зі смугами здоров’я. Клік на картці вибирає одного бійця, а Shift із кліком вилучає його із загону. Якщо вистачає місця, усі картки стають в один ряд. Великі загони можна гортати стрілками або коліщатком.
- **Ремонт інженером.** Виберіть інженера та клацніть на своїй пошкодженій будівлі правою кнопкою, у класичному керуванні — лівою. Інженер заходить усередину й відновлює 20% повної міцності. Зі складу загону він вибуває. За один наказ заходить один інженер.
- **Черга цілей.** Виберіть загін, утримуйте Ctrl і клацайте по ворожих юнітах та спорудах у потрібному порядку. У сучасному керуванні використовуйте ПКМ, у класичному — ЛКМ. Загін пропускає вже знищені цілі. Звичайний наказ без Ctrl і Shift скасовує чергу.
- **Розвантаження спайсу.** В одиночній грі комбайни обирають завод з урахуванням дороги й черги, навіть якщо інші машини ще їдуть до нього. Щоб відправити комбайн на конкретний завод, виберіть машину й клацніть по заводу правою кнопкою, у класичному керуванні — лівою. Цей наказ діє на один рейс.
- **Супровід.** У сучасному керуванні виберіть охорону та клацніть лівою кнопкою на інженері чи комбайні. Охорона рушить за ними. Поранений під обстрілом боєць із половиною здоров’я або менше може відійти до свого інженера поблизу.
- **Вузькі проходи.** У сучасному режимі руху колона чекає, поки свої звільнять проїзд.
- **Вибір Дому.** Після натискання обраний герб переходить у центр. Усі чотири Доми мають українські вступи й по дев’ять озвучених брифінгів. В Ордосів українською також звучать ролики перемоги й поразки. Лада розповідає про таємну висадку Імператора. Мову озвучення й тексту можна вибрати окремо. Enter пропускає анімацію, Esc скасовує вибір. На карті доступні сектори одразу позначено прицілами, їх можна вибирати під час оголошень.
- **П’ята місія Ордосів, O5V1.** Ви починаєте з 20 000 солярісів. Для перемоги накопичте **50 000 солярісів** і знищте всі ворожі бази та наземні війська. Якщо витратили запас на штурм, поповніть його до 50 000. У збереженні зі стартом 6 000 або 12 000 гра один раз додає різницю. Витрачені кошти не повертаються.
- **Шоста місія Ордосів, O6V1 і O6V2.** На обох картах ви починаєте з **30 000 солярісів**. При завантаженні незавершеної партії зі стартом 16 000 гра разово додає 14 000.
- **Вихід.** Alt+F4 закриває гру й під час завантаження. Перед виходом із бою збережіть прогрес.
- **Камера.** Утримання Z або X плавно змінює масштаб. У 3D камеру можна наблизити ще на 10% або відвести ще на 10% далі.
- **Оборона бази.** У кампанії ворог може відбудувати одну втрачену вежу за десять ігрових хвилин. Гарматні й ракетні вежі чекають у спільній черзі.
- **Четверта місія Ордосів.** Захопіть і втримайте потрібну споруду, знищте ворожу базу та решту наземних сил. Стіни й бетон можна залишити.
- **У бою.** Піхота носить кольори свого Дому. У 3D-кампанії Ордосів легка піхота в зеленій формі, а ракетники — у темній броні із салатовими пластинами. Перше голосове попередження лунає одразу, повтори звучать рідше. Українські написи «МІСІЮ ВИКОНАНО» й «МІСІЮ ПРОВАЛЕНО» залежать від мови тексту.

</details>

### Карта кампанії

Обертові приціли з гербом Дому показують, куди можна наступати. Виберіть сектор, і камера наблизиться до нього. Золоті лінії окреслюють кордони, дороги з’єднують міста й палаци. Між дюнами рухаються піщані хробаки й смерч.

<p align="center"><img src="docs/dusha-updates/images/qhd-ordos-map.webp" width="100%" alt="Кадр гри. Ордоси обирають один із двох секторів для наступу"></p>

### Місії спільноти українською

У меню спільноти виберіть кампанію, а потім місію. Перед висадкою прочитайте брифінг. Деякі загони отримують підкріплення пізніше, іншим доведеться захопити споруди інженерами.

<p align="center"><img src="docs/dusha-updates/images/qhd-community.webp" width="100%" alt="Список кампаній спільноти українською"></p>

У першій місії Ікса знайдіть мобільну будівельну машину (МБМ) біля загону. Розгорніть її на скелі й поставте вітрову пастку. Залиште місце для заводу прянощів і під’їзду харвестера. Якщо завантажили старе збереження без МБМ, почніть цю місію заново.

<p align="center"><img src="docs/dusha-updates/images/qhd-ix.webp" width="100%" alt="Стартова позиція на скелях у першій місії Ікса"></p>

<a id="superweapons"></a>
## Суперзброя в бою

### Харконнени · «Рука смерті»

Червоний череп позначає центр удару. Виводьте загін за межі кола, поки ракета в польоті. Після спалаху землею розходиться ударна хвиля, а над базою піднімається вогняний гриб.

<p align="center"><img src="docs/dusha-updates/images/qhd-target.webp" width="49%" alt="Червона мітка «Руки смерті» над базою"> <img src="docs/dusha-updates/images/qhd-wave.webp" width="49%" alt="Спалах і ударна хвиля на місці влучання"></p>

<p align="center"><img src="docs/dusha-updates/images/qhd-cloud.webp" width="100%" alt="Вогняний гриб над базою після удару «Руки смерті»"></p>

### Атрейдеси · авіаудар та «Іоносфера»

Смуга червоних міток показує, куди впадуть бомби. Відводьте техніку вбік від цієї смуги. На другому кадрі видно вибухи після проходу орнітоптерів.

<p align="center"><img src="docs/dusha-updates/images/qhd-air.webp" width="49%" alt="Промінь і позначки авіаудару на території бази"> <img src="docs/dusha-updates/images/qhd-raid.webp" width="49%" alt="Вибухи вздовж маршруту орнітоптерів у пустелі"></p>

Після другого поліпшення дослідницького центру Атрейдеси можуть витратити готовий авіаудар на щит «Іоносфера». На нічному кадрі видно блакитний купол над спорудою.

<p align="center"><img src="docs/dusha-updates/images/qhd-shield.webp" width="100%" alt="Спалах на захисному куполі над базою вночі"></p>

*Кадри з локальної 3D-збірки у роздільності 2560 × 1440. Для показу ударів використано тестові збереження й демонстраційний режим гри.*

<!-- /OPEND2K-GUIDE -->

### Чотири Доми

Імператора озвучує Лада, Атрейдесів — Тетяна. Мову голосу та українські субтитри можна вибрати окремо.

<p align="center"><img src="docs/dusha-updates/images/qhd-houses.webp" width="100%" alt="Вибір Дому в українському меню гри"></p>

*Зліва направо — Атрейдеси, Ордоси, Харконнени й Імператор.*

### Палаци Домів

Із палацу Харконненів можна запустити «Руку смерті». Атрейдеси спрямовують орнітоптери вздовж ворожої колони.

<p align="center"><img src="docs/media/dusha/poster-ion.jpg" width="32%" alt="Іоносфера · Атрейдес"> <img src="docs/media/dusha/poster-death-hand-2.jpg" width="32%" alt="Рука Смерті · Харконнен"> <img src="docs/media/dusha/poster-raid-2.jpg" width="32%" alt="Авіаудар · Атрейдес"></p>

**Ордоси** відправляють диверсанта всередину ворожої будівлі, щоб підірвати її. А «Девіатор» на деякий час передає Ордосам керування ворожою машиною.

<p align="center"><img src="docs/media/collection/081.webp" width="32%" alt="Під іонним куполом"> <img src="docs/media/collection/082.webp" width="32%" alt="За мить до удару"> <img src="docs/media/collection/083.webp" width="32%" alt="Політ над дюнами"></p>

## Стихія

<p align="center"><img src="docs/media/dusha/poster-tornado.jpg" width="48%" alt="Торнадо"> <img src="docs/media/dusha/poster-worm.jpg" width="48%" alt="Піщаний черв"></p>

**Торнадо** затягує техніку, кружляє з нею над піском і викидає її з вихору. Під час посадки машина втрачає п’яту частину максимальної міцності.

**Піщаний черв** після першого ковтка може одразу схопити наступну машину. Побачили слід під піском — відводьте колону до скель.

### Туман війни

Спалахи блискавок освітлюють хмари над нерозвіданими ділянками. Де зараз стоїть ворог, покаже розвідка.

<p align="center"><img src="docs/dusha-updates/images/qhd-fog.webp" width="100%" alt="Край розвіданої території в шостій місії Атрейдесів"></p>

*Кадр гри. Поки розвідка не пройде далі, піщані завихрення приховують частину карти.*

<p align="center"><img src="docs/media/dusha/promo-fog-3.jpg" width="99%" alt="Туман війни"></p>

<p align="center"><img src="docs/media/dusha/promo-fog-1.jpg" width="48%" alt="Туман війни"> <img src="docs/media/dusha/promo-fog-2.jpg" width="48%" alt="Туман війни"></p>

<a id="roster"></a>
## Юніти й заводи

### Комбайни чотирьох Домів

<p align="center"><img src="docs/media/dusha/poster-harvester-atreides.jpg" width="23%" alt="Комбайн · Атрейдес"> <img src="docs/media/dusha/poster-harvester-harkonnen.jpg" width="23%" alt="Комбайн · Харконнен"> <img src="docs/media/dusha/poster-harvester-ordos.jpg" width="23%" alt="Комбайн · Ордос"> <img src="docs/media/dusha/poster-harvester.jpg" width="23%" alt="Комбайн · Імператор"></p>

На ілюстраціях зліва направо — крилатий комбайн Атрейдесів, гусеничний завод Харконненів, броньований жук Ордосів і чорно-золота машина Імператора.

### Коли відкриваються нові юніти

**Місії 6–9.** Поліпшіть будмайданчик і відкрийте казарми. У кампанії «Піхотинець з калаталом» отримує міномет. На постерах це мінометник кожного з чотирьох Домів. Для стрільби на велику відстань висилайте вперед легку піхоту.

<p align="center"><img src="docs/media/collection/016.webp" width="23%" alt="Мінометник · Атрейдес"> <img src="docs/media/collection/017.webp" width="23%" alt="Мінометник · Харконнен"> <img src="docs/media/dusha/mortar-ordos.jpg" width="23%" alt="Мінометник · Ордос"> <img src="docs/media/dusha/mortar-emperor.jpg" width="23%" alt="Мінометник · Імператор"></p>

**Місії 7–9.** Виберіть «Дослідницький центр Ікс». Перше поліпшення відкриває снайпера в казармах, друге — особливу машину Дому за достатнього рівня технологій. Натисніть на потрібний завод або відкрийте вкладку техніки праворуч.

<p align="center"><img src="docs/media/collection/032.webp" width="48%" alt="Роса · Атрейдес"> <img src="docs/media/collection/034.webp" width="48%" alt="Марево · Ордос"></p>

**Завод легкої техніки** випускає «Росу» Атрейдесів і «Марево» Ордосів. «Роса» на стоянці ремонтує пошкоджену машину поруч. «Марево» отримує менше шкоди в русі.

<p align="center"><img src="docs/media/collection/030.webp" width="48%" alt="Жар · Харконнен"> <img src="docs/media/collection/036.webp" width="48%" alt="Бастіон · Імператор"></p>

**Завод важкої техніки** випускає «Жар» Харконненів і «Бастіон» Імператора. Пошкоджений «Жар» прискорює вогонь, а «Бастіон» бере на себе частину шкоди піхоти поруч.

## Дослідницькі центри й палац

<p align="center"><img src="docs/media/dusha/house-centre-0.jpg" width="48%" alt="Дослідницький центр Ікс · Атрейдес"> <img src="docs/media/dusha/house-centre-1.jpg" width="48%" alt="Дослідницький центр Ікс · Харконнен"></p>

<p align="center"><img src="docs/media/dusha/house-centre-2.jpg" width="48%" alt="Дослідницький центр Ікс · Ордос"> <img src="docs/media/dusha/house-centre-3.jpg" width="48%" alt="Палац Імператора"></p>

Після другого поліпшення центру Атрейдеси можуть замовити до двох гренадерів, Харконнени — до чотирьох сардаукарів, Ордоси — до двох рейдерів-невидимок. На четвертій ілюстрації — Палац Імператора. У сутичці з нього можна викликати десант сардаукарів.

<a id="orders"></a>
## Бій і командування

**Оборона периметра.** В одиночній грі виділіть бійців і клацніть правою кнопкою по своєму комбайну. Невеликий загін стане поруч. Від 10 бійців охорона займає дві протилежні сторони, від 20 — чотири, понад 40 — шість. Біля скель групи шукають вільні місця.

**Журнал бою.** Натисніть «Згорнути» у вікні місії, щоб залишити на екрані вузьку смужку.

<p align="center"><img src="docs/media/collection/090.webp" width="48%" alt="Ремонт під вогнем"> <img src="docs/media/collection/094.webp" width="48%" alt="Порятунок харвестера"></p>

## Виправлені помилки оригінального OpenD2K 0.0.7

- Виправили випадок, коли комп’ютерний суперник мав мобільний будівельний двір, але так і не розгортав базу.
- Усунули розрив мережевої гри через завантаження 3D-моделей до початку бою.
- Прибрали ривки 3D-камери біля меж мапи. Тепер її можна навести на самий край.

<a id="art"></a>
## Галерея Арракіса

Відкрийте добірку, щоб переглянути ілюстрації. У серіях із кількома варіантами одного юніта показано різні художні задуми. Вище описано, як відкрити мінометника, снайпера й особливі машини.

<details>
<summary><b>Піхота, інженери й диверсанти</b></summary>

**Піхота.** Снайпер прикриває загін здалеку, легка піхота веде вогонь із гвинтівок, гренадер атакує щільні групи. Проти бронетехніки в казармах обирайте «Ракетник».

<p align="center"><img src="docs/media/collection/020.webp" width="32%" alt="Снайпер"> <img src="docs/media/collection/021.webp" width="32%" alt="Легка піхота"> <img src="docs/media/collection/014.webp" width="32%" alt="Гренадер"></p>

**Захоплення й підрив.** Інженер може забрати покинуту техніку. Диверсант пробирається до ворожої будівлі. Фримени діють із засідки.

<p align="center"><img src="docs/media/collection/028.webp" width="32%" alt="Інженер"> <img src="docs/media/collection/024.webp" width="32%" alt="Диверсант"> <img src="docs/media/collection/026.webp" width="32%" alt="Фримени"></p>

**Сардаукар і спеціалісти.** Два образи сардаукара, мінометник перед пострілом і диверсант Ордосів під прикриттям піску.

<p align="center"><img src="docs/media/collection/015.webp" width="23%" alt="Сардаукар"> <img src="docs/media/collection/025.webp" width="23%" alt="Сардаукар"> <img src="docs/media/collection/027.webp" width="23%" alt="Мінометник"> <img src="docs/media/collection/023.webp" width="23%" alt="Диверсант · Ордос"></p>

<p align="center"><img src="docs/media/collection/078.webp" width="32%" alt="Нічний залп мінометів"> <img src="docs/media/collection/079.webp" width="32%" alt="Шолом сардаукара"> <img src="docs/media/collection/091.webp" width="32%" alt="Засідка фримена"></p>

</details>

<details>
<summary><b>Танки чотирьох Домів і вогнева підтримка</b></summary>

**Бойовий танк.** Чотири художні варіанти броні. У кампанії Імператор використовує бойовий танк Харконненів.

<p align="center"><img src="docs/media/collection/039.webp" width="23%" alt="Бойовий танк · Атрейдес"> <img src="docs/media/collection/040.webp" width="23%" alt="Бойовий танк · Харконнен"> <img src="docs/media/collection/041.webp" width="23%" alt="Бойовий танк · Ордос"> <img src="docs/media/collection/042.webp" width="23%" alt="Бойовий танк · Імператор"></p>

**Вогнева підтримка.** Облоговий танк дістає наземні цілі з відстані. Ракетний танк прикриває колону з тилу.

<p align="center"><img src="docs/media/collection/043.webp" width="48%" alt="Облоговий танк"> <img src="docs/media/collection/044.webp" width="48%" alt="Ракетний танк"></p>

<p align="center"><img src="docs/media/collection/084.webp" width="48%" alt="Під гусеницями"> <img src="docs/media/collection/092.webp" width="48%" alt="Після бою"></p>

</details>

<details>
<summary><b>Рейдери, транспортники та авіація</b></summary>

**Швидкі машини.** Трайк розвідує шлях, квадроцикл супроводжує колону, а рейдер-невидимка Ордосів заходить із флангу. У дослідженнях його підписано «Прихований рейдер».

<p align="center"><img src="docs/media/collection/045.webp" width="32%" alt="Трайк"> <img src="docs/media/collection/046.webp" width="32%" alt="Квадроцикл"> <img src="docs/media/collection/038.webp" width="32%" alt="Рейдер-невидимка · Ордос"></p>

**У повітрі.** На перших двох ілюстраціях транспортник переносить техніку. На третій — орнітоптер. Щоб викликати орнітоптери, виберіть «Авіаудар».

<p align="center"><img src="docs/media/collection/037.webp" width="32%" alt="Транспортник"> <img src="docs/media/collection/048.webp" width="32%" alt="Транспортник"> <img src="docs/media/collection/047.webp" width="32%" alt="Орнітоптер"></p>

<p align="center"><img src="docs/media/collection/080.webp" width="48%" alt="У хвості колони"> <img src="docs/media/collection/095.webp" width="48%" alt="Повітряний бій"></p>

</details>

<details>
<summary><b>Ескізи чотирьох спеціальних машин</b></summary>

Ранні художні варіанти «Роси», «Жару», «Марева» та «Бастіону». На полі бою це ті самі чотири підрозділи з розділу про заводи.

<p align="center"><img src="docs/media/collection/031.webp" width="23%" alt="Роса · Атрейдес"> <img src="docs/media/collection/029.webp" width="23%" alt="Жар · Харконнен"> <img src="docs/media/collection/033.webp" width="23%" alt="Марево · Ордос"> <img src="docs/media/collection/035.webp" width="23%" alt="Бастіон · Імператор"></p>

</details>

<details>
<summary><b>Будівництво бази та промисловість</b></summary>

**Від енергії до оборони.** Вітрова пастка живить базу, завод прянощів приймає вантаж комбайна, казарми готують піхоту. Нижче — завод важкої техніки, ракетна вежа й космопорт.

<p align="center"><img src="docs/media/collection/060.webp" width="32%" alt="Вітрова пастка"> <img src="docs/media/collection/059.webp" width="32%" alt="Завод прянощів"> <img src="docs/media/collection/063.webp" width="32%" alt="Казарми"></p>

<p align="center"><img src="docs/media/collection/058.webp" width="32%" alt="Завод важкої техніки"> <img src="docs/media/collection/061.webp" width="32%" alt="Ракетна вежа"> <img src="docs/media/collection/062.webp" width="32%" alt="Космопорт"></p>

**Архітектура Домів.** У кожному ряду — Дослідницький центр Ікс для трьох Домів і Палац Імператора.

<p align="center"><img src="docs/media/collection/049.webp" width="23%" alt="Дослідницький центр Ікс · Атрейдес"> <img src="docs/media/collection/050.webp" width="23%" alt="Дослідницький центр Ікс · Харконнен"> <img src="docs/media/collection/051.webp" width="23%" alt="Дослідницький центр Ікс · Ордос"> <img src="docs/media/collection/052.webp" width="23%" alt="Палац Імператора · Імператор"></p>

<p align="center"><img src="docs/media/collection/055.webp" width="23%" alt="Дослідницький центр Ікс · Атрейдес"> <img src="docs/media/collection/056.webp" width="23%" alt="Дослідницький центр Ікс · Харконнен"> <img src="docs/media/collection/057.webp" width="23%" alt="Дослідницький центр Ікс · Ордос"> <img src="docs/media/collection/054.webp" width="23%" alt="Палац Імператора · Імператор"></p>

<p align="center"><img src="docs/media/collection/085.webp" width="48%" alt="Дослідницький центр Ікс · Атрейдес"> <img src="docs/media/collection/086.webp" width="48%" alt="Дослідницький центр Ікс · Харконнен"></p>

<p align="center"><img src="docs/media/collection/087.webp" width="48%" alt="Дослідницький центр Ікс · Ордос"> <img src="docs/media/collection/088.webp" width="48%" alt="Палац Імператора"></p>

</details>

<details>
<summary><b>Нічні операції та командний пункт</b></summary>

Піщаний фронт приховує рух військ. Із командного пункту видно, як змінюється лінія оборони.

<p align="center"><img src="docs/media/collection/006.webp" width="48%" alt="Нічна зміна"> <img src="docs/media/collection/007.webp" width="48%" alt="Чотири Доми"></p>

<p align="center"><img src="docs/media/collection/069.webp" width="32%" alt="Туман війни"> <img src="docs/media/collection/070.webp" width="32%" alt="Туман війни"> <img src="docs/media/collection/071.webp" width="32%" alt="Туман війни"></p>

<p align="center"><img src="docs/media/collection/077.webp" width="48%" alt="Облога на світанку"> <img src="docs/media/collection/093.webp" width="48%" alt="Командний бункер"></p>

</details>

<details>
<summary><b>Люди пустелі й імперський двір</b></summary>

Караван, дозор і покинутий комбайн. За межами бази кожна крапля води має ціну.

<p align="center"><img src="docs/media/collection/117.webp" width="48%" alt="Караван на гребені"> <img src="docs/media/collection/118.webp" width="48%" alt="Під двома місяцями"></p>

<p align="center"><img src="docs/media/collection/119.webp" width="48%" alt="Збирачка води"> <img src="docs/media/collection/123.webp" width="48%" alt="Покинутий комбайн"></p>

<p align="center"><img src="docs/media/collection/124.webp" width="48%" alt="Дозор на світанку"> <img src="docs/media/collection/125.webp" width="48%" alt="Коло смолоскипів"></p>

<p align="center"><img src="docs/media/collection/126.webp" width="99%" alt="Підземне озеро"></p>

<p align="center"><img src="docs/media/collection/178.webp" width="48%" alt="Прощання з воїном"> <img src="docs/media/collection/180.webp" width="48%" alt="Імперський двір"></p>

<p align="center"><img src="docs/media/collection/185.webp" width="99%" alt="Рада чотирьох Домів"></p>

</details>

## Кадри гри

**Харконнени й Ордоси.** Позиції серед скель на заході сонця та підступи до бази на світанку.

<p align="center"><img src="docs/dusha-updates/images/qhd-harkonnen.webp" width="49%" alt="Дев’ята місія Харконненів у сутінках"> <img src="docs/dusha-updates/images/qhd-ordos.webp" width="49%" alt="Укріплення Ордосів на світанку"></p>

**Місії спільноти.** Оборонний рубіж Коаліції знаті й укріплений майданчик на краю урвища.

<p align="center"><img src="docs/dusha-updates/images/qhd-coalition.webp" width="49%" alt="Війська за стіною в сьомій місії Коаліції знаті"> <img src="docs/dusha-updates/images/qhd-fort.webp" width="49%" alt="База за стінами на скелястому плато"></p>

## Ілюстрації чотирьох Домів

[Переглянути всі 24 сцени на сайті](https://andriyveremchuck.github.io/opend2k/#house-art) · На сайті виберіть Дім, щоб побачити його шість ілюстрацій.

### Атрейдеси

<p align="center"><img src="docs/media/houses/atreides-1.webp" width="49%" alt="Атрейдеси · Крізь Браму Бурі"> <img src="docs/media/houses/atreides-2.webp" width="49%" alt="Атрейдеси · Серце іонної станції"></p>

<p align="center"><img src="docs/media/houses/atreides-3.webp" width="49%" alt="Атрейдеси · Звуковий пролом"> <img src="docs/media/houses/atreides-4.webp" width="49%" alt="Атрейдеси · Останній щит"></p>

<p align="center"><img src="docs/media/houses/atreides-5.webp" width="49%" alt="Атрейдеси · Жнива на світанку"> <img src="docs/media/houses/atreides-6.webp" width="49%" alt="Атрейдеси · Пам’ять Каладана"></p>

### Ордоси

<p align="center"><img src="docs/media/houses/ordos-1.webp" width="49%" alt="Ордоси · Зникнення в дюнах"> <img src="docs/media/houses/ordos-2.webp" width="49%" alt="Ордоси · Потаємний Ікс"></p>

<p align="center"><img src="docs/media/houses/ordos-3.webp" width="49%" alt="Ордоси · Лезо каньйону"> <img src="docs/media/houses/ordos-4.webp" width="49%" alt="Ордоси · Сліди під піском"></p>

<p align="center"><img src="docs/media/houses/ordos-5.webp" width="49%" alt="Ордоси · Резонанс змії"> <img src="docs/media/houses/ordos-6.webp" width="49%" alt="Ордоси · Девіатор"></p>

### Харконнени

<p align="center"><img src="docs/media/houses/harkonnen-1.webp" width="49%" alt="Харконнени · Чорна колона"> <img src="docs/media/houses/harkonnen-2.webp" width="49%" alt="Харконнени · Ріки ливарні"></p>

<p align="center"><img src="docs/media/houses/harkonnen-3.webp" width="49%" alt="Харконнени · Рука смерті"> <img src="docs/media/houses/harkonnen-4.webp" width="49%" alt="Харконнени · Надра Ґ’єді Прайм"></p>

<p align="center"><img src="docs/media/houses/harkonnen-5.webp" width="49%" alt="Харконнени · Жар"> <img src="docs/media/houses/harkonnen-6.webp" width="49%" alt="Харконнени · Червоні жнива"></p>

### Імператор

<p align="center"><img src="docs/media/houses/emperor-1.webp" width="49%" alt="Імператор · Золота гвардія"> <img src="docs/media/houses/emperor-2.webp" width="49%" alt="Імператор · Шлях до трону"></p>

<p align="center"><img src="docs/media/houses/emperor-3.webp" width="49%" alt="Імператор · Бастіон"> <img src="docs/media/houses/emperor-4.webp" width="49%" alt="Імператор · Імперський двір"></p>

<p align="center"><img src="docs/media/houses/emperor-5.webp" width="49%" alt="Імператор · Десятина спайсу"> <img src="docs/media/houses/emperor-6.webp" width="49%" alt="Імператор · Сонце над Арракісом"></p>

<a id="start"></a>
## Запуск

На Linux завантажте код і запустіть складання. Для першого запуску підготуйте власний диск Dune 2000, встановлену гру або інсталятор Gruntmods Edition.

```sh
git clone https://github.com/AndriyVeremchuck/opend2k
cd opend2k
./play.sh --build
```

[Залежності та інструкції для інших систем](docs/building.md) · [Оригінальний README OpenD2K](README.OpenD2K.md). Для мережевої гри всім учасникам потрібна однакова версія форка.

## Ліцензія

Код: [GPL-3.0-or-later](LICENSE) з [додатковим дозволом](LICENSE-EXCEPTION.md), як в OpenD2K. Графіка OpenD2K та похідна від неї: [CC BY-NC-SA 4.0](LICENSE-ART.md). Моделі транспортника й харвестера містять адаптації [Kenney Space Kit](https://kenney.nl/assets/space-kit) (CC0). Права на Dune 2000 належать їхнім власникам.

---

<a id="english"></a>

## English

**An unofficial, non-commercial fan fork of [OpenD2K](https://github.com/OpenD2K/opend2k)**, the open-source rebuild of *Dune 2000* (1998, Westwood Studios and Intelligent Games; published by Westwood Studios, Virgin Interactive and Electronic Arts). All credit for the engine goes to [Aleksei Poponin](https://github.com/Alexpop2) and the [OpenD2K contributors](CONTRIBUTORS.md). You need your own copy of Dune 2000. No game data is included.

The local build adds an Imperial campaign, Ukrainian dialogue, house-specific production cards, four specialist vehicles and new orders for defending harvesters. See the [illustrated history](docs/dusha-updates/README.md) for changes that may be ahead of the source published here.
