# v0.2.10.61-buildfix4 documentation/handoff synchronization validation — 2026-09-21

- Source baseline before this docs-only sync: **91/91 static regression scripts PASS**.
- Fresh Windows x64 build: **PASS** (Qt 6.10 + Visual Studio 2026/MSVC 19.51), confirmed by the user by successfully launching the rebuilt GUI.
- Adaptive Desktop current-display UI HIL: **PASS** on supplied ~1920×1080 screenshots.
- Post-doc targeted checks rerun after synchronization:
  - `application_controller_plan_link_contract_check.py`: 10/10 PASS
  - `windows_qt_discovery_smoke.py`: PASS
  - `application_controller_header_smoke.py`: PASS
  - `windows_zwo_eaf_import_abi_check.py`: 24 assertions PASS
  - `public_site_docs_check.py`: 31/31 PASS
  - `adaptive_desktop_layout_check.py`: 39 assertions PASS
  - `restricted_sky_assisted_polar_check.py`: 70 assertions + synthetic rotation fit PASS
  - Night Vision: 34 assertions PASS (previous targeted rerun in this sync session)
  - WebRTC: 43/43 PASS (previous targeted rerun in this sync session)
  - High-rate/Dual Live: 43/43 PASS (previous targeted rerun in this sync session)
- A full sequential 91-script rerun was started after the docs-only edits but exceeded the local execution time limit; its incomplete output is retained as `full_static_regression_rerun_partial.log` and is **not** used as evidence for a new full-matrix claim. The source baseline 91/91 result remains authoritative because source code was not changed by this synchronization pass.

Qualification still pending: broader multi-resolution/DPI/persistence UI matrix, Canon/ZWO EAF current-node registry load, physical QHY/WebRTC/Dual-Live HIL, AF/auto-exposure, Scheduler/ASTAP, Planetary, Mosaic, Polar/Assisted Polar/Observable Sky real-sky HIL, hotplug and release packaging.
