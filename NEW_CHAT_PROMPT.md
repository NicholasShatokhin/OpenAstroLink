> **Canon EOS 550D EVF repeated-restart HIL (2026-10-06; post-fix retest pending):** physical EVF/JPEG Live View is confirmed working and the first Start/Stop cycles succeeded, but a later restart wedged: the GUI observed repeated HTTP timeouts and the body remained in Live View until power-cycle. Source analysis found that `camera.liveStop` could be blocked behind the normal per-device loader lane held by `camera.liveFrame`, and that transient `DEVICE_BUSY`/`OBJECT_NOTREADY` during EVF restore could discard the saved pre-Live-View state. The source now gives Canon `camera.liveStop` a lock-bypassing phase-1 path, requests it immediately from operation cancellation, uses a timed camera operation mutex, performs retry+readback verification for `Evf_OutputDevice`/`Evf_Mode`, preserves stale cleanup state on failure, refuses a new Live View until stale state is cleaned, and lets an in-flight frame finish cleanup after observing the stop flag. This is **source-qualified only**; require 10 consecutive Start/Stop cycles, then 20–30 min EVF + Stop + still capture + USB reconnect before Canon EVF is release-qualified.

# NEW CHAT PROMPT — OpenAstroLink v0.2.10.61-buildfix4

Continue development of **OpenAstroLink / OpenAstroSuite** з the full package **v0.2.10.61-buildfix4 FULL HANDOFF (2026-09-21)**.

`repository/` у пакеті treat as the **authoritative snapshot**. Не відновлюй код зі старих повідомлень, якщо в repository є новіша реалізація.

## Спочатку ОБОВ'ЯЗКОВО прочитай

1. `CURRENT_STATUS_UA.md`;
2. `START_HERE_UA.md`;
3. `repository/docs/uk/CURRENT_CHECKLIST.md`;
4. `repository/docs/uk/RELEASE_0.2.10.61.md`;
5. `repository/docs/uk/ADAPTIVE_DESKTOP_LAYOUT.md`;
6. `repository/docs/uk/ASSISTED_POLAR_ALIGNMENT.md`;
7. `repository/docs/uk/OBSERVABLE_SKY_REGION.md`;
8. `repository/docs/uk/NEW_CHAT_HANDOFF.md`;
9. `repository/docs/uk/MOUNT_GEOMETRY.md`;
10. `repository/docs/uk/HIGH_RATE_STREAMING.md`;
11. `repository/docs/uk/WEBRTC_STREAMING.md`;
12. `repository/docs/uk/VALIDATION.md`;
13. `repository/docs/uk/ROADMAP_P0_P1_IMPLEMENTATION.md`;
14. `PROJECT_MANIFEST_UA.md`.

## Поточна qualification boundary

- **v0.2.10.61-buildfix4** fresh Windows x64 build — ✅ PASS на Qt 6.10 + Visual Studio 2026/MSVC 19.51.
- Adaptive Desktop runtime/UI на наданому viewport класу 1920×1080 — ✅ PASS; evidence у `repository/evidence/hil/adaptive_desktop_2026-09-21/`.
- Static regression — ✅ **91/91 PASS**.
- Night Vision / Strict Night + black→red mono Live View — ✅ baseline HIL-positive; restart persistence, true-colour UVC і RAW/Debayer gating ще перевірити.
- Assisted Polar Alignment + Observable Sky — ✅ реалізовано і входить у поточну успішну Windows build; 🟡 real-sky/mount HIL ще pending.
- WebRTC/high-rate/Dual Live — ✅ implementation/build; 🟡 physical transport/camera HIL pending.

## Frozen facts

- Mount direct-MC geometry **v9** HIL-qualified: `Axis1Sign=+1`, `Axis2Sign=-1`.
- **Не змінюй** geometry v9, Home/Park convention, axis meaning, polarity або serial/Wi-Fi parity без нових суперечливих HIL-доказів.
- Hidden 15° driver GOTO limit видалений; operator sky-safety, Observable Sky visibility policy і raw-axis mechanical guard — різні mechanisms.
- Native OAL drivers — default; INDI — optional compatibility, OFF by default.
- Smart Telescope UX і mobile Qt Quick/QML GUI — scope OAL 1.0. Desktop Qt Widgets лишається expert/engineering frontend.

## Що вже закрито в buildfix1–4

1. Qt discovery: OAL знаходить реальний Qt kit навіть коли Qt Creator передає empty/stale `CMAKE_PREFIX_PATH`; VS tools знаходяться через `vswhere`.
2. `application_controller.h` self-contained щодо `HorizontalCoord`.
3. ZWO EAF `.lib` перевіряється за реальним COFF machine; I386 archive автоматично замінюється на AMD64 import library.
4. Відновлено `ApplicationController::setObservationPlan()` із persistence/resume semantics; linker blocker закритий.
5. Поточний GUI реально запускається й уміщується в екран: Navigation | Workspace | Context, scrollable Context pages, hideable panels, Compact, Workspace-only, dockable Log.

## Найближчий P0 до 0.3 Beta

1. Runtime node-registry retest: `oal.canon` + `oal.zwo.eaf` без Win32 loader errors.
2. QHY5III462C high-rate: short exposure, `Capture FPS=MAX`, `Preview=60`; виміряти capture/record/preview FPS і drops.
3. SER 5–10 хв: `recordDropped=0`, AutoStakkert frame count = telemetry/sidecar.
4. Preview 15/30/60/MAX не має знижувати recording throughput.
5. Actual WebRTC DataChannel + failure/fallback/reconnect; потім Main+Guide Dual Live на двох physical cameras.
6. 30–50 rapid direct-Wi-Fi manual press/release/direction changes без ignored press/continued motion.
7. Scene AF repeatability + sparse-scene still auto-exposure convergence/LOCK; потім night star/HFR AF.
8. Scheduler DSO + ASTAP solve/recenter.
9. Planetary SER/ROI tracking.
10. Mosaic 2×2 + footprint overlay.
11. Automatic Polar Alignment + Assisted Polar Alignment + Observable Sky real-sky HIL.
12. Discovery/hotplug regression.
13. Adaptive Desktop broader 1366×768…2560×1440 + 100/125/150% DPI/persistence matrix.
14. Portable Windows package + clean-machine test.
15. Deploy current `site/` source на openastro.link і виконати full supervised night.

Після кожного реального HIL етапу оновлюй EN canonical docs + UA mirrors, `CURRENT_STATUS`, `START_HERE`, `STATUS`, `CURRENT_CHECKLIST`, `NEW_CHAT_HANDOFF`, `VALIDATION`, `ROADMAP`, release note і `site/`. Коли знаходиш дефект — внось зміни безпосередньо в repository і віддавай готові файли/patch/overlay, а не лише опис.
