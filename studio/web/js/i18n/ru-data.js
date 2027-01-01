// ru-data.js — Russian for the studio (i18n.js): texts that come from data, not from the page's code — the boards'
// passports (boards/*/board.json: about, has, the ways a screen is held, the weather layouts' names), the ready
// projects of the YouTube tab (studio/youtube/*/info.json) and what studio.py says that the page shows (a Load's steps
// in the Load button's tip, errors, the update's steps). The data itself stays English.
// Patterns here use plain '$1' replacements on purpose: no function (see the note at the end).

// The YouTube projects' "what's inside" (info.json "has"): each item, and the line the page makes of them (' · ')
const YT_HAS = {
  'Dot watch face': 'Циферблат из точек',
  '20 watch faces': '20 циферблатов',
  '3D Race': '3D-гонка',
  'The iPhone app: choose your Team in Xcode again': 'Приложение iPhone: выберите Team в Xcode ещё раз',
  'Quick settings': 'Быстрые настройки',
  'Weather from iPhone': 'Погода с iPhone',
  'Always On': 'Всегда включён',
  'Dark when still': 'Гаснет в покое',
  'Charging dock': 'Док на зарядке',
  'Theme colour': 'Цвет темы',
  'Brightness': 'Яркость',
  'Phone pairing': 'Связь с телефоном',
  'Wireless updates': 'Обновление по Wi-Fi',
  'Self-driving demo': 'Машина едет сама',
  'Turn arrows': 'Стрелки поворотов',
  'Traffic lights and stop signs': 'Светофоры и знаки STOP',
  '3 map looks': '3 вида карты',
  'NFS mode': 'Режим NFS',
  'Racers': 'Гонщики',
  'Free ride': 'Свободная езда',
  'Eight themes': 'Восемь тем',
  'Manhattan map': 'Карта Манхэттена',
};
// (studio/youtube/popkawatch/info.json — its list as the page joins it; a new project's list: add its line here)
const YT_LISTS = [
  ['Dot watch face', 'Quick settings', 'Weather from iPhone', 'Always On', 'Dark when still', 'Charging dock', 'Theme colour',
    'Brightness', 'Phone pairing'],
];

const dict = {
  // ---------- Boards: the start window (spec, about, has) ----------
  '466 × 466, round': '466 × 466, круглый',
  '1.75″ round · 466 × 466': '1.75″ круглый · 466 × 466',
  '1.43″ round · 466 × 466': '1.43″ круглый · 466 × 466',
  'A round AMOLED watch. Runs on its battery and counts steps.': 'Круглые часы с AMOLED-экраном. Работают от батареи и считают шаги.',
  'The round AMOLED watch, plus a clock chip that keeps the time, a microSD slot the Music player plays from and, on the G version, GPS.':
    'Те же круглые AMOLED-часы, плюс часы реального времени, слот microSD для плеера музыки, а в версии G — ещё и GPS.',
  'A rectangular 1.83″ IPS LCD board (ST7789P panel, CST816 touch) with a clock chip, a microSD slot, a speaker and two microphones.':
    'Прямоугольная плата с IPS-LCD 1,83″ (панель ST7789P, тач CST816): часы реального времени, слот microSD, динамик и два микрофона.',
  'A rectangular 1.8″ AMOLED board (the V2: CO5300 panel, CST820 touch) with a clock chip, a microSD slot, a speaker and a microphone.':
    'Прямоугольная плата с AMOLED 1.8″ (версия V2: панель CO5300, сенсор CST820): часы реального времени, слот microSD, динамик и микрофон.',
  'A rectangular AMOLED watch with a strap, a clock chip, a microSD slot and a vibration motor.':
    'Прямоугольные AMOLED-часы с ремешком, часами реального времени, слотом microSD и вибромотором.',
  'A tiny 1.47″ screen on the ESP32-C6: Wi-Fi 6 and Bluetooth 5 at the same time.': 'Крошечный экран 1.47″ на ESP32-C6: Wi-Fi 6 и Bluetooth 5 одновременно.',
  'Support for a 2.06″ AMOLED board on ESP32-C6 with a battery, a speaker, microphones, a motion sensor and a clock chip. No PSRAM: no long recordings, video, OTA, iPhone connection or vibration. Pomodoro is portrait only.':
    'Поддержка платы с AMOLED 2,06″ на ESP32-C6: батарея, динамик, микрофоны, датчик движения и часы реального времени. Без PSRAM: нет длинных записей, видео, OTA, связи с iPhone и вибрации. Pomodoro — только в портретной ориентации.',
  'A USB-dongle ESP32-S3 board with a 1.14″ IPS LCD (ST7789), a microSD slot, Wi-Fi and Bluetooth 5, Wide or Tall.':
    'Плата-флешка на ESP32-S3 с IPS-LCD 1,14″ (ST7789), слотом microSD, Wi-Fi и Bluetooth 5 — лёжа или стоя.',
  'A square 4″ panel from GUITION — a wall screen on the ESP32-S3.': 'Квадратная панель 4″ от GUITION — настенный экран на ESP32-S3.',
  'A square 4″ panel that fits a wall box.': 'Квадратная панель 4″, встаёт в подрозетник.',
  'A 7″ desk screen on the fast ESP32-P4. Plays video from a microSD card, Wide or Tall.':
    'Настольный экран 7″ на быстром ESP32-P4. Показывает видео с карты microSD, лёжа или стоя.',
  'A 3.5″ screen, used Tall or Wide.': 'Экран 3.5″, стоя или лёжа.',
  'Battery': 'Батарея',
  'Speaker': 'Динамик',
  'Microphones': 'Микрофоны',
  'Microphone': 'Микрофон',
  'Motion sensor': 'Датчик движения',
  'Clock chip': 'Часы реального времени',
  'Vibration': 'Вибромотор',
  'RGB LED': 'RGB-светодиод',
  'Video': 'Видео',
  // (microSD, GPS (G), Wi-Fi 6, Bluetooth 5 — as they are)

  // ---------- Boards: which way the screen is held (orientations, PopkaWatch's ways) ----------
  'Round': 'Круглый',
  'Tall': 'Стоя',
  'Wide': 'Лёжа',
  'Wide, turned left': 'Лёжа, повёрнут влево',
  'Wide, turned right': 'Лёжа, повёрнут вправо',
  'Tall, turned 180°': 'Стоя, перевёрнут на 180°',
  'Vertical': 'Вертикально',
  'Horizontal': 'Горизонтально',
  'Home': 'Экран',  // (home, faces_name: the face's screen and its folder)

  // ---------- Boards: the weather widgets' layouts (wxlooks) ----------
  'Under the clock': 'Под часами',
  'Ruler': 'Линейка',
  'Five days': 'Пять дней',
  'Clock first': 'Сначала часы',
  'Temperature first': 'Сначала температура',
  'Across': 'Поперёк',
  'Upright': 'Вертикально',
  'In a row': 'В ряд',
  'Seven columns': 'Семь столбцов',
  'Seven rows': 'Семь строк',

  // ---------- YouTube: the ready projects (info.json) ----------
  'A smartwatch on the AMOLED 2.06 — the one I wear every day': 'Умные часы на AMOLED 2.06 — те, что я ношу каждый день',
  '3D model': '3D-модель',
  ...YT_HAS,
  'A street map on a round AMOLED: the car drives real Manhattan streets by itself':
    'Карта на круглом AMOLED: машина сама едет по настоящим улицам Манхэттена',
  'Case': 'Корпус',
  'Wall stand': 'Настенный держатель',
  'Bike mount': 'Велокрепление',
  'for the bare 1.75 board, not the 1.75C': 'для 1.75 без корпуса, не для 1.75C',
  'case and handlebar holder': 'корпус и держатель на руль',
  'Charger': 'Зарядка',
  'magnetic, 2Pin/2.5mm/N': 'магнитная, 2Pin/2.5mm/N',
  'A small round AMOLED board with a speaker and two microphones. It has no motion sensor, no clock chip and no card slot; its PWR button only switches the power.':
    'Маленькая круглая плата с AMOLED, динамиком и двумя микрофонами. Датчика движения, часов реального времени и слота для карты нет; кнопка PWR только включает и выключает питание.',

  // ---------- studio.py: a Load's / a copy's / a video's steps (/api/job "step": the Load button's tip) ----------
  'Starting': 'Запуск',
  'Preparing the firmware': 'Готовлю прошивку',
  'Compiling': 'Сборка',
  'Checking the board': 'Проверяю плату',
  'Uploading': 'Запись на плату',
  'Music': 'Музыка',
  'Setting the time': 'Ставлю время',
  'Waiting for the watch': 'Жду часы',
  'Sending to the watch': 'Отправляю на часы',
  'Restarting': 'Перезапуск',
  'Reading the partitions': 'Читаю разделы',
  'Measuring the app': 'Измеряю приложение',
  'Converting': 'Конвертирую',
  'Converted': 'Готово',
  'Copying': 'Копирую',
  'On the card': 'На карте',

  // ---------- studio.py: errors ("Failed: " cut off by the page) ----------
  'the board didn\'t switch to flashing': 'плата не перешла в режим прошивки',
  'No board': 'Нет платы',
  'No board: connect it by USB': 'Нет платы: подключите её по USB',
  'No board: connect it over USB': 'Нет платы: подключите её по USB',
  'No such board': 'Нет такой платы',
  'no such board': 'нет такой платы',
  'no such project': 'нет такого проекта',
  'not found': 'не найдено',
  'forbidden': 'запрещено',
  'no picture': 'нет картинки',
  'not a picture of a project': 'это не картинка проекта',
  'no font': 'нет шрифта',
  'no icons': 'нет значков',
  'no network': 'нет сети',
  'no password': 'нет пароля',
  'no such clip': 'нет такого ролика',
  'The board is busy': 'Плата занята',
  'Busy': 'Занято',
  'Flashing': 'Идёт прошивка',
  'Already flashing': 'Прошивка уже идёт',
  'Update mode': 'Режим обновления',
  'Not enough room on the disk for the update: free up 500 MB': 'На диске мало места для обновления: освободите 500 МБ',
  'Reload the page: it is older than the studio': 'Обновите страницу: она старее студии',
  'The watch came back to Update mode (the new firmware restarted it)': 'Часы вернулись в режим обновления (новая прошивка их перезапустила)',
  'The new firmware didn\'t start: the watch went back to Update mode — nothing is lost, fix it and Load again':
    'Новая прошивка не запустилась: часы вернулись в режим обновления. Ничего не потеряно — исправьте проект и загрузите ещё раз',
  'Over Wi-Fi in Update mode only a PopkaWatch project goes: Load this one by USB': 'По Wi-Fi в режиме обновления ставится только проект PopkaWatch: этот загрузите по USB',
  'Put the watch in Update mode first (the panel\'s Studio, or hold BOOT 8 s)': 'Сначала включите на часах режим обновления (Studio в шторке или держите BOOT 8 с)',
  'Another board is on this port now: nothing was written — Load again': 'К этому порту подключена уже другая плата: ничего не записано — загрузите ещё раз',
  'The updater didn\'t compile (the log above)': 'Обновлятор не собрался (журнал выше)',
  'This board\'s partitions have no second app slot': 'В разметке этой платы нет второго места для программы',
  'The video didn\'t arrive whole': 'Видео пришло не целиком',
  'not a project': 'это не проект',
  'This project can\'t be renamed': 'Этот проект нельзя переименовать',
  'This project can\'t be deleted': 'Этот проект нельзя удалить',
  'No internet': 'Нет интернета',
  'Flash with Wi-Fi on': 'Загрузите прошивку с включённым Wi-Fi',
  'The check needs the board on USB': 'Для проверки плата должна быть подключена по USB',
  'A copy needs the board on USB': 'Для копии плата должна быть подключена по USB',
  'This board can\'t be loaded yet': 'На эту плату пока нельзя загрузить',
  'The watch said nothing': 'Часы ничего не ответили',
  'The board said nothing': 'Плата ничего не ответила',
  'The memory needs the board on USB': 'Чтобы увидеть память, подключите плату по USB',
  'The watch said: nothing': 'Часы ничего не ответили',
  'Cancelled': 'Отменено',
  'The watch didn\'t wake up: tap its screen and Load again': 'Часы не проснулись: коснитесь экрана и загрузите снова',
  'This project has Wi-Fi off: the watch would stop listening — Load it by USB':
    'В этом проекте Wi-Fi выключен: часы перестанут слушать — загрузите его по USB',
  'Too much for this board\'s memory: take out some clock styles, weather widgets or apps':
    'Слишком много для памяти платы: уберите часть стилей часов, виджетов погоды или приложений',
  'The firmware file is missing after the build': 'После сборки нет файла прошивки',
  'The watch didn\'t answer as PopkaStudio\'s': 'Часы ответили не как часы PopkaStudio',
  'The watch has another studio\'s key: Load it once by USB': 'У часов ключ другой студии: один раз загрузите по USB',
  'The watch didn\'t take it: no answer': 'Часы не приняли прошивку: нет ответа',
  'Nothing to save: the flash has no partition table': 'Нечего сохранять: во флеше нет таблицы разделов',
  'Nothing to save: no app in the flash': 'Нечего сохранять: во флеше нет приложения',
  'The board has no card, or no Video app: press Load first': 'На плате нет карты или приложения Видео: сначала нажмите «Загрузить»',
  'The board stopped answering': 'Плата перестала отвечать',
  'The board did not confirm the file': 'Плата не подтвердила файл',
  'esptool failed': 'Ошибка esptool',
  'The watch closed it': 'Часы закрыли соединение',
  'Watch': 'Часы',

  // ---------- studio.py: the update (/api/update: its steps and errors; install.sh / install.ps1 steps) ----------
  'Downloading': 'Скачиваю',
  'Installing': 'Устанавливаю',
  'Done': 'Готово',
  'Can\'t reach GitHub': 'Нет связи с GitHub',
  'Can\'t download the update': 'Не удаётся скачать обновление',
  'The update\'s install step failed': 'Установка обновления не удалась',
  'The update stopped': 'Обновление остановилось',
  'This copy doesn\'t update itself': 'Эта копия не обновляется сама',
  'This copy doesn\'t restart itself': 'Эта копия не перезапускается сама',
  'Already updating': 'Обновление уже идёт',
  'Updating PopkaStudio': 'Обновляю PopkaStudio',
  'Installing uv (a Python manager) into .tools/bin': 'Ставлю uv (менеджер Python) в .tools/bin',
  'Installing uv (a Python manager) into .tools\\bin': 'Ставлю uv (менеджер Python) в .tools\\bin',
  'Python and its libraries': 'Python и библиотеки',
  'The Python in .venv does not start - making it again': 'Python в .venv не запускается — создаю заново',
  'Installing arduino-cli into .tools/bin': 'Ставлю arduino-cli в .tools/bin',
  'Installing arduino-cli into .tools\\bin': 'Ставлю arduino-cli в .tools\\bin',
  'The ESP32 tools — the longest step (1.5–3 GB, 5–20 minutes)': 'Инструменты ESP32 — самый долгий шаг (1,5–3 ГБ, 5–20 минут)',
  'The ESP32 tools - the longest step (1.5-3 GB, 5-20 minutes)': 'Инструменты ESP32 — самый долгий шаг (1,5–3 ГБ, 5–20 минут)',
  'Fonts': 'Шрифты',
  'PopkaStudio is ready': 'PopkaStudio готова',
};

// "What's inside" as one line: 'Dot watch face · Quick settings · …'
for (const list of YT_LISTS) dict[list.join(' · ')] = list.map((h) => YT_HAS[h] || h).join(' · ');

export default dict;

export const patterns = [
  // a Load's / a copy's steps with a number or a name in them
  [/^On the board in (\d+) s$/, 'На плате за $1 с'],
  [/^On the watch in (\d+) s \(over Wi-Fi\)$/, 'На часах за $1 с (по Wi-Fi)'],
  [/^On the watch in (\d+) s \(Update mode\)$/, 'На часах за $1 с (режим обновления)'],
  [/^The project can't be read: (.+)$/, 'Проект не читается: $1'],
  [/^A git command was cut off here: delete \.git\/index\.lock in PopkaStudio's folder, then try again — or in (\S+)$/, 'Прошлая команда git здесь оборвалась: удалите .git/index.lock в папке PopkaStudio и попробуйте ещё раз — или в $1'],
  [/^Not saved: (.+)$/, 'Не сохранено: $1'],
  [/^Saving ([\w.-]+)$/, 'Сохраняю $1'],
  [/^Saved in (\S+)$/, 'Сохранено в $1'],
  // errors with a name, a number or the board's own words in them
  [/^This project is for (.+), the connected board is (.+)$/, 'Этот проект для $1, а подключена $2'],
  [/^(.+) loads only by USB$/, '$1 загружается только по USB'],
  [/^The watch said: (.+)$/, 'Часы ответили: $1'],
  [/^The watch stopped taking it at (\d+)% \((.+)\)$/, 'Часы перестали принимать прошивку на $1% ($2)'],
  [/^The watch didn't take it: (.+)$/, 'Часы не приняли прошивку: $1'],
  [/^arduino-cli (\S+) failed \(the log above\)$/, 'arduino-cli $1: ошибка (журнал выше)'],
  [/^arduino-cli not found: run (.+)$/, 'arduino-cli не найден: запустите $1'],
  [/^Needs ffmpeg: (.+)$/, 'Нужен ffmpeg: $1'],
  [/^Port (\d+) is taken: (.+)$/, 'Порт $1 занят: $2'],
  // the update
  [/^(.+)\. PopkaStudio stays as it was$/, (m, what) => `${what}. PopkaStudio осталась какой была`],
  [/^Updating PopkaStudio in (.+)$/, 'Обновляю PopkaStudio в $1'],
  [/^Downloading PopkaStudio into (.+)$/, 'Скачиваю PopkaStudio в $1'],
  [/^USB access: adding you to the '(.+)' group \(asks for your password once\)$/, 'Доступ к USB: добавляю вас в группу «$1» (один раз спросит пароль)'],
  // the board picker: a watch heard over Wi-Fi; a board someone else added (start.js shows its passport's "community")
  [/^Watch · Wi-Fi$/, 'Часы · Wi-Fi'],
  [/^Community · by (.+)$/, 'От сообщества · $1'],
  // YouTube: a 3D model's name (info.json models: "Part 1", "Part 2")
  [/^Part (\d+)$/, 'Часть $1'],
];
// Note: i18n.js's word() runs a function replacement as rep(...m.map(word)) — that word()s the whole match (m[0]) and the
// input string too, the same text again: it would recurse without end. So every pattern here is a plain string.
