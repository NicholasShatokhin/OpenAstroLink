# v0.2.10.61 buildfix3 evidence — 2026-09-18

- `user_windows_build_before_buildfix3.log` — real Windows configure/build supplied by the user. Configure succeeded with Qt 6.10 and Visual Studio 2026; link failed at ZWO EAF with `LNK4272` because staged `EAF_focuser.lib` was x86 in an x64 target.
- `static_regression_summary_90of90.log` — clean 90/90 PASS harness summary.
- `static_regression_90of90.log` — full chunked repository static-regression output retained as raw provenance.

Buildfix3 adds machine validation for COFF `.lib` archives in both CMake and Windows vendor bootstrap. Fresh Windows build remains pending.
