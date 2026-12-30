<h1 align="center">PopkaStudio</h1>

<p align="center">Свои умные часы на плате ESP32.<br>Соберите экран в браузере, нажмите <b>Загрузить</b> — и он работает на настоящей плате.</p>

<p align="center"><a href="#из-ролика--на-вашу-плату">Установка</a> · <a href="https://www.youtube.com/@PopaSpinka">YouTube</a> · <a href="#платы">Платы</a> · <a href="#поддержать-проект">Поддержать</a> · <a href="README.md">English</a></p>

![Карты улиц на круглой плате ESP32: режим NFS, стиль GTA и Roadster](docs/screenshots/maps.ru.webp)

<p align="center"><sub>PopkaMaps на круглой плате 1,75″: машина сама едет по Манхэттену. Данные карты © участники <a href="https://www.openstreetmap.org/copyright">OpenStreetMap</a></sub></p>

PopkaStudio — бесплатный редактор часов и маленьких экранов с открытым кодом. Картинку в редакторе рисует код самой платы, поэтому на часах будет ровно то, что вы видите, — около 60 кадров в секунду.

## Из ролика — на вашу плату

Оба проекта из [моих роликов](https://www.youtube.com/@PopaSpinka) уже внутри, готовые к загрузке. Писать код не нужно.

**1. Установите.** macOS и Linux:

```bash
curl -fsSL https://raw.githubusercontent.com/PopaSpinka/PopkaStudio/main/install.sh | bash
```

Windows 10 и 11, в PowerShell:

```powershell
powershell -ExecutionPolicy Bypass -c "irm https://raw.githubusercontent.com/PopaSpinka/PopkaStudio/main/install.ps1 | iex"
```

Инструменты для ESP32 займут около 7 ГБ и 5–20 минут. [Что ставится, как обновлять, что делать, если не вышло](docs/install.ru.md)

**2. Откройте.** Наберите `popkastudio`, перейдите на вкладку **YouTube** и выберите проект.

**3. Загрузите.** Подключите плату кабелем USB-C и нажмите **Загрузить**.

![Вкладка YouTube с двумя проектами](docs/screenshots/youtube.ru.webp)

| ![PopkaMaps](docs/screenshots/popkamaps.ru.webp) | ![PopkaWatch](docs/screenshots/popkawatch.ru.webp) |
| --- | --- |
| **PopkaMaps** для AMOLED 1.75<br>[Видео](https://www.youtube.com/shorts/8k8irdwMmoA) · Плата: [1.75](https://www.waveshare.com/esp32-s3-touch-amoled-1.75.htm?&aff_id=115935) или [1.75C](https://www.waveshare.com/esp32-s3-touch-amoled-1.75c.htm?&aff_id=115935) · [Велокрепление](https://makerworld.com/en/models/3907343) | **PopkaWatch** для AMOLED 2.06<br>[Видео](https://www.youtube.com/watch?v=w9fAmMABi1w) · [Плата](https://www.waveshare.com/esp32-s3-touch-amoled-2.06.htm?&aff_id=115935) · [Корпус](https://makerworld.com/en/models/3784951-popkawatch#profileId-4360903) · [Настенный держатель](https://makerworld.com/en/models/3784904-popkawatch-ikea-scadis-stand) · [Зарядка](https://www.amazon.com/dp/B0FF1TRLVW?th=1) |

<sub>Ссылки на платы в этой таблице — партнёрские: часть от продажи идёт на PopkaStudio.</sub>

**В PopkaWatch сразу 20 циферблатов.** Листайте их свайпом прямо на часах и нажмите на тот, что понравился:

![20 циферблатов PopkaWatch](docs/screenshots/faces.webp)

**И 3D-гонка.** Наклон руки — руль, палец на экране — тормоз:

<img src="docs/screenshots/race.webp" width="420" alt="3D Race на AMOLED 2.06">

## Или соберите своё

![Редактор: на карте выбрана скорость, справа её место, размер и цвет](docs/screenshots/editor.ru.webp)

- Кладите на экран часы, погоду, таймеры и карты. У каждой части меняются место, размер и цвет.
- Связывайте экраны касаниями и свайпами, как кадры в Figma.
- **Проба** — часы работают прямо в браузере. **Live** — каждая правка сразу видна на настоящей плате.
- В прошивку попадает только то, что вы добавили.
- Свой слой или целый экран можно написать на C++: [DEVELOPMENT.md](DEVELOPMENT.md)
- Студия и надписи на часах — на русском и на английском.

[Всё, что умеет](docs/features.ru.md)

## Платы

![Стартовое окно: слева платы, справа ваши проекты](docs/screenshots/boards.ru.webp)

| Плата | Экран | Чип |
| --- | --- | --- |
| Waveshare [AMOLED 1.75C](https://www.waveshare.com/esp32-s3-touch-amoled-1.75c.htm) и [1.75](https://www.waveshare.com/esp32-s3-touch-amoled-1.75.htm) (-B, -G) | 1,75″, круглый, 466 × 466 | ESP32-S3 |
| Waveshare [AMOLED 2.06](https://www.waveshare.com/esp32-s3-touch-amoled-2.06.htm) | 2,06″, 410 × 502 | ESP32-S3 |
| Waveshare [AMOLED 1.8 V2](https://www.waveshare.com/esp32-s3-touch-amoled-1.8.htm) | 1,8″, 368 × 448 | ESP32-S3 |
| Waveshare [RP2350 AMOLED 1.8 V2](https://www.waveshare.com/wiki/RP2350-Touch-AMOLED-1.8) | 1,8″, 368 × 448, без Wi-Fi и Bluetooth | RP2350 |
| Waveshare [AMOLED 1.43C](https://www.waveshare.com/esp32-s3-touch-amoled-1.43c.htm) | 1,43″, круглый, 466 × 466 | ESP32-S3 |
| Waveshare [LCD 1.83](https://docs.waveshare.com/ESP32-S3-Touch-LCD-1.83) | 1,83″, 240 × 284 | ESP32-S3 |
| Waveshare [LCD 1.85B](https://docs.waveshare.com/ESP32-S3-Touch-LCD-1.85B) | 1,85″, 360 × 360, круглый | ESP32-S3 |
| Waveshare [LCD 1.47](https://www.waveshare.com/esp32-c6-lcd-1.47.htm) | 1,47″, 172 × 320, только большие часы | ESP32-C6 |
| Waveshare [ESP32-S3-GEEK](https://www.waveshare.com/esp32-s3-geek.htm) | 1,14″, 240 × 135, лёжа или стоя | ESP32-S3 |
| Wireless-Tag [WT32-SC01 Plus](https://www.seeedstudio.com/ESP32-Development-board-WT32-SC01-p-4735.html) | 3,5″, 320 × 480 | ESP32-S3 |
| Waveshare [LCD 4B](https://www.waveshare.com/esp32-s3-touch-lcd-4b.htm) | 4″, квадратный, 480 × 480 | ESP32-S3 |
| GUITION [ESP32-4848S040](https://www.guition.com/esp32-display-module/4-inch-esp32s3-display-module) | 4″, квадратный, 480 × 480 | ESP32-S3 |
| Waveshare [P4 LCD 7B](https://www.waveshare.com/esp32-p4-wifi6-touch-lcd-7b.htm) | 7″, 1024 × 600 | ESP32-P4 |

Платы 1.8, 1.43C и 1.83 — от [khromov](https://github.com/khromov), WT32-SC01 Plus — от [dimonmontana](https://github.com/dimonmontana), GUITION — от [megane999](https://github.com/megane999), LCD 1.85B — от [zimixin](https://github.com/zimixin). Спасибо!

[Что работает на каждой плате](docs/boards.ru.md) · [Добавить свою плату](CONTRIBUTING.md)

## Приложение для iPhone

**PopkaWatch для iPhone** передаёт погоду и точное время на AMOLED 2.06 и 1.75 по Bluetooth. Собирается бесплатно в Xcode, со своим Apple ID. [Как поставить](docs/iphone-app.ru.md)

## Поддержать проект

PopkaStudio бесплатная, а вот платы для неё — нет. Помочь можно через [GitHub Sponsors](https://github.com/sponsors/PopaSpinka), [Buy Me a Coffee](https://buymeacoffee.com/popaspinka) или [Boosty](https://boosty.to/popaspinka). [Подписка на YouTube](https://www.youtube.com/@PopaSpinka?sub_confirmation=1) бесплатна и тоже помогает.

## Лицензия

[MIT](LICENSE): можно использовать для чего угодно, даже в устройствах на продажу. Погода — с [Open-Meteo](https://open-meteo.com): бесплатно только для некоммерческого использования.

Сделано [PopaSpinka](https://github.com/PopaSpinka) вместе с Claude (Anthropic). [Благодарности, приватность и права](docs/credits.ru.md)

<sub>PopkaStudio — независимый проект. GTA, Need for Speed, Cyberpunk, Fallout, Waveshare, ESP32 и другие названия принадлежат их владельцам, они к проекту отношения не имеют.</sub>
