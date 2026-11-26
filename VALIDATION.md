# Validation and limits

The following native tests run without launching the game or changing saves:

- `travel-test.c`: 10,000 randomized grids against Dijkstra, blocked corners, unreachable paths, degenerate grids and capacity fallback.
- `spatial-test.c`: nearest-sector ordering against exhaustive sorting, clean/dirty/dynamically changed masks, duplicate positions, up to 163,842 sectors. This is an extracted algorithm harness, not an end-to-end robot simulation.
- `logistics-test.c`: exact operand relocation, read-only parameter pages, fail-closed mismatches, configuration bounds, and one original simulation call per wrapper invocation.
- `full-clean-test.c`: manual-only activation, pause/resume, no catch-up loop, load/world/guest guards, failed commits, time/call budgets, mixed-state completion and already-clean worlds. Game callbacks are mocked; the test does not establish real completion time or save persistence.

Earlier development builds were exercised with more than 1,000 robots and the expanded catcher/conveyor settings. This is not a controlled cross-PC performance benchmark. The public build needs broader in-game coverage, especially full cleanup, multiplayer, long sessions and future game updates. It is experimental.

The game-build hash gate and runtime comparison checks are intentional. Do not remove them to run on an unsupported build. No game binaries or private test logs are required to build or run these native tests.
