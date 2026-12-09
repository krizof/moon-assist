# Cooperative play — 0.9.0 experimental

**Four-PC multiplayer has not been validated.** This release is ported to Moon Sweepers 1.0.7 / Steam build 27085255 using inspected method addresses, world fields and instruction operands. The exact-hash gate remains enabled.

## Installation arrangements

| Arrangement | Intended behavior in this branch |
| --- | --- |
| Mod on host only | Host uses accelerated robot work/route/catcher searches. Friends receive normal game replication and need no mod-specific packets. They do not receive the mod's interface. |
| Mod on guest only | Guest gets local atlas, mini-map, markers and background-frame option. The mod does not take over host robot decisions or apply its logistics settings. |
| Mod on host and guests | Same authority rules. Every installed copy gets its own navigation interface. Optimizations do not stack or multiply simulation ticks. |

Host CPU savings may improve world simulation for the crew; they do not imply an FPS improvement on every guest PC. The mod does not change player limits, bypass host permissions or reduce the game's packet validation.

## Compatibility behavior

- A Steam lobby with two or more members uses the game's **100 kg catcher limit and 1x conveyor speed**; a lobby containing only its host keeps solo settings. This allows unmodded players to join without a different set of logistics rules. There is no mod-version/configuration handshake yet.
- Configured solo capacity and speed remain in the INI and reactivate outside the lobby. Existing dust/storage is not rewritten or clamped by the mod when switching modes.
- Full cleanup is unavailable when other players are present or when visiting another owner's world. An active run pauses on transition and requires a manual restart after leaving. It does not flood clients with mass completion events.
- Loading, unknown ownership or missing role APIs disable authority-dependent replacements. A guest remains a guest even if its lobby disappears temporarily.
- Role transitions invalidate world-dependent search and target caches. The atlas header shows the detected mode and the logistics row shows effective values.

The host/game remains responsible for money, construction, inventory, saves and network synchronization. No achievement-counter editing is included.

## Remaining multiplayer validation

1. Real mixed-party sessions on separate PCs; the policy tests alone do not prove network behavior.
2. Solo load/save/reload and solo-to-lobby transitions, including a world whose catchers already contain more than 100 kg.
3. Host-only, guest-only and all-modded crews, including one unmodded player joining late.
4. Robot movement/work, capsules through belt junctions, builds/removals, flags, reconnects and returning to a different world.
5. Compare host and client frame times and network queues with a large robot fleet. A mocked policy test is not a four-PC performance benchmark.

## По-русски

Это экспериментальная сборка для 1.0.7. Подготовлен режим совместимости для группы, где мод установлен у одного, нескольких или всех игроков: расчёты роботов заменяются у владельца мира, навигация работает локально у каждого, кто установил мод.

Когда игроков больше одного, используются обычные параметры ловцов и лент, а полная очистка отключена. Так настройки разных участников не задают разные правила. Большие ловцы, быстрые ленты и ручная полная очистка сохраняются для одиночной игры. Для общих усиленных настроек понадобится отдельное согласование между копиями мода и проверка на реальной группе.

Нативные тесты проверяют переходы ролей и параметров; сетевая сессия на четырёх отдельных ПК пока не проверялась.
