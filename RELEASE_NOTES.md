# Moon Assist 0.9.0 — Moon Sweepers 1.0.7

Experimental Windows x64 release for **Steam build 27085255**. Exact GameAssembly hash verification remains mandatory. Use release 0.8.0 for the older supported 1.0.6 build.

- Ported hook addresses, world fields and all 18 logistics operands to 1.0.7.
- Automatic solo/host/guest/loading detection, including Steam lobbies containing only their owner.
- Host performs optimized robot searches; installed guests get local navigation without replacing host decisions.
- With multiple players, vanilla 100 kg / 1x logistics keep modded and unmodded clients on the game's normal rules. Solo 100,000,000 kg / 20x settings remain available. No configuration handshake for shared boosted logistics is included.
- Full cleanup pauses when other players are present and never resumes automatically.
- Added transition tests, compatibility checker, cooperative guide and automated builds.

Native tests and a short instrumented, isolated 1.0.7 run with 1,000 robots passed without a recorded mod watchdog stall or calculation mismatch. This is not a four-PC multiplayer test or an FPS guarantee. See [validation](https://github.com/krizof/moon-assist/blob/main/VALIDATION.md).

Download **MoonAssist-0.9.0-windows-x64.zip**, extract it, close the game and run the installer as described in the guide. Do not use the automatic Source code ZIP for installation.

[Русская инструкция](https://github.com/krizof/moon-assist/blob/main/README.ru.md) · [English guide](https://github.com/krizof/moon-assist/blob/main/README.md) · [Co-op behavior and limits](https://github.com/krizof/moon-assist/blob/main/COOP.md)

No achievement-unlock feature, personal saves, logs, account data or game binaries are distributed.
