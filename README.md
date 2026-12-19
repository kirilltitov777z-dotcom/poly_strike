# Poly Strike

Лёгкий тактический FPS от первого лица с бамп-хопом и паркуром для слабого железа
(AMD E-450 / Radeon HD 6320 / Mesa OpenGL 2.1 / 1.6–2 ГБ ОЗУ, Puppy Linux
TrixiePup32-Retro, 32-bit i386, Debian Trixie).

Чистый C99, SDL2 + OpenGL 2.1 (fixed-function, vertex lighting, простой
Blinn-Phong specular). **Никаких внешних ассетов**: вся геометрия, текстуры,
звуки и шрифт генерируются программно.

## Возможности

- **Физика Quake/Source**: трение, accelerate, air-strafe, банихоп, AABB-коллизии,
  ступени, гравитация, предел скорости 5.4 юн/с, спидометр на HUD.
- **Wall-Kick**: в прыжке у стены Space даёт импульс от стены вверх/вперёд.
- **Разрушаемые ящики**: 4 попадания пулей/ножом ломают ящик, открывая новые линии.
- **Шкала стиля**: хедшоты, AWP в прыжке, нож, F-осмотр ножа на скорости, длинные
  bhop-цепочки дают бонусные деньги ($150 за 100 очков) и меняют акцент HUD.
- **16 оружий**: AK-47, M4A1-S, Galil AR, FAMAS, AWP, SSG 08, Desert Eagle, USP-S,
  Glock-18, Tec-9, MP5, P90, XM1014, UZI, нож-бабочка, сковорода. У каждого свои
  патроны, урон, отдача, темп, звук и low-poly модель с деталями.
- **Гранаты**: HE (радиус), флешка (зависит от дистанции и угла), дым (15 сек).
- **Раунды**: закупка (B), закладка/дефьюз C4 (E), победа по взрыву/дефьюзу/
  зачистке, счёт и экономика.
- **Хитбоксы**: голова/торс/ноги, броня снижает урон, индикатор хедшота.
- **Боты** 0–8, сложность Easy/Normal/Hard, режимы Bomb Defusal / Bot Deathmatch /
  Dummies, waypoint-навигация, LOS, стрельба, хедшоты, состояния Patrol/Attack/
  Plant/Defuse/Buy-Respawn.
- **Карты**: de_mirage (песчаник, арки, балкон, рампы, A/B/мид, спавны),
  bhop_track и surf_arena — выбор в меню.
- **HUD в стиле CS:GO**: прицел, FPS, спидометр, патроны, HP/броня, деньги,
  таймер C4, счёт, шкала стиля, индикатор гранаты, 2D-радар и таблица счёта (Tab).
- **Производительность**: статическая геометрия в display lists (8 draw calls на
  карту), туман, frustum-отсечение через OpenGL, жёсткий кап 60 FPS с frame pacing
  через SDL_Delay, опциональный vsync, бюджет <15k треугольников и <100 draw calls.

## Быстрый старт (самая лёгкая загрузка)

На TrixiePup32 не надо ничего ставить и собирать — GitHub Actions уже собрал
готовый 32-битный бинарник и держит его в релизе `latest`. Скачивается один
файл ~100 КБ вместо нескольких МБ .deb-пакетов:

```sh
git clone https://github.com/kirilltitov777z-dotcom/poly_strike.git
cd poly_strike
chmod +x build_and_run.sh
./build_and_run.sh
```

`build_and_run.sh` сначала тянет готовый `polystrike` из
`https://github.com/kirilltitov777z-dotcom/poly_strike/releases/latest/download/polystrike`,
проверяет, что это действительно 32-битный ELF, и сразу запускает. `apt` не
вызывается вообще. Если сети нет — сам откатывается к локальной сборке.

Только готовый бинарник без клона репозитория:

```sh
curl -fL -O https://github.com/kirilltitov777z-dotcom/poly_strike/releases/latest/download/polystrike
chmod +x polystrike
./polystrike
```

Принудительная локальная сборка (исключить скачивание бинарника):

```sh
INSTALL=local ./build_and_run.sh
```

Ручная сборка:

```sh
make
./polystrike
```

Зависимости: `gcc`, `make`, `pkg-config`, `libsdl2-dev`, `libgl1-mesa-dev`.
GLU не нужен — `gluLookAt` заменён на собственную матрицу.

### Сборка 32-битного бинарника на x86_64 (как в GitHub Actions)

```sh
sudo dpkg --add-architecture i386
sudo apt-get update
sudo apt-get install -y gcc-multilib libsdl2-dev:i386 libgl1-mesa-dev:i386
make clean
make CC="gcc -m32" ARCH=i386
```

Workflow `.github/workflows/release.yml` на каждом пуше в `main` собирает то же
самое в контейнере `debian:trixie-slim` (`--platform linux/386`) и обновляет
ассет в релизе `latest`.

### Если apt ругается на libdbus-1-3

TrixiePup32 держит `libdbus-1-3` версии 1.16.2-2 своим репозиторием, а
`libsdl2-dev` из trixie требует 1.16.6. `build_and_run.sh` уже обходит это через
`apt-get -t trixie --allow-change-held-packages`, но если запускаете команды
вручную:

```sh
apt-get -t trixie install -y --allow-change-held-packages \
  libdbus-1-3 libdbus-1-dev
apt-get -t trixie install -y --no-install-recommends \
  build-essential pkg-config libsdl2-dev libgl1-mesa-dev
```

## Управление

| Клавиша | Действие |
|---|---|
| WASD | движение |
| Мышь | обзор |
| Space | прыжок / банихоп / Wall-Kick у стены |
| Shift | присед (на земле), ускорение air-strafe (в воздухе) |
| R | перезарядка |
| F | осмотр ножа-бабочки |
| E | закладка / обезвреживание C4 |
| B | меню закупки |
| Tab | таблица счёта + радар |
| G | бросить гранату |
| 1–6 / колесо | смена оружия |
| 7 / 8 / 9 | выбор HE / флешка / дым |
| ЛКМ / ПКМ | огонь / прицел AWP |
| Esc | меню / пауза |

## Структура

```
src/main.c        — SDL, GL-контекст, цикл с капом FPS
src/game.h        — общие типы и интерфейсы подсистем
src/game.c        — состояния, раунды, экономика, меню, закупка
src/input.c       — клавиатура/мышь, pointer lock
src/audio.c       — SDL_QueueAudio, процедурный синтез звуков
src/textures.c    — процедурные паттерны (песчаник, кирпич, металл, дерево…)
src/font.c        — встроенный 5x7 шрифт
src/world.c       — карты, collision, raycast, waypoints, радар
src/player.c      — физика Quake, Wall-Kick, банихоп
src/weapons.c     — 16 оружий, viewmodel, стрельба, гранаты, эффекты
src/bots.c        — AI ботов
src/render.c      — рендер, эффекты, HUD, меню
```
