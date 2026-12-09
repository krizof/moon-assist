# Moon Assist


An experimental Windows x64 mod for **Moon Sweepers**: navigation, large robot fleets, configurable logistics, and an optional full-Moon cleanup mode.

[Русская инструкция](README.ru.md) · [Download builds](https://github.com/krizof/moon-assist/releases) · [Report an issue](https://github.com/krizof/moon-assist/issues)

## Compatibility

**Only Moon Sweepers 1.0.7, Steam build 27085255, Windows x64** is supported. This is a build-specific native mod, not a general Unity plugin. It is not a claim of compatibility with the newest Steam update.

Supported `GameAssembly.dll` SHA-256:

```text
f76bd4f373cce1a0cbfd9776aec62c4cc3f81db83aa64f4f889023c014744e59
```

The installer and mod reject other builds. Do not bypass the hash check. There is no BepInEx dependency. The interface is currently in Russian.

## Features

- Heading-up mini-map, world markers, clickable atlas, undiscovered flags and points of interest, and an overview of cleaned sectors.
- Cached catcher topology and indexed storage, incremental sector indexing, and a native path search with checks against the game's implementation.
- Background frame limit raised from 30 to 60 when applicable; configurable in F5.
- Capsule catcher capacity: **100,000,000 kg** by default, including existing catchers.
- Conveyor movement: **20×** by default, with matching tread animation and surface speed. Junctions, blocked outputs and machine emission rates still limit throughput.
- Manual, pausable full-Moon cleanup, processed in bounded batches. Available on your own world while playing alone; pauses when another player joins.
- A D3D11 BitBlt presentation workaround and local hang diagnostics.

There is **no achievement-unlock button or achievement-counter editing**. Full cleanup still uses game progression events and may cause normal rewards or achievements. Saves, logs, account statistics, private test history and game binaries are not distributed.

## Cooperative play

Install on the **host** for robot simulation optimizations. Guests may install it for their own mini-map, atlas and markers. Unmodded friends can use normal game networking; no mod-specific packets or permissions bypass are added.

With multiple players present, the mod automatically uses vanilla **100 kg / 1x** logistics and disables full cleanup. Configured **100,000,000 kg / 20x** settings remain available when alone. A solo Steam lobby is treated as solo. Four-PC multiplayer performance has not been measured. [Details and limits](COOP.md).

## Install

1. Close the game. In Steam, open **Properties → Installed Files → Browse** and note the folder containing `MoonSweepers.exe`.
2. Download `MoonAssist-0.9.0-windows-x64.zip` from [Releases](https://github.com/krizof/moon-assist/releases). Use this asset, not the automatic **Source code** ZIP.
3. Extract the ZIP to a permanent writable folder. Keep that folder: the installer stores backups there.
4. Open PowerShell in the extracted folder and run:

   ```powershell
   powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\Install.ps1 -GameDirectory "C:\Program Files (x86)\Steam\steamapps\common\Moon Sweepers"
   ```

   Replace the game path if your Steam library is elsewhere. `Bypass` applies only to this PowerShell process; it does not change the machine's execution policy. If writing to the game folder is denied, run PowerShell as administrator and repeat the same command.

5. In Steam **Properties → General → Launch Options**, add `-force-d3d11` without removing other options you use.
6. Launch the game, load a save, and press **F5**. The atlas should appear. `MoonAssist.log` next to the game executable should contain `Moon Assist 0.9.0` and `hooks enabled status=0`.

The installer backs up `MoonSessions` and `Backups` from `%USERPROFILE%\AppData\LocalLow\DragDropGames\MoonSweepers`, existing mod files and `boot.config`. It adds `force-d3d11-bitblt-model=1` to `boot.config` and installs `version.dll`, `MoonAssist.ini` and `MoonAssist.Diagnostics.exe`. It refuses an unrecognized existing `version.dll` instead of replacing another mod. `GameAssembly.dll` and `UnityPlayer.dll` on disk are not modified.

If saves are stored elsewhere, also pass `-SaveDirectory "D:\YourSaveFolder"`, where that folder contains `MoonSessions` / `Backups`.

## Controls

| Key | Action |
| --- | --- |
| F5 | Open/close atlas and controls |
| F3 | Mini-map range: 500 / 1500 / 3500 metres |
| F6 | Compact statistics panel |
| F7 / F8 | Nearest undiscovered flag / point of interest |
| F9 | Next target |
| F10 | Toggle automatic next target |
| F11 | Toggle world markers |
| F4 | Toggle main robot optimizations for comparison |

Click an atlas point to select it. The atlas is an overview of completion, not a terrain or pathfinding map. Search optimizations can change the order in which robots choose work.

### Full cleanup

**F5 → «Полная очистка» → «Очистить всю Луну» → confirm.** Use **«Пауза»** to pause and **«Продолжить очистку»** to resume. The mode never starts automatically and switches off on leaving the world or restarting the game.

**This changes the save's progress. Pausing or uninstalling does not put dust back.** Restore an earlier save to undo cleanup. Flags and points of interest are not discovered automatically.

The scheduler allows up to 8 ms / 64 completed sectors per frame and reduces its batch size on slow frames. A single native game call cannot be interrupted, so 8 ms is a scheduling budget, not a hard guarantee against frame spikes. Completion time depends on the world and hardware.

## Configuration

Edit `MoonAssist.ini` **in the game folder** while the game is closed:

```ini
[Logistics]
CatcherCapacityKg=100000000
ConveyorSpeedMultiplier=20
```

Allowed ranges: capacity **100–100000000**, multiplier **1–20**. For original logistics use **100** and **1**, then restart. Existing stored mass is not truncated when lowering the capacity. A catcher above its limit must drain before normal receiving can resume.

`[Features]` contains `Optimization`, `TravelSearch`, `BackgroundFullSpeed`, `Panel`, `Markers`, `MiniMap` (0/1) and `MapRange` (0/1/2). Leave `[Safety] Validate=1` enabled. F4 does not revert logistics or undo cleanup, and `TravelSearch` is a separate setting.

## Update and uninstall

Close the game before running either script. To update, extract a new release and run its installer against the same game folder. The installer backs up old configuration and replaces it with the release defaults; reapply your custom settings afterward.

To uninstall, run from the extracted release folder:

```powershell
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\Uninstall.ps1 -GameDirectory "C:\Program Files (x86)\Steam\steamapps\common\Moon Sweepers"
```

The script moves owned mod files to `disabled/` and restores the backed-up `boot.config` if it has not changed independently. It never restores or deletes saves. Keep the installation folder and its backups until uninstall is complete. A manual emergency disable is to rename `version.dll` to `version.dll.disabled` while the game is closed; that does not revert `boot.config`.

## Performance and diagnostics

The optimizations were exercised with a fleet exceeding 1,000 robots in development, but **1,000 robots at a fixed FPS is not guaranteed**. Large construction operations, rendering, saves, dust processing and game-side callbacks can still stall. Full cleanup and conveyor throughput have not been benchmarked across different PCs or game builds. See [VALIDATION.md](VALIDATION.md).

After an active simulation stops reporting frames for 15 seconds, the helper may capture one local diagnostic dump per process under `%LOCALAPPDATA%\MoonAssist\Diagnostics`. No files are uploaded and no recovery is forced. Logs/dumps can contain local paths or memory data; review them before sharing. Report game build, mod version, reproduction steps and relevant redacted log lines; do not attach your save or a dump by default.

## Build from source

Use **Zig 0.15.2** on Windows x64. No game DLLs or SDK assemblies are needed to compile.

```powershell
.\build.ps1 -Zig "D:\Tools\zig\zig.exe"
.\test.ps1 -Zig "D:\Tools\zig\zig.exe"
```

The build produces `version.dll` and `MoonAssist.Diagnostics.exe`. `package.ps1` creates the release ZIP and checksums from an explicit file list. Debug symbols, private paths, backups and test executables are excluded.

Original mod code is [MIT licensed](LICENSE). Bundled MinHook / HDE code retains its [upstream BSD-style notices](src/minhook/LICENSE.txt); see [THIRD-PARTY-NOTICES.txt](THIRD-PARTY-NOTICES.txt). This is an unofficial project, not affiliated with the game's developer. The game and its assets are not included.
