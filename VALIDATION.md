# Validation and limits

Version 0.9.0 adds `coop-test.c`: missing APIs, solo/host/guest/menu/loading transitions, inconsistent role signals, cache invalidation and original session-update forwarding. Logistics tests cover 1,000 transitions between solo and vanilla parameters; cleanup tests cover lobby pause and no automatic restart. These are native mocked tests, not live Steam sessions. The 1.0.7 profile was extracted from the installed build and its hash, method references, world offsets and all 18 logistics operands were checked. No four-player performance result is claimed.

The following native tests run without launching the game or changing saves:

An instrumented build using the same mod implementation loaded an isolated copy of a 1,000-robot save on 1.0.7. Navigation initialized, robot work progressed, conveyors ran with the original pass count, and runtime route/catcher comparisons reported no mismatch during the short run. The test driver only redirected the save root and started the copied world; it is not included in the release. This does not establish long-session stability or actual mixed-party networking.

- `travel-test.c`: 10,000 randomized grids against Dijkstra, blocked corners, unreachable paths, degenerate grids and capacity fallback.
- `spatial-test.c`: nearest-sector ordering against exhaustive sorting, clean/dirty/dynamically changed masks, duplicate positions, up to 163,842 sectors. This is an extracted algorithm harness, not an end-to-end robot simulation.
- `logistics-test.c`: exact operand relocation, read-only parameter pages, fail-closed mismatches, configuration bounds, and one original simulation call per wrapper invocation.
- `full-clean-test.c`: manual-only activation, pause/resume, no catch-up loop, load/world/guest guards, failed commits, time/call budgets, mixed-state completion and already-clean worlds. Game callbacks are mocked; the test does not establish real completion time or save persistence.

Earlier development builds were exercised with more than 1,000 robots and the expanded catcher/conveyor settings. This is not a controlled cross-PC performance benchmark. The public build needs broader in-game coverage, especially full cleanup, multiplayer, long sessions and future game updates. It is experimental.

The game-build hash gate and runtime comparison checks are intentional. Do not remove them to run on an unsupported build. No game binaries or private test logs are required to build or run these native tests.
