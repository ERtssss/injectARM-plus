# injectARM+ — полный гайд

> Только для обучения. Запрещено использовать в онлайн-играх.

---

## Содержание

1. [Архитектура — как всё устроено](#1-архитектура)  
2. [Сборка](#2-сборка)  
3. [Протокол](#3-протокол)  
4. [Добавление фичи от кнопки до хука](#4-добавление-фичи)  
5. [Поиск оффсетов](#5-поиск-оффсетов)  
6. [Отладка и диагностика](#6-отладка)  
7. [GUI: как перекрасить и добавить элемент](#7-gui)  
8. [SnowView — анимированный фон](#8-snowview)  
9. [Чек-лист при добавлении фичи](#9-чеклист)  
10. [Типичные ошибки](#10-типичные-ошибки)

---

## 1. Архитектура

### 1.1 Два процесса

Проект работает в **двух отдельных процессах Android**:

```
ПРОЦЕСС 1: BlackBox (приложение-инжектор)
├── Menu.java          — плавающее меню (UI)
├── Preferences.java   — SharedPreferences + JNI-мост
├── IceSwitch.java     — кастомный toggle
├── SnowView.java      — анимированный фон
├── Launcher.java      — Service, запускает меню
└── JNI-клиент: app/src/main/jni/Client/Client.cpp
    └── Send(Request) → unix-сокет "injectarmplus"

                        unix domain socket
                                │
                                ▼
ПРОЦЕСС 2: Игра в BlackBox (виртуализированная)
├── Сервер: Bcore/src/main/cpp/Server/Server.cpp
│   └── recv(Request) → applyFeatureChange()
├── Хуки: Bcore/src/main/cpp/Hook/GameFeatureHook.cpp
│   └── DobbyHook() — перехват IL2CPP-методов
│       getFeatureBool(id) — проверка состояния фичи
└── SDK: Bcore/src/main/cpp/SDK/Unity/Il2Cpp.h
    └── Il2CppGetMethodOffset / Il2CppGetFieldOffset / Il2CppGetMethodInfo
```

**Почему сокет?** Меню живёт в своём процессе и не падает вместе с игрой.
Сокет — простой и надёжный способ межпроцессного общения через ядро Android.

### 1.2 Жизненный цикл

```
BlackBox загружает игру
  → dlopen("libinjectarmplus.so")        (в процесс игры)
    → JNI_OnLoad(vm)
      → installGameHooks(vm)
        → ждёт gIl2CppReady (сигнал: il2cpp_init произошёл)
        → resolveFunctions()              ← резолвит ВСЕ адреса методов
        → tryInstallHooks()               ← ставит отложенные хуки через Dobby

Одновременно (в процессе BlackBox):
Launcher.onCreate()
  → new Menu(this)
  → handler.postDelayed(startMenu, 5000)  ← показывает через 5 сек
  → connectThread.start()
      → menu.connectServer() → InitServer() → startClient()
        → unix-сокет "injectarmplus"
        → send(InitMode)
```

### 1.3 Жизненный цикл одной фичи

```
Пользователь в меню:
  Toggle → Preferences.changeFeatureBool(name, id, true)
    → Preferences.Changes(ctx, id, name, 0, true, null)  [JNI]
      → Client.Changes(JNIEnv*, jclass, ..., id, boolean=true)
        → Request req{HackMode, id, true, 0}
        → Send(HackMode, id, true, 0) → socket.send(req) → recv(resp)

В процессе игры:
  ServerThread: recv(req) → isTargetRequest? → applyFeatureChange(id, true, 0)
    → applyFeatureChange():
        switch (id):
            case FeatureNoDeath:
              gNoDeath.store(true)
              requestHooks(kHookDamage | kHookDie)
              → gPendingHooks |= kHookDamage | kHookDie
              → tryInstallHooks(): DobbyHook(addrApplyDamage, die_hook, &oldDie)
        ← Response{true}

Когда игра вызывает PlayerScript.ApplyDamage():
  → die_hook(instance, method):
      if (getFeatureBool(FeatureNoDeath)) return;  // блочим
      oldDie(instance, method);                     // или оригинал
```

### 1.4 Центральные файлы

| Файл | Роль | Ключевые функции |
|------|------|-----------------|
| `GameFeatureHook.cpp` | Ядро читов (~2800 строк) | applyFeatureChange, getFeatureBool, requestHooks, resolveFunctions, хуки |
| `GameFeatureHook.h` | Публичный API | installGameHooks(vm), applyFeatureChange, getFeatureBool |
| `Server.cpp` | Сокет-сервер в игре | serverThread, applyRequest |
| `protocol.h` | Типы Request/Response | Mode, Request, INJECT_TARGET_PACKAGE |
| `Client.cpp` | JNI-привязки, сокет-клиент | Changes, GetFeatureList, JNINativeMethod таблицы |
| `Menu.java` | UI меню | buildCategoryViews, Toggle, Slider, Spinner, цветовая схема |
| `SnowView.java` | Анимация фона | onDraw, onSizeChanged, Flake |
| `Preferences.java` | Хранение настроек | changeFeatureBool/Int, loadPrefBool/Int, нативный Changes() |

### 1.5 FeatureId — строгая связка

В `GameFeatureHook.cpp`:

```cpp
enum FeatureId {
    FeatureNoDeath = 0,
    FeatureInfiniteAmmo = 1,
    FeatureNoRecoil = 2,
    // ... до FeatureEsp = 10, FeatureAimbot = 11 ...
    FeatureCount = 63,
};
```

В `Client.cpp` функция `GetFeatureList()` возвращает массив строк **в том же порядке**:

```cpp
const char* features[] = {
    OBFUSCATE("Toggle_No death"),        // [0]  → FeatureNoDeath
    OBFUSCATE("Toggle_Infinite ammo"),  // [1]  → FeatureInfiniteAmmo
    OBFUSCATE("Toggle_No recoil"),      // [2]  → FeatureNoRecoil
    // ...
    OBFUSCATE("Toggle_ESP"),            // [10] → FeatureEsp
    OBFUSCATE("Toggle_Aimbot"),         // [11] → FeatureAimbot
    // ...
};
```

**Индекс строки == FeatureId.** Если добавить фичу под ID=63, её строка должна
быть 64-й в массиве (индекс 63).

В `Menu.java` массив `CATEGORY_INDEXES` определяет, какие ID в какой категории:

```java
final int[][] CATEGORY_INDEXES = {
    // COMBAT
    {11, 26, 30, 31, 34, 37, 38, 39, 40, 41, 57, 8},
    // VISUALS
    {10, 29, 36, 35, 42, 43, 44, 45, 46, 47, 48, 49, 52, 53, 54, 55, 56, 58, 59, 61, 62, 50},
    // WEAPONS
    {1, 2, 3, 4, 12, 13, 9},
    // MOVE
    {7, 32, 6, 15, 17, 16, 5, 25, 33},
    // PLAYER
    {0, 14, 23, 28, 24, 20, 21, 18, 19},
    // MISC
    {27, 51, 22, 60}
};
```

---

## 2. Сборка

```bash
# APK инжектора (меню + JNI-клиент)
./gradlew :app:assembleDebug

# Проверка синтаксиса натива (без полной сборки)
cd Bcore/src/main/cpp
ndk-build -B V=1
```

Целевой пакет задаётся в одном месте:

```cpp
// Bcore/src/main/cpp/Server/Sources/Socket/protocol.h
#define INJECT_TARGET_PACKAGE "com.Nobodyshot.kuboom"
```

Меняется только там — и сокет начинает работать с другой игрой.

---

## 3. Протокол

```cpp
// protocol.h
#define INJECT_SOCKET_NAME  "injectarmplus"
#define INJECT_TARGET_PACKAGE "com.Nobodyshot.kuboom"

enum Mode {
    InitMode = -1,   // инициализация
    HackMode = -2,   // применить фичу
    StopMode = -3,   // завершение
};

struct Request {
    int  Mode;           // Init / Hack / Stop
    int  value;          // FeatureId
    bool boolean;        // вкл/выкл (для Toggle)
    int  intValue;       // значение (для SeekBar/Spinner)
    char package[64];   // целевой пакет
};

struct Response { bool Success; };
```

Клиент шлёт `Request` → сервер проверяет `package == INJECT_TARGET_PACKAGE` →
если `HackMode` — вызывает `applyFeatureChange(value, boolean, intValue)` →
отвечает `Response{true/false}`.

---

## 4. Добавление фичи

Разберём на примере **GodMode** (отключение любого урона, аналог NoDeath).

### 4.1 GameFeatureHook.cpp

**ID в enum:**

```cpp
enum FeatureId {
    // ... существующие ...
    FeatureGodMode = 63,   // новый ID
    FeatureCount = 64,    // было 63
};
```

**Атомик-состояние:**

```cpp
std::atomic<bool> gGodMode(false);
```

**applyFeatureChange:**

```cpp
case FeatureGodMode:
    gGodMode.store(enabled);
    if (enabled) requestHooks(kHookDamage);
    break;
```

**getFeatureBool:**

```cpp
case FeatureGodMode: return gGodMode.load();
```

**Хук-функция:**

```cpp
void (*oldApplyDamage)(void*, int, const MethodInfo*) = nullptr;

void godModeDamage(void* instance, int amount, const MethodInfo* method) {
    if (getFeatureBool(FeatureGodMode)) return;   // гасим урон
    oldApplyDamage(instance, amount, method);     // или оригинал
}
```

**HookSpec:**

```cpp
// addrApplyDamage должен быть зарезолвлен в resolveFunctions()
void* addrApplyDamage = nullptr;

{kHookDamage, &addrApplyDamage,
 reinterpret_cast<void*>(godModeDamage),
 reinterpret_cast<void**>(&oldApplyDamage)},
```

**Адрес в resolveFunctions():**

```cpp
void resolveFunctions() {
    // ...
    addrApplyDamage = resolveGame("PlayerScript", "ApplyDamage", 1);
    //                                         ^класс   ^метод  ^argc
    FBLOG("resolveGame(ApplyDamage) = %p", addrApplyDamage);
}
```

### 4.2 Client.cpp

**Строка в GetFeatureList() — строго в конец массива (индекс 63):**

```cpp
const char* features[] = {
    // ... все 63 существующие строки ...
    // FeatureId=63:
    OBFUSCATE("Toggle_God mode"),
};
```

Форматы строк:

```
Toggle_<Название>                       — переключатель
Toggle_<Название>?TRUE                  — включён по умолчанию
SeekBar_<Название>_<min>_<max>          — слайдер
Spinner_<Название>_<a,b,c>              — выпадающий список
ColorPicker_<Название>                  — выбор цвета
Info_<Текст>                            — текст (underscores вместо пробелов)
```

### 4.3 Menu.java

**ID в категорию:**

```java
// CATEGORY_INDEXES — в нужную категорию, например PLAYER:
{0, 14, 23, 28, 24, 20, 21, 18, 19, 63},  // 63 = GodMode
```

### 4.4 Отладка после сборки

1. Запусти игру через BlackBox
2. Открой меню (кнопка ◉)
3. Проверь `Diag()` → `sock:1` (сокет подключен)
4. Включи GodMode → в логе:

```
server req mode=-2 feat=63 b=1
applyFeatureChange feat=63 enabled=1 value=0
```

5. Если `hook failed` — адрес не найден. Добавь:

```cpp
FBLOG("resolveGame(ApplyDamage) = %p", addrApplyDamage);
```

---

## 5. Поиск оффсетов

### 5.1 Главный принцип

**НИКОГДА** не хардкодь адреса:

```cpp
void* addr = (void*)(0x7a4f2e1234ULL);  // ломается при каждом обновлении
```

**ВСЕГДА** используй динамический поиск:

```cpp
void* addr = Il2CppGetMethodOffset(kGameImage, "", "PlayerScript", "ApplyDamage", 1);
```

При обновлении игры адрес меняется, но имя метода остаётся (почти всегда).

### 5.2 Инструменты

| Инструмент | Назначение |
|-----------|-----------|
| **IL2CPP Dumper** (Perfare) | Дамп всех классов/методов/полей |
| **dnSpy / ILSpy / Rider** | Декомпиляция C#-кода |
| **GameGuardian** | Поиск значений в живом процессе |
| **Frida** | Хуки на лету без перекомпиляции |
| **IDA Pro / Ghidra** | Статический анализ libil2cpp.so |

### 5.3 IL2CPP Dumper — пошагово

```bash
# 1. Забрать с устройства
adb pull /data/app/com.Nobodyshot.kuboom/lib/arm64/libil2cpp.so ./
adb pull /data/app/com.Nobodyshot.kuboom/files/global-metadata.dat ./

# 2. На ПК (Python 3.8+)
git clone https://github.com/Perfare/Il2CppDumper.git
cd Il2CppDumper
python Il2CppDumper.py ./libil2cpp.so ./global-metadata.dat ./output

# 3. Смотреть
cd output
# dummyDll/Assembly-CSharp.dll — открыть в dnSpy
# script.json — адреса
```

### 5.4 Как искать метод

1. Открываешь `dummyDll/Assembly-CSharp.dll` в dnSpy
2. Ищешь класс `PlayerScript`
3. Смотришь методы:

```
PlayerScript : MonoBehaviour
  bool get_islocal()              // property, 0 args
  void LocalUpdate()               // 0 args
  void Update()                    // 0 args
  void ApplyDamage(int amount)     // 1 arg
  void Die()                       // 0 args
  float health                     // field
```

4. В `script.json` смотришь адрес (RVA).

### 5.5 Как использовать адрес

```cpp
// Il2CppGetMethodOffset(image, namespace, class, method, argc)
void* addr = Il2CppGetMethodOffset(
    kGameImage,          // = "GameAssembly"
    "",                  // namespace (пусто для большинства)
    "PlayerScript",      // класс
    "ApplyDamage",       // метод
    1                    // argc — число параметров
);

// Il2CppGetMethodInfo — больше инфы
const MethodInfo* mi = Il2CppGetMethodInfo(kGameImage, "", "PlayerScript", "ApplyDamage", 1);
if (mi != nullptr) {
    void* addr = reinterpret_cast<void*>(mi->methodPointer);
}

// Il2CppGetFieldOffset — для полей
size_t offset = Il2CppGetFieldOffset(kGameImage, "", "PlayerScript", "health");
if (offset == (size_t)-1) {
    // не найдено — попробуй другое имя
}
```

### 5.6 Как искать поле

В dnSpy: клик на поле `health` → offset (например `0x1A4`).

```cpp
size_t offset = Il2CppGetFieldOffset(kGameImage, "", "PlayerScript", "health");
// offset == (size_t)-1 если не найдено
int hp = *(int*)((char*)playerScript + offset);
```

### 5.7 Если имя не совпадает

```cpp
// Пробуем разные варианты
resolveGame("PlayerScript", "ApplyDamage", 1);
resolveGame("PlayerScript", "ApplyDmg", 1);
resolveGame("CharacterController", "ApplyDamage", 1);

// Для свойств — prefix "get_"
resolveGame("PlayerScript", "get_health", 0);   // getter, 0 args
resolveGame("PlayerScript", "set_health", 1);   // setter, 1 arg
```

---

## 6. Отладка и диагностика

### 6.1 Логи

Все логи через `FBLOG` (тег `InjectLog`):

```cpp
FBLOG("godMode: enabled=%d", enabled);
FBLOG("resolveGame(ApplyDamage) = %p", addr);
FBLOG("hook failed bit=%llu target=%p", ...);
```

Файл: `/storage/emulated/0/Download/logs/injectarm_log_YYYYMMDD_HHMMSS.txt`

```bash
# На устройстве
adb shell "ls -t /storage/emulated/0/Download/logs/ | head -3"
adb pull /storage/emulated/0/Download/logs/injectarm_log_20261206_095944.txt

# В реальном времени
adb shell "logcat -s InjectLog"
```

### 6.2 Диагностика из меню

- `Diag()` → `sock:1` (подключен) или `sock:0`
- Кнопка **Logs** (id=-200) — читает лог из `Download/logs/`
- Кнопка **Force load menu** (id=-100) — принудительно показать меню

### 6.3 Частые симптомы и решения

| Симптом | Причина | Решение |
|---------|---------|---------|
| Toggle нажат — эффекта нет | Строка не на позиции FeatureId | GodMode строка должна быть 64-й (индекс 63) |
| `hook failed bit=X` | `addrXxx == nullptr` | FBLOG с адресом; проверить имя класса/метода |
| `resolveGame → 0x0` | Опечатка или неправильный argc | Смотреть в dnSpy точное имя и число параметров |
| ESP мигает | `gLocalPlayer` определён неверно | `LocalUpdate` — authority; смотреть `local changed` |
| Крэш при выходе из матча | Указатели стали nullptr | `refreshScenePlayers` очищает список при `found[0]==0` |
| Chams не применяются (`head=0x0`) | Поле `+0x508` пустое | Использовать `skin=+0x500` или `GetComponentsInChildren` |
| `sock:0` | Не тот пакет | Проверить `INJECT_TARGET_PACKAGE` в protocol.h |

---

## 7. GUI

### 7.1 Файлы UI

| Файл | Роль |
|------|------|
| `Menu.java` | Основной layout, цветовая схема, категории |
| `SnowView.java` | Анимированный фон (жидкое стекло) |
| `IceSwitch.java` | Кастомный toggle-переключатель |
| `Preferences.java` | Сохранение/загрузка настроек |
| `Launcher.java` | Service, запускающий меню |

### 7.2 Цветовая палитра (Menu.java, блок констант)

```java
int TEXT_COLOR      = Color.parseColor("#ECF8FF");   // основной текст
int TEXT_MUTED      = Color.parseColor("#9AB7CE");     // приглушённый
int MENU_BG_COLOR   = Color.parseColor("#33080F16");   // полупрозрачный фон
int ACCENT          = Color.parseColor("#6FE3FF");     // светлый голубой акцент
int ACCENT_2        = Color.parseColor("#7A7CFF");     // фиолетовый акцент
int ACCENT_DIM      = Color.parseColor("#556FE3FF");   // приглушённый акцент
int ROW_BG          = Color.parseColor("#3D14212D");   // фон карточки строки
int ROW_BG_PRESSED  = Color.parseColor("#66203345");   // нажатая строка
int ROW_BORDER      = Color.parseColor("#33AEEBFF");    // граница строки
int PANEL_BORDER    = Color.parseColor("#55AEEBFF");   // граница панели
int BtnON           = Color.parseColor("#2EE59D");     // toggle ON
int BtnOFF          = Color.parseColor("#4A2730");      // toggle OFF
```

Формат: `#AARRGGBB`. Меняешь hex — меняется тема.

### 7.3 Размеры и радиусы

```java
int MENU_WIDTH    = 382;    // ширина меню (dp)
int MENU_HEIGHT   = 220;    // высота (WRAP_CONTENT)
int MENU_CORNER   = 26;      // радиус углов — больше = более "стеклянно"
int OPEN_BTN_SIZE = 68;      // размер кнопки открытия
```

### 7.4 Градиенты

**roundedScrim()** — фон панели:

```java
private GradientDrawable roundedScrim() {
    GradientDrawable gd = new GradientDrawable(
        GradientDrawable.Orientation.TOP_BOTTOM,
        new int[]{
            Color.parseColor("#5C0C1A26"),  // сверху полупрозрачный
            Color.parseColor("#CC081018")   // снизу плотнее
        });
    gd.setCornerRadius(dp(MENU_CORNER));
    gd.setStroke(dp(1), PANEL_BORDER);
    return gd;
}
```

**cardBackground()** — фон каждой строки:

```java
private Drawable cardBackground() {
    GradientDrawable normal = new GradientDrawable(
        GradientDrawable.Orientation.TOP_BOTTOM,
        new int[]{Color.parseColor("#47182836"), Color.parseColor("#33101A24")});
    normal.setCornerRadius(dp(14));
    normal.setStroke(dp(1), ROW_BORDER);

    GradientDrawable pressed = new GradientDrawable(
        GradientDrawable.Orientation.TOP_BOTTOM,
        new int[]{Color.parseColor("#7A254056"), Color.parseColor("#641A2E40")});
    pressed.setCornerRadius(dp(14));
    pressed.setStroke(dp(1), ACCENT_DIM);

    StateListDrawable sl = new StateListDrawable();
    sl.addState(new int[]{android.R.attr.state_pressed}, pressed);
    sl.addState(new int[]{}, normal);
    return sl;
}
```

### 7.5 Как добавить элемент UI

```java
// Toggle (включатель)
Toggle(mods, featureId, "Feature name");

// Slider (ползунок)
Slider(mods, featureId, "Speed", 1, 50, 1);  // min, max, step

// Spinner (выпадающий список)
Spinner(mods, featureId, "Aim bone", new String[]{"Head", "Chest", "Pelvis"});

// Info (текстовая подсказка)
Info(mods, "Some information text");

// Button (кнопка, ID < 0 — системная)
Button(mods, -100, "Force load menu");

// Категория (заголовок группы)
Category(mods, "WEAPONS");
```

Все элементы добавляются в одну из 6 категорий. ID фичи должен быть в
`CATEGORY_INDEXES`.

### 7.6 Новая категория

1. Добавить имя:
   ```java
   final String[] CATEGORIES = {
       "COMBAT", "VISUALS", "WEAPONS", "MOVE", "PLAYER", "MISC"  // + новая
   };
   ```

2. Увеличить массивы:
   ```java
   LinearLayout[] categoryViews = new LinearLayout[7];  // было 6
   TextView[] navButtons = new TextView[7];
   ```

3. Добавить массив ID:
   ```java
   final int[][] CATEGORY_INDEXES = {
       {11, 26, ...},   // COMBAT
       // ...
       {27, 51, 22, 60, 63},  // новая категория
   };
   ```

4. Добавить navButton в `buildCategoryViews()` по аналогии с существующими.

---

## 8. SnowView — анимированный фон

`SnowView.java` рисует анимированный фон через `onDraw(Canvas)`.

### 8.1 Архитектура

```java
// Flake[] — массив из 70 частиц
private static class Flake {
    float x, y, radius, speed, drift, sway, phase, alpha;
    float twinklePhase, twinkleSpeed;
    boolean glow;  // большие частицы светятся
}

// onDraw():
// 1. clipPath(panelPath)       — обрезаем по форме панели
// 2. drawRect + auroraPaint    — градиент фона
// 3. for (flake)               — отрисовка частиц
// 4. drawRoundRect + borderPaint — рамка панели
// 5. postInvalidateOnAnimation() — следующий кадр
```

### 8.2 Как менять анимацию

**Цвет частиц:**

```java
flakePaint.setColor(Color.parseColor("#DDF2FFFF"));  // вместо белых — голубые
```

**Число частиц:**

```java
private static final int FLAKE_COUNT = 70;  // по умолчанию 70
```

**Фон (градиент):**

```java
backgroundPaint.setShader(new LinearGradient(0, 0, 0, h,
    new int[]{
        Color.parseColor("#F20A1620"),  // сверху
        Color.parseColor("#F0060B12")   // снизу
    },
    null, Shader.TileMode.CLAMP));
```

**Aurora (отсвет в углу):**

```java
auroraPaint.setShader(new RadialGradient(
    w * 0.18f, 0f, Math.max(w, h) * 0.75f,
    new int[]{
        Color.argb(60, 111, 227, 255),
        Color.argb(0, 111, 227, 255)
    },
    null, Shader.TileMode.CLAMP));
```

**Скорость падения:**

```java
mExpandedContainer.setSpeedScale(1.5f);  // быстрее (из Menu.java после создания)
```

---

## 9. Чек-лист

Перед коммитом проверь:

- [ ] Новый `FeatureId` в enum, `FeatureCount` увеличен
- [ ] `std::atomic` объявлен
- [ ] `applyFeatureChange`: case + `requestHooks`
- [ ] `getFeatureBool`: case
- [ ] Хук-функция с правильным прототипом
- [ ] `oldXxx` объявлен и передан в `HookSpec`
- [ ] `addrXxx` объявлен и зарезолвлен в `resolveFunctions()`
- [ ] `HookSpec` добавлена в `gHookSpecs`
- [ ] Строка в `GetFeatureList()` на позиции = FeatureId
- [ ] ID добавлен в `CATEGORY_INDEXES`
- [ ] Собран, установлен, `sock:1`
- [ ] Нет `hook failed` для новых хуков
- [ ] Фича работает — проверено по логу

---

## 10. Типичные ошибки

**1. Строка не на своём месте**

Если строка не в конце массива — все фичи после смещаются.
Добавлять **только в конец**, иначе перенумеровывать.

**2. FeatureId не совпадает с позицией**

Включает одну фичу — срабатывает другая.
Сверять позицию массива `features[]` с enum.

**3. Неправильный argc**

Метод с 0 параметров — `argc=0`. С 1 параметром — `argc=1`.
Свойства (getter) — тоже `argc=0`.

**4. Race condition**

`gIl2CppReady` выставляется после инициализации IL2CPP.
Все хуки вызываются только после этого. Не проверять вручную.

**5. Оригинал вызывается когда не надо**

Если хук должен заблокировать вызов — `return` до `oldXxx`.
Если должен модифицировать результат — вызвать `oldXxx`, потом подменить.

---

## Краткая шпаргалка

```
resolveGame(class, method, argc)      — адрес метода в игровом образе
resolveCore(class, method, argc)      — адрес метода в UnityEngine
Il2CppGetMethodOffset(...)            — то же, ниже уровень
Il2CppGetFieldOffset(...)             — оффсет поля в классе
Il2CppGetMethodInfo(...)             — MethodInfo с полной инфой

DobbyHook(target, replacement, original) → 0 — успех
requestHooks(bitmask)  — запросить установку хуков
tryInstallHooks()      — проверить и поставить ожидающие хуки
getFeatureBool(id)     — прочитать состояние фичи
applyFeatureChange(id, enabled, value) — применить изменение из UI
FBLOG("msg %d", var)  → /storage/emulated/0/Download/logs/injectarm_log_*.txt
```

---

## Section 11: GameFeatureHook.cpp Deep Dive

### Hook System Architecture

The `GameFeatureHook.cpp` file implements a comprehensive hook framework for intercepting Unity game method calls at runtime. It uses the Borean Bcore hooking system with `LHooks::hookFunction` to intercept specific Unity engine methods and redirect them to custom handler functions defined in this file.

When the game calls a Unity method (e.g., `PlayerScript.Update()`), the hook system intercepts the call and first executes your custom handler function. Your handler then decides whether to call the original method, skip it entirely, or modify its behavior.

### HookSpec: Feature Declaration Structure

Each feature has a `HookSpec` structure that declares the necessary information for hooking:

```cpp
struct HookSpec {
    const char* className;    // Unity class name
    const char* methodName;    // Method name to hook
    const char* signature;     // Method signature
    void* hookFunc;            // Your handler function
    void* methodPtr;           // Optional: original method pointer
};
```

### The resolveFunctions Array

At the bottom of `GameFeatureHook.cpp` is the `resolveFunctions` array containing 63 entries (one per feature):

```cpp
static HookSpec resolveFunctions[] = {
    { "PlayerScript", "Update", "void Update()", playerUpdate, nullptr },
    { "PlayerScript", "LateUpdate", "void LateUpdate()", playerLateUpdate, nullptr },
    { "PlayerScript", "OnEnable", "void OnEnable()", playerOnEnable, nullptr },
    { "CameraScript", "Update", "void Update()", cameraUpdate, nullptr },
    { "PlayerProjectile", "CreateShot", "void CreateShot()", createShotHook, nullptr },
    { "PlayerHealth", "TakeDamage", "void TakeDamage(Single)", takeDamageHook, nullptr },
    // ... 57 more entries
};
```

When `installGameHooks()` is called during initialization, it iterates through this array and uses `LHooks::hookFunction` for each entry.

### Hook Function Signature

All hook functions follow this signature:
```cpp
void hook(void* instance, const MethodInfo* method)
```

- `instance` — the Unity object the method was called on (the 'this' pointer)
- `method` — metadata about the method

To call the original function, use the stored `oldX` function pointer:
```cpp
oldPlayerUpdate(__this, method); // Call original Update()
```

### applyFeatureChange

When the menu toggles a feature, it calls `applyFeatureChange(featureId, enable)` in GameFeatureHook.cpp:

```cpp
void applyFeatureChange(int featureId, int enable) {
    if (featureId < 0 || featureId >= FeatureCount) return;
    
    featureStates[featureId] = enable;
    
    // For immediate-apply features, apply the change right away
    switch (featureId) {
        case FeatureId::SpeedMultiplier:
            // Update player speed multiplier
            break;
        case FeatureId::DamageMultiplier:
            // Update damage multiplier value
            break;
    }
}
```

### How Chams Works (Feature 49)

The chams hook intercepts `playerSerialize` and applies a custom material to player meshes:

```cpp
static void playerSerialize(Unity::CGameObject* __this, const MethodInfo* method) {
    // Skip local player chams (don't apply to self)
    if (gLocalPlayer != nullptr && __this == gLocalPlayer) {
        return;
    }
    
    // Get renderer component
    auto renderer = __this->GetComponent<Unity::Renderer*>(0x30);
    if (renderer != nullptr) {
        auto materials = renderer->GetMaterials();
        for (int i = 0; i < materials->get_Count(); i++) {
            auto material = materials->get_Item(i);
            // Apply cham material with color
        }
    }
    
    oldPlayerSerialize(__this, method); // Call original
}
```

The chams system tries to find the head bone at offset `+0x508`, and if that fails (as it does in this build), it falls back to body chams at `+0x500`. Body chams are confirmed working with `applied=5` in logs.

### ESP Features (Features 10–48)

ESP features work by drawing 2D overlay elements on the game canvas for each player in `gPlayerList`:

- Feature 35 (EspLine) — draws lines from crosshair to enemies
- Feature 36 (EspBox) — renders a box around enemy players
- Feature 42 (EspName) — shows player names
- Feature 43 (EspHealth) — displays health bars
- Feature 45 (EspSkeleton) — draws skeletal outlines

Each ESP feature is toggled independently via `getFeatureBool(featureId)`.

---

## Section 12: Client.cpp Full JNI/JNI_OnLoad Breakdown

### Purpose of Client.cpp

`Client.cpp` serves as the JNI bridge between the Java GUI layer and the native C++ core. It handles all communication from the Android menu interface to the native hooking and game manipulation code.

### JNI_OnLoad

The `JNI_OnLoad` function is the entry point when the native library is first loaded:

```cpp
JNIEXPORT jint JNICALL JNI_OnLoad(JavaVM* vm, void* reserved) {
    JNIEnv* env;
    if (vm->GetEnv((void**)&env, JNI_VERSION_1_6) != JNI_OK)
        return JNI_VERSION_1_6;
    
    RegisterMenu(env);        // Register Menu.java native methods
    RegisterPreferences(env); // Register Preferences.java methods
    RegisterMain(env);        // Register Main.java methods
    
    return JNI_VERSION_1_6;
}
```

### RegisterMenu

Each `RegisterX` function uses `env->RegisterNatives` to bind Java methods to their C++ implementations:

```cpp
static const JNINativeMethod menuMethods[] = {
    {"connectServer", "(Ljava/lang/String;I)V", (void*)Java_com_android_support_Menu_connectServer},
    {"sendFeature", "(II)V", (void*)Java_com_android_support_Menu_sendFeature},
    {"sendSlider", "(IFI)V", (void*)Java_com_android_support_Menu_sendSlider},
    // ... more methods
};

int RegisterMenu(JNIEnv* env) {
    jclass cls = env->FindClass("com/android/support/Menu");
    return env->RegisterNatives(cls, menuMethods, sizeof(menuMethods)/sizeof(menuMethods[0]));
}
```

### Changes() Function

`Changes()` is called from Java's `Preferences.java` to notify the native layer that a feature has been toggled:

```cpp
extern "C" JNIEXPORT void JNICALL
Java_com_android_support_Menu_Changes(JNIEnv *env, jclass type, jint featureId, jint enabled) {
    applyFeatureChange(featureId, enabled);
}
```

### GetFeatureList

Returns the complete feature list to Java for dynamic UI generation:

```cpp
extern "C" JNIEXPORT jint JNICALL GetFeatureList(JNIEnv *env, jclass type, jobjectArray list) {
    for (int i = 0; i < FeatureCount; i++) {
        jstring name = env->NewStringUTF(features[i]);
        env->SetObjectArrayElement(list, i, name);
    }
    return FeatureCount;
}
```

### Socket Client Architecture

```cpp
class Client {
    int sock;
    struct sockaddr_in server;
    Mutex sendMutex;
    
public:
    bool sendOnce(const char* data, int len);
    bool connectLocked(const char* ip, int port);
    bool Send(const char* data, int len);
    void Close();
    bool isConnected();
};
```

The client auto-reconnects by checking `isConnected()` before each send and calling `connectLocked` if needed. Connection runs in a background thread from `Launcher.java`.

### OBFUSCATE Macro

Strings in `Client.cpp` are XOR-encoded at compile-time using the `OBFUSCATE` macro and decoded at runtime. This is intentional protection — strings in the source appear as garbage, but decode correctly at runtime.

---

## Section 13: Menu.java Build Process

### Menu Architecture

`Menu.java` is the main GUI component implementing a category-based menu system with toggles, sliders, spinners, and buttons.

### Build Flow

```java
@Override
protected void onCreate(Bundle savedInstanceState) {
    super.onCreate(savedInstanceState);
    setContentView(R.layout.activity_menu);
    ButterKnife.bind(this);
    setupMenuConsts();
    buildCategoryViews();
    connectServer(ip, port);
}
```

1. `onCreate` — initializes the menu view
2. `buildCategoryViews` — creates scrollable category layout with feature items
3. `populateFeatures` — adds Toggle/Slider/Spinner items to each category

### Toggle Creation

```java
private View createToggle(int featureId, String name, boolean defaultValue) {
    View view = LayoutInflater.from(this).inflate(R.layout.item_toggle, container, false);
    TextView title = view.findViewById(R.id.toggle_title);
    IceSwitch switch_ = view.findViewById(R.id.toggle_switch);
    
    title.setText(name);
    switch_.setChecked(loadPrefBool(featureId));
    switch_.setOnCheckedChangeListener((buttonView, isChecked) -> {
        changeFeatureBool(featureId, isChecked);
    });
    return view;
}
```

### Slider Creation

```java
private View createSlider(int featureId, String name, int min, int max, int defaultValue) {
    View view = LayoutInflater.from(this).inflate(R.layout.item_slider, container, false);
    TextView title = view.findViewById(R.id.slider_title);
    TextView value = view.findViewById(R.id.slider_value);
    SeekBar seekBar = view.findViewById(R.id.seekbar);
    
    seekBar.setMax(max - min);
    seekBar.setProgress(loadPrefInt(featureId) - min);
    seekBar.setOnSeekBarChangeListener(new SeekBar.OnSeekBarChangeListener() {
        @Override
        public void onProgressChanged(SeekBar seekBar, int progress, boolean fromUser) {
            int val = progress + min;
            value.setText(String.valueOf(val));
            changeFeatureInt(featureId, val);
        }
    });
    return view;
}
```

### Native Methods

```java
public class Menu extends AppCompatActivity {
    static { System.loadLibrary("client"); }
    
    public native void connectServer(String ip, int port);
    public native void sendFeature(int featureId, int enabled);
    public native void sendSlider(int featureId, float value);
    public native void sendSpinner(int featureId, int index);
    public native int getFeatureCount();
    public native String getFeatureName(int index);
    
    public void changeFeatureBool(int featureId, boolean enabled) {
        sendFeature(featureId, enabled ? 1 : 0);
        savePrefBool(featureId, enabled);
    }
}
```

---

## Section 14: Preferences.java SharedPreferences Wrapper

### Role

`Preferences.java` provides a Java wrapper around Android's SharedPreferences for persisting feature states across app restarts.

### Key Methods

```java
public class Preferences {
    private static SharedPreferences prefs;
    
    public static void init(Context context) {
        prefs = context.getSharedPreferences("injectarm_prefs", MODE_PRIVATE);
    }
    
    public static void savePrefBool(int featureId, boolean value) {
        prefs.edit().putBoolean("feat_" + featureId, value).apply();
    }
    
    public static boolean loadPrefBool(int featureId) {
        return prefs.getBoolean("feat_" + featureId, false);
    }
    
    public static void savePrefInt(int featureId, int value) {
        prefs.edit().putInt("feat_int_" + featureId, value).apply();
    }
    
    public static int loadPrefInt(int featureId, int defaultVal) {
        return prefs.getInt("feat_int_" + featureId, defaultVal);
    }
}
```

### Integration with Native Layer

When a feature changes, both the native layer and preferences are updated:

```java
public static void changeFeatureBool(int featureId, boolean enabled) {
    Changes(featureId, enabled ? 1 : 0);  // Update native hook system
    savePrefBool(featureId, enabled);     // Persist to SharedPreferences
}
```

The `Changes` native method calls through to `GameFeatureHook.cpp`'s `applyFeatureChange`.

---

## Section 15: Launcher.java Service Lifecycle

### Service Purpose

`Launcher.java` runs as an Android Service that starts when the user launches the cheat. It creates a floating menu button, connects to the native server component, and manages the overall application lifecycle.

### onCreate Initialization

```java
public class Launcher extends Service {
    private static final String ip = "127.0.0.1";
    private static final int port = 1337;
    
    @Override
    public void onCreate() {
        super.onCreate();
        Preferences.init(this);
        
        // Start server in background thread
        new Thread(() -> run()).start();
        
        // Connect client to server
        connectThread();
        
        // Show floating button
        showFloatingButton();
    }
}
```

### Floating Button Creation

```java
private void showFloatingButton() {
    windowManager = (WindowManager) getSystemService(WINDOW_SERVICE);
    LayoutInflater inflater = LayoutInflater.from(this);
    floatingView = inflater.inflate(R.layout.floating_button, null);
    
    params = new WindowManager.LayoutParams(
        WindowManager.LayoutParams.WRAP_CONTENT,
        WindowManager.LayoutParams.WRAP_CONTENT,
        WindowManager.LayoutParams.TYPE_APPLICATION_OVERLAY,
        WindowManager.LayoutParams.FLAG_NOT_FOCUSABLE,
        PixelFormat.TRANSLUCENT
    );
    params.gravity = Gravity.TOP | Gravity.END;
    
    floatingView.setOnClickListener(v -> {
        Intent intent = new Intent(this, Menu.class);
        startActivity(intent);
    });
    
    windowManager.addView(floatingView, params);
}
```

### onDestroy Cleanup

```java
@Override
public void onDestroy() {
    super.onDestroy();
    if (windowManager != null && floatingView != null) {
        windowManager.removeView(floatingView);
    }
    disconnectServer();
}
```

---

## Section 16: SnowView Full Animation System

### SnowView Purpose

`SnowView` is a custom `View` that renders an animated aurora/snow background for the menu. It uses a `Flake` particle system and hardware-accelerated canvas rendering.

### Flake Particle Structure

```java
private static class Flake {
    float x, y;              // Current position
    float speed;             // Fall speed
    float radius;            // Circle radius
    float opacity;           // Alpha value
    int color;               // RGBA color
    float swayPhase;         // Sway animation phase
    float swayAmplitude;     // Sway distance
}
```

### Animation Loop (Choreographer.FrameCallback)

```java
@Override
protected void onAttachedToWindow() {
    super.onAttachedToWindow();
    callback = new Choreographer.FrameCallback() {
        @Override
        public void doFrame(long frameTimeNanos) {
            updateFlakes();
            invalidate();
            Choreographer.getInstance().postFrameCallback(this);
        }
    };
    Choreographer.getInstance().postFrameCallback(callback);
}

@Override
protected void onDetachedFromWindow() {
    super.onDetachedFromWindow();
    Choreographer.getInstance().removeFrameCallback(callback);
}
```

### Rendering Pipeline (onDraw)

```java
@Override
protected void onDraw(Canvas canvas) {
    drawBackground(canvas);    // Layer 1: gradient
    drawAurora(canvas);       // Layer 2: aurora waves
    drawVignette(canvas);     // Layer 3: vignette
    drawFlakes(canvas);       // Layer 4: snowflakes
    drawBorder(canvas);       // Layer 5: border
}
```

### Aurora Rendering

```java
private void drawAurora(Canvas canvas) {
    float w = getWidth();
    float h = getHeight();
    
    for (int i = 0; i < 5; i++) {
        Path path = new Path();
        path.moveTo(0, h * 0.5f);
        
        for (float x = 0; x <= w; x += 20) {
            float y = h * 0.5f + (float)Math.sin(x * 0.01 + time + i) * h * 0.1f;
            path.lineTo(x, y);
        }
        
        Paint auroraPaint = new Paint();
        auroraPaint.setShader(new LinearGradient(0, 0, 0, h, 
            Color.argb(30 + i*5, 127, 255, 255),
            Color.argb(0, 127, 255, 255),
            Shader.TileMode.CLAMP));
        auroraPaint.setStyle(Paint.Style.STROKE);
        auroraPaint.setStrokeWidth(40 + i * 15);
        
        canvas.drawPath(path, auroraPaint);
    }
}
```

### Flake Update Logic

```java
private void updateFlakes() {
    time += 0.016f; // ~60fps timestep
    
    for (Flake flake : flakes) {
        flake.y += flake.speed;                              // Vertical fall
        flake.x += Math.sin(flake.swayPhase) * flake.swayAmplitude; // Sway
        flake.swayPhase += 0.02f;
        
        // Respawn at top if fallen below view
        if (flake.y > getHeight()) {
            flake.y = -flake.radius * 2;
            flake.x = (float) Math.random() * getWidth();
        }
    }
}
```

---

## Section 17: IceSwitch Custom Toggle

### Purpose

`IceSwitch.java` is a custom toggle switch widget with animated thumb and accent color styling that matches the liquid glass theme.

### Key Components

```java
public class IceSwitch extends AppCompatCheckBox {
    private int thumbRadius = 20;
    private int trackHeight = 24;
    private int accentColor = Color.parseColor("#6FE3FF");
    private int offColor = Color.parseColor("#4D6B7A7A");
    
    // Animated thumb position (0 = off, 1 = on)
    private float thumbPosition = 0f;
}
```

### Animation

Thumb position is animated using a `ValueAnimator`:
```java
ValueAnimator animator = ValueAnimator.ofFloat(0f, 1f);
animator.addUpdateListener(animation -> {
    thumbPosition = (float) animation.getAnimatedValue();
    invalidate();
});
animator.setDuration(200).start();
```

### Drawing

The `onDraw` method renders:
1. Track (rounded rectangle background)
2. Thumb (animated circle)
3. Checkmark glyph when enabled

### Usage in Menu

```java
IceSwitch switch_ = view.findViewById(R.id.toggle_switch);
switch_.setChecked(loadPrefBool(featureId));
switch_.setOnCheckedChangeListener((buttonView, isChecked) -> {
    changeFeatureBool(featureId, isChecked);
});
```

---

## Section 18: Complete Chams Walkthrough

### Overview

Chams (feature 49) applies a custom material to player meshes to make them visible through walls or to give them a distinctive appearance. In this build, head chams (`+0x508`) are empty, but body chams (`+0x500`) work correctly.

### Hook Target

The chams hook is on `PlayerScript.Serialize` (called `playerSerialize`). This method is called whenever a player's representation needs to be serialized for rendering.

### Implementation

```cpp
static void playerSerialize(Unity::CGameObject* __this, const MethodInfo* method) {
    // Skip local player - don't apply chams to yourself
    if (gLocalPlayer != nullptr && __this == gLocalPlayer) {
        oldPlayerSerialize(__this, method);
        return;
    }
    
    // Check if chams feature is enabled
    if (!getFeatureBool(FeatureId::Chams)) {
        oldPlayerSerialize(__this, method);
        return;
    }
    
    // Get renderer at offset 0x30 (Renderer component)
    auto renderer = __this->GetComponent<Unity::Renderer*>(0x30);
    if (renderer == nullptr) {
        oldPlayerSerialize(__this, method);
        return;
    }
    
    // Get materials array
    auto materials = renderer->GetMaterials();
    if (materials == nullptr) {
        oldPlayerSerialize(__this, method);
        return;
    }
    
    // Apply cham material to each material slot
    for (int i = 0; i < materials->get_Count(); i++) {
        auto material = materials->get_Item(i);
        if (material != nullptr) {
            // Apply custom shader material
            material->SetColor("_Color", Unity::Color(1f, 0f, 0f, 1f));
            material->SetFloat("_Mode", 1f); // Transparent mode
        }
    }
    
    oldPlayerSerialize(__this, method);
}
```

### Field Offsets

- `skin = +0x500` — body mesh renderer (working in this build)
- `head = +0x508` — head bone transform (empty, returns nullptr)

### Diagnostics

Add logging to debug chams issues:
```cpp
FBLOG("Chams", "renderer=0x%llx", (uint64_t)renderer);
FBLOG("Chams", "materials=0x%llx count=%d", (uint64_t)materials, 
      materials ? materials->get_Count() : 0);
FBLOG("Chams", "applied=%d", appliedCount);
```

### If Head Chams Are Needed

If you need head chams working, you can use `GetComponentsInChildren`:
```cpp
auto renderers = __this->GetComponentsInChildren<Unity::Renderer*>();
for (int i = 0; i < renderers->get_Count(); i++) {
    auto r = renderers->get_Item(i);
    // Apply chams to each renderer
}
```

---

## Section 19: Game Update Strategy

### When the Game Updates

When the game receives an update (new APK), offsets and method signatures may change. Here's how to adapt:

### Step 1: Get New APK

Download the updated APK and extract it:
```bash
unzip game.apk -d game_extracted/
./il2cppdumper game_extracted/lib/arm64-v8a/libil2cpp.so game_extracted/
```

This produces `dump.cpp` with class/method information.

### Step 2: Compare Offsets

Compare new offsets with your current offsets:

| Item | Old Offset | New Offset | Status |
|------|-----------|-------------|--------|
| PlayerScript.Update | 0x1A2B3C | 0x1A3D4E | Changed |
| PlayerScript.Serialize | 0x2C3D4E | 0x2C3D4E | Same |
| PlayerHealth.TakeDamage | 0x3D4E5F | 0x3E506A | Changed |

### Step 3: Update Hook Specs

Update `resolveFunctions` in `GameFeatureHook.cpp`:
```cpp
static HookSpec resolveFunctions[] = {
    // Update class/method names and signatures
    { "PlayerScript", "Update", "void Update()", playerUpdate, nullptr },
    { "PlayerScript", "LateUpdate", "void LateUpdate()", playerLateUpdate, nullptr },
    // etc.
};
```

### Step 4: Use Dynamic Offset Resolution

Always prefer `Il2CppGetMethodOffset` over hardcoded addresses:
```cpp
// Good: dynamic resolution
uint64_t offset = Il2CppGetMethodOffset("PlayerScript", "Update", 0);
hookFunction("PlayerScript", "Update", "void Update()", myHook, nullptr);

// Avoid: hardcoded offset
uint64_t addr = base + 0x1A2B3C;  // Will break on update
```

### Step 5: Test Each Feature

After updating, systematically test each feature:

1. **Connectivity** — does the menu open?
2. **Toggle features** — do they activate without crash?
3. **ESP/Chams** — do overlays/materials apply?
4. **Aimbot** — does targeting work?

### Keeping Offsets Stable

Some strategies to minimize update breakage:

- **Hook abstract interfaces** rather than concrete classes
- **Use method signatures** (Il2CppGetMethodOffset with full signature) instead of names
- **Avoid hooking constructors** (often change between versions)
- **Hook Update/LateUpdate** on well-established classes

---

## Section 20: Advanced Debugging Techniques

### Reading Logs

All logs go to `/storage/emulated/0/Download/logs/injectarm_log_*.txt`. Read them with:
```bash
cat /storage/emulated/0/Download/logs/injectarm_log_*.txt | tail -100
```

### Adding Custom FBLOG

```cpp
FBLOG("MyTag", "value=%d str=%s", intValue, strValue);
```

### Using LLDB for Dynamic Analysis

Attach lldb to the game process:
```bash
adb attach <pid>
breakpoint set --name PlayerScript.Update
breakpoint list
```

### Common Log Messages and What They Mean

| Log | Meaning |
|-----|---------|
| `Chams applied=N` | Chams successfully applied to N renderers |
| `Chams renderer=0x0` | Renderer component not found — wrong offset |
| `hook failed: class not found` | Class name mismatch — check dump.cpp |
| `gLocalPlayer=0x0` | Local player not yet discovered |
| `refresh: found=N` | Player discovery found N players |

### Memory Inspection

Use `/proc/self/maps` to find loaded libraries:
```bash
cat /proc/self/maps | grep libil2cpp
```

### Null Pointer Checklist

When encountering nullptr crashes:
1. Is the target object valid? (check with `__this != nullptr`)
2. Is the component present? (try alternative offsets)
3. Is the method being called? (add FBLOG at entry)
4. Is the player in the correct state? (not dead, not spectators)

### Safe Access Pattern

```cpp
if (__this != nullptr) {
    auto renderer = __this->GetComponent<Unity::Renderer*>(0x30);
    if (renderer != nullptr) {
        auto materials = renderer->GetMaterials();
        if (materials != nullptr && materials->get_Count() > 0) {
            // Safe to access materials
        }
    }
}
```

---

## Section 21: Complete Feature Walkthrough — Adding a New Feature

Let's add feature 63 (SpamChat) that automatically sends chat messages.

### Step 1: Add FeatureId

In `GameFeatureHook.h` or the enum section:
```cpp
// Add after EspColor=62
SpamChat=63,
FeatureCount=64  // Update total count
```

### Step 2: Add Feature State

In `GameFeatureHook.cpp`:
```cpp
// Add to featureStates array initialization
bool featureStates[FeatureCount] = { false };
```

### Step 3: Add Hook

```cpp
static void playerSendChat(Unity::CGameObject* __this, const MethodInfo* method) {
    if (getFeatureBool(SpamChat)) {
        // Send spam message
        auto text = Il2CppString::Create("Hello from cheat!");
        // Call the original send chat method
        oldPlayerSendChat(__this, method);
    } else {
        oldPlayerSendChat(__this, method);
    }
}
```

### Step 4: Register in resolveFunctions

```cpp
static HookSpec resolveFunctions[] = {
    // ... existing entries ...
    { "PlayerChat", "SendMessage", "void SendMessage(String)", playerSendChat, nullptr },
};
```

### Step 5: Add UI in Menu.java

```java
// In populateFeatures or appropriate category
View spamChatToggle = createToggle(63, "Spam Chat", false);
categoryContainer.addView(spamChatToggle);
```

### Step 6: Test

1. Build and deploy
2. Enable SpamChat toggle
3. Send a chat message manually
4. Verify spam message is sent

### Step 7: Refine

Based on testing, you may need to:
- Add delay between spam messages
- Add toggle for spam message content
- Handle rate limiting

---

## Appendix: Quick Reference Cheat Sheet

### Common Hook Targets
| Class | Method | Purpose |
|-------|--------|---------|
| PlayerScript | Update | Every frame logic |
| PlayerScript | LateUpdate | Post-update logic |
| PlayerScript | OnEnable | Enable/disable events |
| PlayerProjectile | CreateShot | Weapon firing |
| PlayerHealth | TakeDamage | Damage handling |
| CameraScript | Update | Camera control |

### Logging
```cpp
FBLOG("Tag", "format %d", value);
```
Output: `/storage/emulated/0/Download/logs/injectarm_log_*.txt`

### Feature Toggles
```cpp
if (getFeatureBool(FeatureId::SomeFeature)) {
    // Feature is enabled
}
```

### Getting Methods
```cpp
Il2CppGetMethodOffset("ClassName", "MethodName", 0);
Il2CppGetMethodInfo("ClassName", "MethodName", "void Method()");
```

### Getting Fields
```cpp
Il2CppGetFieldOffset("ClassName", "fieldName");
```

### Creating Objects
```cpp
auto obj = Il2CppCreateClassInstance("ClassName");
auto str = Il2CppString::Create("Hello");
```

### Checkpoints
- Always check `__this != nullptr` before accessing
- Always check component exists before using
- Use `oldX(__this, method)` to call original
- Log entry/exit of hook functions for debugging
- Test features individually before combining

