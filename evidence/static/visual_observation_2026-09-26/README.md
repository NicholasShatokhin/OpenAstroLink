# Visual-observation source qualification — 2026-09-26

- Current `tools/*check.py`: **82/82 PASS**.
- Visual/current-sky focused guard: **21/21 PASS**.
- High-rate/Dual-Live guard: **43/43 PASS**.
- `git diff --check`: PASS.
- Native Linux CMake configure was attempted only as an extra compile gate, but this execution environment does not contain the Qt6 development package (`Qt6Config.cmake`), so no new native build is claimed from this environment.
- Required next gate: fresh Windows/MSVC build on the observatory host followed by physical HIL.
