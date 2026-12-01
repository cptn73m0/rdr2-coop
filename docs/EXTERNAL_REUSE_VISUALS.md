# Механизм визуала у BigCheese (пед/позиция/анимации/предметы/выстрелы) → план переноса

Дата: 01.12.2026. Источник: `research/bigcheese-rdr2-coop` (GPL-3.0, C# на
ScriptHookRDR2DotNet V2). Разобраны `Puppet.cs`, `Peds.cs`, `Stance.cs`,
`AimShots.cs`, `Net/Interpolator.cs`, `Carrying.cs`, `Looks.cs`.
Переносим ТОЛЬКО идеи/нативы, код пишем свой на C++ (см. §1).

---

## 1. Как у них устроен «второй игрок» (Puppet = наш пед-призрак)

`Puppet` — это **обычный пед, которым управляют задачами (tasks), а не телепортом**.
Никакого «рендера» они не делают: игру рисует сам движок, а мод лишь держит педа
рядом с сетевым состоянием.

Слой за слоем:

| Слой | Их класс | Что делает |
|---|---|---|
| Состояние на проводе | `Net/Protocol.cs` PlayerState | позиция, **скорость**, heading, флаги позы, оружие, счётчик выстрелов, точка прицела |
| Сглаживание | `Net/Interpolator.cs` | буфер 32 снэпа, задержка **70 мс**, экстраполяция ≤**250 мс**, снэп при смене флагов/модели |
| Движение | `Peds.Steer()` | **задача** идти в предсказанную точку, перепостановка не чаще **150 мс** |
| Поза | `Stance.cs` | присед/прыжок/карабканье/падение/ragdoll/плавание — флаги с провода → задачи |
| Оружие | `Puppet.ShowWeapon()` | запрос ассета → GIVE_WEAPON → SET_CURRENT → **проверка и повтор** |
| Прицел/выстрелы | `AimShots.cs` | `TASK_AIM_GUN_AT_COORD` / `TASK_GO_TO_COORD_WHILE_AIMING_AT_COORD`; выстрел = **реальная пуля с 0 урона** |
| Предметы в руках | `Carrying.cs` | перенос тел/предметов синхронизируется отдельным каналом |
| Урон | `Peds.ArmTrap/TakeTrapped` | «ловушка урона»: HP=10000, чтение просадки, отправка, откат |

---

## 2. Их `Peds.Steer()` — главное отличие от нашего

```
// их псевдокод (переписан словами)
target = networkPos
gap = |pedPos - target|
if (gap > 8м && (gap > 32м || пед НЕ на экране)) { телепорт coords+heading; return; }
if (now - lastTask < 150мс) return;                 // НЕ дёргать задачу каждый кадр
if (speed < 0.3 && gap < 0.6) {                     // стоя
    if (|Δheading| > 30°) TASK_ACHIEVE_HEADING(heading, 1500);
    else if (ещё не стоял) TASK_STAND_STILL(-1);     // один раз, потом не трогать
    return;
}
ahead = networkPos + velocity * 0.5;                 // ПРЕДСКАЗАНИЕ
blend = speed > 5.5 ? 3 : speed > 2.2 ? 2 : 1;
TASK_GO_STRAIGHT_TO_COORD(ped, ahead, blend, -1, heading, 0.2, 0);
```

Наш текущий вариант (`ApplyMoveToGhost`):
- `TASK_FOLLOW_NAV_MESH_TO_COORD` — **обход по навмешу**;
- цель — **сырая** позиция кадра, без предсказания;
- `heading` в задачу **не передаётся** (пед доворачивает сам по движению);
- перепостановка по порогу 0.25 м, а не по времени;
- gait — через `SET_PED_DESIRED_MOVE_BLEND_RATIO` (это у нас работает, оставляем).

**Почему их схема точнее:** пед идёт по той же прямой, что и хозяин, а не
строит свой путь по навмешу (отсюда «срезания» и отставание), цель упреждена на
полкадра, а heading задаётся явно. Плата — игнорируются препятствия; лечится
телепортом при отставании >8 м.

---

## 3. Анимации поз (Stance) — чего у нас нет

Отправитель раз в 100 мс читает и пакует флаги:
`GET_PED_CROUCH_MOVEMENT`, `IS_PED_JUMPING`, `IS_PED_CLIMBING`/`IS_PED_VAULTING`/
`_IS_PED_CLIMBING_LADDER`, `IS_PED_SWIMMING`, `IS_PED_FALLING`, `IS_PED_RAGDOLL`,
`IS_PED_DIVING`, `IS_PED_EVASIVE_DIVING`.

Получатель:
- присед — `_SET_PED_CROUCH_MOVEMENT(ped, crouch, 0, false)` (у нас уже есть);
- прыжок — `TASK_JUMP(ped, true)`;
- карабканье — `TASK_CLIMB(ped, true)`;
- уклонение — `TASK_EVASIVE_ANIM(ped, threat, 0)`, иначе `TASK_JUMP`;
- ragdoll — `SET_PED_TO_RAGDOLL(1000, 4000, 0, ...)`;
- плавание — `SET_PED_CONFIG_FLAG(ped, 265/266, false)` (не тонет);
- выравнивание по уровню — `_SET_ENTITY_COORDS_AND_HEADING`, если пед остался
  ниже стены/выше точки.

Все нативы уже добавлены в `natives.h` (v23 visuals).

---

## 4. Оружие в руках (наш баг «руки пустые / не видно оружия»)

Их алгоритм (проверенный, с ретраями):

```
if (weapon == 0 || UNARMED || !IS_WEAPON_VALID) { SET_CURRENT_PED_WEAPON(unarmed); return true; }
if (!_HAS_WEAPON_ASSET_LOADED(weapon)) { _REQUEST_WEAPON_ASSET(weapon, 31, false); return false; } // ждём кадр
if (!HAS_PED_GOT_WEAPON(ped, weapon) || миссов>0) GIVE_WEAPON_TO_PED(ped, weapon, 100 аммо, ...);
SET_CURRENT_PED_WEAPON(ped, weapon, equipNow=true, ...);
if (GET_CURRENT_PED_WEAPON(ped) == weapon) { миссы=0; return true; }   // ПРОВЕРКА
if (++миссы % 3 == 0) REMOVE_WEAPON_FROM_PED(ped, weapon);            // перевыдать заново
```

Ключевое отличие от нашего: **проверяем фактическое оружие** (`GET_CURRENT_PED_WEAPON`)
и, если не встало, **перевыдаём** (remove + give), а не просто зовём equipNow один раз.
Плюс аммо=100 — без патронов игра не «достаёт» оружие визуально.

---

## 5. Выстрелы: реальная пуля с 0 урона

Их выстрел — не `TASK_SHOOT_AT_COORD`, а **спавн настоящей пули с нулевым уроном**,
поэтому игра сама рисует вспышку, дым, трассер, попадание и играет звук оружия.
Урон при этом считает только игра стрелка (у нас — сервер/хост).

Это лечит наш симптом «призрак стреляет, но ни вспышки, ни звука, ни прилёта».

---

## 6. Прицел

Отправитель: `IS_PLAYER_TARGETTING_ANYTHING` / `IS_PLAYER_FREE_AIMING`,
`GET_PLAYER_TARGET_ENTITY` / `GET_ENTITY_PLAYER_IS_FREE_AIMING_AT`,
иначе луч камеры на 50 м. Получатель стоя — `TASK_AIM_GUN_AT_COORD`,
на ходу — `TASK_GO_TO_COORD_WHILE_AIMING_AT_COORD(ped, to, aimAt, blend, ...)`.
У нас точка прицела уже есть в кадре (`aimX/Y/Z`), не хватает самих задач.

---

## 7. План переноса (срезы, каждый — отдельный коммит + CI)

| # | Срез | Провод | Риск | Флаг | Статус |
|---|---|---|---|---|---|
| A | **Straight-steer**: предсказание, heading в задаче, 150 мс, ACHIEVE_HEADING, снэп >8 м | нет | средний | `ghost_steer_straight` | ✅ сделано (`b355435`) |
| B | **ShowWeapon с проверкой и ретраями** (ассет + аммо + verify + remove/re-give) | нет | низкий | всегда вкл. | ✅ сделано (`e60fc35`) |
| C | **Прицел задачами**: `TASK_GO_TO_COORD_WHILE_AIMING_AT_COORD` на ходу | нет (aim уже в кадре) | средний | `ghost_aim_walk` | ✅ сделано (`8d912bb`) |
| D | **Выстрел настоящей пулей 0 урона** из кости `Gun_Muzzle` | нет | средний | `ghost_real_bullet` | ✅ сделано (`8d912bb`) |
| E | **Поза**: прыжок/карабканье/ragdoll/плавание | **v24** (нужен PoseFlags в кадре) | высокий | `ghost_stance` | ⏳ осталось |

Порядок: A → B (без провода, сразу видно), затем C → D, E последним (v24).

**Правило приёмки:** каждый срез — A/B-флаг (default 0 у рискованных), сборка + CI,
и проверка в игре на двух ПК. Без игры в main не включаем.

### Статус реализации C, D, E (01.12.2026)

- **C**: в бою пед больше не «замораживается»; при `ghost_aim_walk=1` и наличии
  точки прицела он идёт задачей `TASK_GO_TO_COORD_WHILE_AIMING_AT_COORD`
  (blend 1 — шаг, 2 — лёгкая рысь). По умолчанию 0 — прежнее поведение
  (стоит и целится), чтобы не сбить боевую задачу.
- **D**: при `ghost_real_bullet=1` выстрел — это `SHOOT_SINGLE_BULLET_BETWEEN_COORDS`
  с уроном 0 из кости `Gun_Muzzle` (fallback — уровень груди), очередь ≤12,
  темп 90 мс. Задача `TASK_SHOOT_AT_COORD` при этом **не** ставится (иначе
  двойной выстрел); вместо неё — `TASK_AIM_GUN_AT_COORD` для позы. Урон остаётся
  за игрой хозяина, попадания не считаются дважды.
- Оба флага по умолчанию **0**: включать в INI и проверять на 2 ПК.

### Срез E (v24, ghost_stance)

FramePayload.pad0 переиспользован как pose (uint16) — **размер кадра не
изменился (96 Б)**, но версия поднята до **v24** (сменилась семантика поля).

- Отправитель: раз в 100 мс читает IS_PED_JUMPING, IS_PED_CLIMBING|VAULTING,
  IS_PED_SWIMMING, IS_PED_FALLING, IS_PED_RAGDOLL, IS_PED_DIVING.
- Получатель (ghost_stance=1): фронт бита → TASK_JUMP / TASK_CLIMB;
  ragdoll поддерживается SET_PED_TO_RAGDOLL раз в ~1.5 с; при плавании один раз
  выключаются config-флаги 265/266 (не тонет).
- По умолчанию 0 — прежнее поведение (только присед/скрытность из lags).
