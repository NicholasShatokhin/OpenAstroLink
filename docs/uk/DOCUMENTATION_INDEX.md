# Індекс документації — OpenAstroLink v0.2.10.61

- `ADAPTIVE_DESKTOP_LAYOUT.md` — desktop-архітектура Navigation / Workspace / Context, Compact/Workspace-only та UI HIL matrix.
- `RELEASE_0.2.10.61.md` — поточний adaptive-desktop source checkpoint.
> Поточний synchronized snapshot: **v0.2.10.61-buildfix3 (2026-09-18)**.

English documents — canonical. Українські mirrors знаходяться у `docs/uk/`.

## Start / status / checklist / handoff

- `../../CURRENT_STATUS_UA.md` — frozen current qualification state.
- `../../START_HERE_UA.md` — коротка точка входу.
- `CURRENT_CHECKLIST.md` — повний актуальний master checklist і Beta blockers.
- `RELEASE_0.2.10.61.md` — current release/development checkpoint.
- `ASSISTED_POLAR_ALIGNMENT.md` — restricted-sky polar alignment через manual recenter/plate solve.
- `OBSERVABLE_SKY_REGION.md` — calibrated visible-sky region та policy для Scheduler/GOTO.
- `NEW_CHAT_HANDOFF.md` — детальний continuation context.
- `VALIDATION.md` — current build/runtime/HIL acceptance gates.
- `ROADMAP_P0_P1_IMPLEMENTATION.md` — Beta та OAL 1.0 priorities.


## Публічні entry points за аудиторією

- `WHY_OPENASTROLINK.md` — що таке OAL, навіщо він існує і яку архітектурну прогалину закриває.
- `MANIFESTO.md` — публічні принципи проєкту.
- `USER_GUIDE.md` — для звичайних користувачів та астрономів.
- `DEVELOPER_GUIDE.md` — для contributors самого OAL/OpenAstroSuite.
- `INTEGRATION_GUIDE.md` — для сторонніх програм, що використовують OAL.
- `NATIVE_DRIVER_SDK.md` — для авторів сторонніх/native OAL drivers.

## Architecture / protocol

- `ARCHITECTURE.md`
- `OAL_SPECIFICATION.md`
- `OAL_API.md`
- `DOCUMENTATION_POLICY.md`
- `COORDINATE_FRAMES.md`

## Cameras / focusing / streaming

- `HIGH_RATE_STREAMING.md`
- `WEBRTC_STREAMING.md`
- `LIVE_VIEW_FINDERS.md`
- `PLANETARY_SER.md`
- `CANON_EOS.md`
- `ZWO_NATIVE.md`
- `NATIVE_DRIVER_SDK.md`
- `OPTICAL_TRAINS_AND_DUAL_CAMERAS.md`
- `GEMINI_EAF.md`

## Mount / navigation / solving

- `MOUNT_GEOMETRY.md` — **v9 frozen/HIL-qualified**.
- `EQDRIVE.md`
- `SYNSCAN_NETWORK.md`
- `ASCOM_CLASSIC.md`
- `STELLARIUM.md`
- `SKY_MAP.md`
- `PLATE_SOLVING.md`

- `WEBSITE_DEPLOYMENT.md` — deployment static site source та post-deploy verification.

## Workflows / platform

- `SCHEDULER.md`
- `RPI_NODE.md`
- `RPI_FIRST_HARDWARE.md`
- `BUILD_PLATFORMS.md`
- `BUILD_WINDOWS_ZWO_EAF_ABI.md` — Windows COFF-machine validation і recovery для ZWO EAF import libraries.

## History

- `CONSOLIDATION_NOTES.md`
- `RELEASE_0.2.10.50.md` … `RELEASE_0.2.10.61.md`

Historical release notes зберігаються як provenance. Поточні qualification claims визначаються `../../CURRENT_STATUS_UA.md`, `../STATUS_UA.md`, `CURRENT_CHECKLIST.md`, `RELEASE_0.2.10.61.md` і `VALIDATION.md`.

## GUI / presentation

- `NIGHT_VISION.md` — Normal, Night Vision, Strict Night Mode та display-only black→red mono/raw preview.
- `MOBILE_QML_GUI.md` — напрям mobile/touch Qt Quick/QML frontend для OAL 1.0.

- `VISUAL_OBSERVATION_IMAGE_LOCK.md` — fullscreen/projector Live View, current local sky, Image Lock, Moon/planet AF, SER UX.
