# Changelog

## 0.9.0 — 1.0.7 port and cooperative compatibility

- Port to Moon Sweepers 1.0.7 / Steam build 27085255; named build profile for methods and world fields.
- Detect solo, host, guest, menus and loading, including solo Steam lobbies.
- Host-only robot search replacements, local navigation for guests, vanilla logistics with multiple players.
- Pause full cleanup on joining a crew; never resume automatically.
- Invalidate caches across ownership transitions and show effective mode in the atlas.
- Add role-transition tests, logistics switching tests and a read-only compatibility checker.
- Add automated native tests, build and experimental release packaging.

Four-PC multiplayer and its FPS remain unverified. Shared boosted logistics are not negotiated in this release.

## 0.8.0 — first public build

- Navigation atlas, mini-map, flag and point-of-interest markers.
- Robot work search, route search and catcher query optimizations.
- Configurable catcher capacity and conveyor speed.
- Optional bounded, pausable full-Moon cleanup with world-owner checks.
- D3D11 presentation workaround and local hang diagnostics.
- Public source and binary packages, installation/uninstallation scripts and English/Russian guides.

No account-stat editing, achievement buttons, personal saves or development logs are included.
