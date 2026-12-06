# Туториал: свой чит на основе injectARM+

> ⚠️ **Только для обучения.** Модификация онлайн-игр нарушает правила сервисов, может нарушать
> закон и приводит к бану. Используй материал на своих приложениях/приватных серверах и только там,
> где у тебя есть разрешение. Автор проекта не несёт ответственности за твои действия.

Этот документ объясняет, как устроен `injectARM+` и как на его основе собрать собственный чит:
от кнопки в плавающем меню до хука метода в IL2CPP-игре.

---

## 1. Как это работает (общая схема)

```
 ┌──────────────────────────────┐        unix socket "injectarmplus"        ┌───────────────────────────────┐
 │  UI (Java)                   │  Request{Mode,value,boolean,intValue,     │  Нативка в процессе игры       │
 │  app/.../support/Menu.java   │            package}                       │  Bcore/src/main/cpp/Server     │
 │  Preferences.Changes(...)    │  ───────────────────────────────────────▶ │  Server.cpp → applyFeatureChange│
 └──────────────┬───────────────┘                                           └───────────────┬───────────────┘
                │ JNI                                                                        │ DobbyHook
                ▼                                                                            ▼
 ┌──────────────────────────────┐                                           ┌───────────────────────────────┐
 │  JNI-клиент                  │                                           │  Хуки IL2CPP                   │
 │  app/src/main/jni/Client     │                                           │  Bcore/.../Hook/GameFeatureHook│
 │  Client.cpp → Send()         │                                           │  getFeatureBool(...) в хуках   │
 └──────────────────────────────┘                                           └───────────────────────────────┘
```

Ключевая идея: **UI и чит живут в разных процессах**. Меню — обычное Android-приложение с overlay,
а хук-библиотека загружается внутрь виртуализированной игры (`BlackBox`). Общаются они по
локальному unix-сокету. Поэтому меню не падает вместе с игрой, а фичи можно включать/выключать
на лету.

---

## 2. Карта модулей

| Путь | Роль |
|------|------|
| `app/src/main/java/com/android/support/Menu.java` | Плавающее меню: вёрстка, категории, переключатели |
| `app/src/main/java/com/android/support/Preferences.java` | Хранилище настроек + `native Changes(...)` |
| `app/src/main/java/com/android/support/SnowView.java` | Анимированный фон панели (liquid glass) |
| `app/src/main/java/com/android/support/IceSwitch.java` | Кастомный переключатель on/off |
| `app/src/main/java/com/android/support/Launcher.java` | Service, который поднимает меню и коннект |
| `app/src/main/jni/Client/Client.cpp` | Регистрирует JNI-методы, шлёт `Request` в сокет |
| `app/src/main/jni/Client/Sources/Socket/` | Клиентский сокет |
| `Bcore/src/main/cpp/Server/Server.cpp` | Серверная сторона сокета в процессе игры |
| `Bcore/src/main/cpp/Server/Sources/Socket/protocol.h` | Общий протокол (`Request`/`Response`, режимы) |
| `Bcore/src/main/cpp/Hook/GameFeatureHook.cpp` | Все фичи: состояние, хуки, применение |
| `Bcore/src/main/cpp/SDK/Unity/Il2Cpp.h` | Хелперы `Il2CppGetMethodOffset`, `...FieldOffset` и т.д. |
| `Bcore/src/main/cpp/Utils/FbLog.h` | Логи `FBLOG` (тег `InjectLog`) |
| `app/src/main/jni/Android.mk` | Сборка нативной части меню |
| `Bcore/src/main/cpp/Android.mk` | Сборка нативной части хука |

---

## 3. Сборка

```bash
# APK-инжектор (меню)
./gradlew :app:assembleDebug

# нативные библиотеки собираются через NDK при сборке app/Bcore
# (нужны Android NDK + CMake/nkd-build, см. build.gradle модулей)
```

Целевой пакет задаётся в одном месте — `Bcore/src/main/cpp/Server/Sources/Socket/protocol.h`:

```c
#define INJECT_TARGET_PACKAGE "com.Nobodyshot.kuboom"
```

Меняешь игру — меняешь эту строку и набор хуков.

---

## 4. Протокол

Файл `protocol.h`:

```c
#define INJECT_SOCKET_NAME  "injectarmplus"
#define INJECT_TARGET_PACKAGE "com.Nobodyshot.kuboom"

enum Mode { InitMode = -1, HackMode = -2, StopMode = -3 };

struct Request {
    int  Mode;         // Init / Hack / Stop
    int  value;        // номер фичи (FeatureId) в HackMode
    bool boolean;      // вкл/выкл для Toggle
    int  intValue;     // число для SeekBar/Spinner/ColorPicker
    char package[64];  // пакет, для которого предназначен запрос
};

struct Response { bool Success; };
```

- Клиент (`Send`) шлёт `Request`, ждёт `Response`.
- Сервер проверяет `package == INJECT_TARGET_PACKAGE`, иначе игнорирует/отвечает `false`.
- `InitMode` — «я подключился», `StopMode` — «отключись и заверши поток».

---

## 5. Путь одной фичи (от кнопки до хука)

1. **UI** (`Menu.java`) рисует строку и при действии вызывает
   `Preferences.changeFeatureBool/Int(...)`.
2. **Preferences.java** дергает нативный `Changes(context, fNum, fName, value, bool, str)`.
3. **Client.cpp → Changes()** формирует `Request` и вызывает `Send(HackMode, featNum, boolean, value)`.
4. **Socket** доставляет `Request` в процесс игры.
5. **Server.cpp** ловит запрос, проверяет пакет и вызывает
   `injectarmplus::applyFeatureChange(feature, enabled, value)`.
6. **GameFeatureHook.cpp**:
   - сохраняет состояние в `std::atomic` (`gAimbot`, `gNoDeath`, ...);
   - при включении зовёт `requestHooks(...)` — ставит нужные хуки через Dobby;
   - хук-функция читает `getFeatureBool(FeatureId)` и меняет поведение, вызывая оригинал через `oldX(instance, method)`.

---

## 6. Таблица Feature ID

Номер фичи = её индекс в массиве `features[]` в `Client.cpp::GetFeatureList` и он же `FeatureId`
в `GameFeatureHook.cpp`. **Порядок обязан совпадать.**

| ID | Фича | ID | Фича |
|----|------|----|------|
| 0 | No death | 32 | Jump multiplier (SeekBar) |
| 1 | Infinite ammo | 33 | Underground depth (SeekBar) |
| 2 | No recoil | 34 | Aim bone (Spinner) |
| 3 | No spread | 35 | ESP line |
| 4 | Fast reload | 36 | ESP box |
| 5 | No fall damage | 37 | Silent aim 360 |
| 6 | Super jump | 38 | Silent aim screen FOV |
| 7 | Speed multiplier | 39 | Silent aim LOS |
| 8 | Damage multiplier | 40 | Aim FOV |
| 9 | Weapon damage | 41 | Screen radius |
| 10 | ESP | 42 | ESP name |
| 11 | Aimbot | 43 | ESP health |
| 12 | Rapid fire | 44 | ESP weapon |
| 13 | Always silenced | 45 | ESP skeleton |
| 14 | Auto respawn | 46 | ESP distance |
| 15 | Fly hack | 47 | ESP radar |
| 16 | Climb jumping | 48 | Radar range |
| 17 | Fly speed | 49 | Chams |
| 18 | Spin bot | 50 | Black sky |
| 19 | Spin speed | 51 | Device spoofer |
| 20 | Giant enemy | 52 | ESP offscreen arrows |
| 21 | Giant size | 53 | ESP outline |
| 22 | Anti-cheat bypass | 54 | Line position |
| 23 | Unlocked skins | 55 | ESP teammates |
| 24 | TeleKill | 56 | Aimbot FOV circle |
| 25 | Underground | 57 | Aim smoothing |
| 26 | Auto fire aim | 58 | Crosshair |
| 27 | Killfeed spoofer | 59 | FPS counter |
| 28 | Teleport player | 60 | Watermark |
| 29 | ESP distance | 61 | Camera FOV |
| 30 | Aim distance | 62 | ESP color |
| 31 | Auto fire delay | | |

`FeatureCount = 63` — не забывай увеличивать при добавлении новой фичи.

---

## 7. Добавляем новую фичу (пример)

Допустим, хотим `No death`-подобную фичу «God mode» (пример абстрактный, показываю все слои).

### 7.1. Регистрируем ID в нативке

`Bcore/src/main/cpp/Hook/GameFeatureHook.cpp`:

```cpp
enum FeatureId {
    // ... существующие ...
    FeatureGodMode = 63,   // новый номер
    FeatureCount = 64,     // было 63 → стало 64
};
```

### 7.2. Состояние + apply + get

```cpp
std::atomic<bool> gGodMode(false);

void applyFeatureChange(int feature, bool enabled, int value) {
    switch (feature) {
        // ...
        case FeatureGodMode:
            gGodMode.store(enabled);
            if (enabled) requestHooks(kHookDamage);   // или свой бит
            break;
    }
}

bool getFeatureBool(int feature) {
    switch (feature) {
        // ...
        case FeatureGodMode: return gGodMode.load();
    }
    return false;
}
```

### 7.3. Хук метода IL2CPP

Паттерн сигнатуры: `void hook(void* instance, const MethodInfo* method)`,
оригинал — `oldX(instance, method)`.

```cpp
void (*oldApplyDamage)(void*, int, const MethodInfo*) = nullptr; // под свою сигнатуру

void godModeDamage(void* instance, int amount, const MethodInfo* method) {
    if (getFeatureBool(FeatureGodMode)) return;   // гасим урон
    oldApplyDamage(instance, amount, method);
}
```

Зарегистрируй адрес и хук:

```cpp
void* addrApplyDamage = nullptr; // уже есть в проекте для kHookDamage

HookSpec gHookSpecs[] = {
    // ...
    {kHookDamage, &addrApplyDamage,
     reinterpret_cast<void*>(godModeDamage),
     reinterpret_cast<void**>(&oldApplyDamage)},
};
```

И резолвинг адреса в `resolveFunctions()`:

```cpp
addrApplyDamage = resolveGame("PlayerScript", "ApplyDamage", 1); // подставь реальные класс/метод/аргументы
```

> Оффсеты лучше искать динамически (`Il2CppGetMethodOffset`), а не хардкодить
> `libil2cpp.so + 0x...` — бинарники игры обновляются.

### 7.4. Регистрируем фичу в UI

`app/src/main/jni/Client/Client.cpp` → `GetFeatureList()` — **добавь строку В КОНЕЦ** (если это
новый ID = 63), иначе сместятся все номера:

```cpp
OBFUSCATE("Toggle_God mode"),
```

Формат строки задаёт тип контрола:
- `"Toggle_<Название>"` — on/off;
- `"Toggle_<Название>?TRUE"` — включён по умолчанию;
- `"SeekBar_<Название>_<min>_<max>"` — слайдер;
- `"Spinner_<Название>_<a,b,c>"` — выбор;
- `"ColorPicker_<Название>"` — цвет.

### 7.5. Показываем в категории

`Menu.java` → массив `CATEGORY_INDEXES` (по 6 категориям). Добавь `63` в нужную категорию,
например в `PLAYER` (`{0,14,23,28,24,20,21,18,19}` → добавь `63`).

Готово: кнопка в меню → `Preferences.Changes(63,...)` → сокет → `applyFeatureChange(63,...)` →
хук `godModeDamage` начнёт отрабатывать.

---

## 8. Поиск методов/полей (IL2CPP)

`Bcore/src/main/cpp/SDK/Unity/Il2Cpp.h` даёт:

```cpp
void* Il2CppGetMethodOffset(const char* image, const char* namespaze,
                            const char* klass, const char* name, int argc);
void* Il2CppGetMethodInfo(const char* image, const char* namespaze,
                          const char* klass, const char* name, int argc);
size_t Il2CppGetFieldOffset(const char* image, const char* namespaze,
                            const char* klass, const char* field); // (size_t)-1 при ошибке
```

Пример из проекта:

```cpp
isLocalPlayer = reinterpret_cast<bool(*)(void*, const MethodInfo*)>(
    resolveGame("PlayerScript", "get_islocal", 0));
```

- `argc` — число **параметров метода** (для свойства `get_x` обычно 0).
- Для Unity-классов используй `resolveCore(...)` (пробует `UnityEngine.CoreModule` и легаси `UnityEngine`).
- Для полей — `Il2CppGetFieldOffset`, а не магические числа. Если поле пустое (`0x0`/`-1`),
  ищи альтернативу через свойства/компоненты.

Диагностика:
- `FILE /proc/self/maps | grep libil2cpp.so` — загружена ли игра-библиотека;
- логи `FBLOG` → `/storage/emulated/0/Download/logs/injectarm_log_*.txt`.

---

## 9. Отладка и логи

```cpp
#include "Utils/FbLog.h"
FBLOG("silent-aim -> target=%p", target);   // пишется с тегом InjectLog
```

- Логи складываются в `Download/logs/injectarm_log_<дата>.txt` (экспорт в
  `app/src/main/java/.../util/LogExporter.kt`).
- `Menu.Diag()` возвращает строку вида `sock:1` — состояние сокета.
- Проверять состояние лучше по логам: «hook failed», «server bad req», «local changed».

Типичные проблемы:

| Симптом | Причина |
|---------|---------|
| Кнопка жмётся, эффекта нет | номер фичи в `GetFeatureList` не совпадает с `FeatureId` |
| `hook failed bit=...` | метод не найден / неверный `argc` / сменился билд игры |
| ESP мигает | локальный игрок определяется неверно (см. `LocalUpdate`) |
| Крэш при выходе из матча | объекты сцены уничтожаются — чисти списки игроков |
| `sock:0` | сервер не поднялся / не тот пакет / процесс игры не запущен |

---

## 10. Внешний вид (liquid glass)

Тема меняется в `Menu.java` (блок «Here you can easily change the appearance»):

```java
int ACCENT       = Color.parseColor("#6FE3FF");
int ACCENT_2     = Color.parseColor("#7A7CFF");
int ROW_BG       = Color.parseColor("#3D14212D"); // полупрозрачные карточки
int PANEL_BORDER = Color.parseColor("#55AEEBFF");
int MENU_CORNER  = 26;                             // крупные радиусы = «стекло»
```

- `SnowView.java` рисует анимированный фон (градиент + всплывающие блики). Цвета — там же.
- `IceSwitch.java` — кастомный переключатель; акцент берётся из `Menu`.
- «Стеклянность» = полупрозрачные заливки (`#3D...`, `#55...`), светлый бордер и большие радиусы.

---

## 11. Чек-лист добавления фичи

- [ ] Новый `FeatureId` (и `FeatureCount++`).
- [ ] `std::atomic` состояния.
- [ ] `applyFeatureChange` (сохранить + `requestHooks`).
- [ ] `getFeatureBool` (вернуть состояние).
- [ ] Хук-функция + `oldX` + `HookSpec` + адрес в `resolveFunctions`.
- [ ] Строка в `GetFeatureList` (в конец, порядок = ID).
- [ ] ID в `CATEGORY_INDEXES` (Menu.java).
- [ ] Собрать, включить, снять лог, проверить отсутствие `hook failed`.

---

## 12. Правовая заметка

Проект демонстрирует техники виртуализации, JNI и IL2CPP-хукинга. Используй их для
исследований, обучения и собственных приложений. Читерство в чужих онлайн-играх нарушает
пользовательское соглашение и законодательство в ряде стран.
