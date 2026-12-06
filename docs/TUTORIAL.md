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
