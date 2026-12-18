- Canon EOS 550D repeated-restart evidence: `../../evidence/hil/canon_evf_restart_2026-10-06/` — physical EVF працює, repeated restart до current source hardening завершився FAIL; post-fix HIL pending.
> **Canon EOS 550D EVF repeated-restart HIL (2026-10-06; post-fix retest pending):** фізичний EVF/JPEG Live View підтверджено, перші цикли Start/Stop пройшли, але наступний restart завис: GUI отримував повторні HTTP timeout, а камера лишилась у Live View до power-cycle. Source analysis виявив, що `camera.liveStop` міг стояти за normal per-device loader lane, який утримував `camera.liveFrame`, а transient `DEVICE_BUSY`/`OBJECT_NOTREADY` під час EVF restore міг призвести до втрати збереженого pre-Live-View state. Source тепер дає Canon `camera.liveStop` lock-bypassing phase-1 path, викликає його одразу з operation cancellation, використовує timed camera operation mutex, робить retry+readback verification для `Evf_OutputDevice`/`Evf_Mode`, не забуває stale cleanup state при помилці, не дозволяє новий Live View до очищення попереднього state, а in-flight frame сам завершує cleanup після stop flag. Це поки **source-qualified only**; перед release потрібні 10 послідовних Start/Stop, потім 20–30 хв EVF + Stop + still capture + USB reconnect.

> **Visual observation / current-sky source delta (2026-09-26; post-build HIL pending):** desktop source тепер має F11 fullscreen Projector Live View, latest-only GUI presenter з cadence 60 Гц і окремою telemetry capture/encoded-preview/GUI-present/record FPS, явний SER UX `ARMED`/final path/Open folder, live sky для поточного site/time із Sun/Moon/planet ephemerides та наявним star/DSO catalogue, Moon GOTO -> Lunar tracking і tracking-off Stellarium GOTO -> Sidereal tracking, calibrated Image Lock closed loop для стабільних wired/native OAL mount backends через core-owned bounded nudges, а також dedicated Moon/planet autofocus metric по limb + surface detail з pre-sweep auto-metering і final micro-refinement. Automatic Image Lock навмисно заблокований для `synscan-wifi`/`synscan-app`, доки цей transport окремо не пройде STOP HIL. Frozen direct-MC geometry v9 не змінювалась. Усі 82 поточні static guards `tools/*check.py` PASS; focused guards також PASS 43/43 high-rate та 21/21 visual/current-sky assertions. У цьому середовищі немає Qt6 development kit, тому нового native build не заявляємо; потрібні fresh Windows/MSVC build і physical HIL.

> **Pending validation added 2026-09-26:** projector/fullscreen Live View present FPS; QHY 10/30/60/MAX preview throughput після видалення duplicate GUI path; Moon/planet AF repeatability; live Sky Map Moon position/tracking; wired/native Image Lock calibration/correction; exact SER final-path/folder UX. SynScan Wi-Fi closed-loop лишається виключеним до STOP safety qualification.

> **2026-09-22 night-workflow HIL regression + source hardening (post-buildfix4, rebuild pending):** physical QHY5III462C basic capture/FITS/native Live View мають позитивний HIL, але відтворено три release-critical defects. Star/Scene/Bahtinov AF доходив до near-focus, але міг зупинитися раніше найкращої точки; на sparse high-gain field star telemetry майже всюди впиралася в detector cap `stars=100`. Star detector тепер використовує local background/MAD/SNR/HFR, stellar AF — median HFR, generic AF отримав final micro-refinement/verification, а Scene AF — менш надмірно консервативний final selection. Direct SynScan/EQDrive Wi-Fi manual motion отримав **safety FAIL** при деградації UDP: STOP не підтвердився, одна вісь продовжила рух до reboot mount. Source тепер серіалізує UDP transactions, відкидає stale replies після timeout, жорстко обмежує latency manual/status і багаторазово шле out-of-band instant STOP **обом осям до будь-якого ACK/status wait**; synchronous full-state poll прибрано з press/release hot path. Plate solve на sparse field коректно мав лише 0–3 usable matches, але adaptive exposure міряв уже robust-stretched solver image і хибно зменшував темну експозицію `1.5 -> 0.975 -> 0.63375 s`; feedback переведено на raw-linear statistics, processed-frame stars рахуються окремо. Попередній baseline static qualification — **94/94 PASS**; targeted guards для цих змін, direct-MC v9/parity, QHY Live та high-rate/Dual-Live проходять. Fresh Windows compile і post-fix physical HIL ще обов'язкові. **Geometry v9, `Axis1Sign=+1`, `Axis2Sign=-1`, Home/Park і serial/Wi-Fi polarity parity не змінювались.**

> **Bright-region regression / UVC evidence (2026-09-21):** Windows integrated OpenCV/UVC Main Live View HIL-positive за наданим screenshot. Той самий evidence показав deterministic false target `(4,4)` через unsigned `best=-1` tile accumulator. Source fix додає `oal-bright-region-smoke` та `tools/bright_region_detector_check.py`; повна Python/static matrix тепер **94/94 PASS**. Post-fix Windows HIL: **PASS**. З увімкненим `Highlight brightest region` marker став на домінуючу лампу й показав `x≈232,y≈24` з осмисленим offset від центра; історичного `(4,4)` більше немає.

> **OpenCV/UVC failed-connect regression delta (2026-09-21):** точний GUI fallback path тепер захищений regression guard. Вибрані оператором backend/endpoint після failed connect не перезаписуються старою камерою, що лишилася активною; status явно повідомляє, що вибрана конфігурація не застосована. OpenCV first-frame validation тепер допускає до 1.8 с warm-up на кожний Windows MSMF/DirectShow/auto candidate, а причини failed Main/Guide connect логуються. Повний static regression після цього delta: **93/93 PASS** (17 `tests/*.py` + 76 `tools/*_check.py`). Basic HIL Main Live View на вбудованій webcam тепер **PASS**; failed-connect/reconnect/hotplug edge cases ще pending.

> **v0.2.10.61-buildfix4 Windows/UI qualification update (2026-09-21):** поточний repository тепер проходить fresh Windows x64 build з Qt 6.10 і Visual Studio 2026/MSVC 19.51 після Qt-discovery, header-contract, ZWO EAF import-ABI та Scheduler link fixes. Перебудований OpenAstroSuite запускається; надані скриншоти класу 1920×1080 підтверджують Adaptive Desktop shell для Devices, Live/Finder, Capture/Solve, Mount & Guide, Focus, Alignment, Scheduler, Operations, OAL Server і Profile. Довгі Context-панелі прокручуються всередині панелі, а головне вікно вміщується на поточному дисплеї. Отже v0.2.10.61-buildfix4 тепер **fresh-Windows-build-qualified і current-display UI-HIL-positive**. Ширша матриця resolution/DPI/persistence та physical-device workflow HIL ще pending. Static regression лишається **91/91 PASS**.

> **v0.2.10.61-buildfix4 (2026-09-18):** Windows link на 85/95 виявив відсутнє визначення `ApplicationController::setObservationPlan()`. Реалізацію відновлено разом із persistence/resume semantics; static regression 91/91 PASS. Наступний v0.2.10.61-buildfix4 fresh Windows build успішний 2026-09-21.

# План валідації — v0.2.10.61

**Snapshot:** 2026-09-21  
**Master checklist:** `CURRENT_CHECKLIST.md`

> **Post-buildfix4 HIL tooling delta (2026-09-21):** Beta qualification path тепер доступний з PowerShell (`qualify_windows_beta.ps1`), Windows CMD (`qualify_windows_beta.cmd`) і Linux shell (`qualify_linux_beta.sh` на core `qualify_beta.py`). Runners автоматизують native registry/loader gate, збір QHY camera-max/Preview-60 telemetry, точну перевірку `recordFrames == SER header == sidecar` після штатної зупинки Live View та матрицю throughput Preview 15/30/60/MAX. `ApplicationController` зберігає фінальні Live View counters у `cancelled` operation result. Це лише source/static tooling; нового physical HIL PASS поки не заявлено.

## v0.2.10.61-buildfix4 Windows build + Adaptive Desktop UI HIL — 2026-09-21

- Fresh Windows x64 configure/build: **PASS** with Qt 6.10 + Visual Studio 2026/MSVC 19.51.
- Previous Qt discovery, `HorizontalCoord` header, ZWO EAF I386 import-library and missing `setObservationPlan()` linker blockers are all past the successful build.
- Rebuilt OpenAstroSuite runtime: **PASS** on the current desktop viewport.
- 10 screenshots (1919 px wide, ~1030 px high) cover Devices, Live/Finder, Capture/Solve, Mount & Guide, Focus, Alignment, Scheduler, Operations, OAL Server and Profile/Sky Map.
- Long Context panels visibly scroll inside the panel.
- Strict Night presentation remains compatible with Adaptive Desktop.
- Evidence: `../evidence/hil/adaptive_desktop_2026-09-21/`.
- Remaining UI acceptance: other resolutions, 100/125/150% scaling, persistence, Workspace-only and dock restore.


## Adaptive Desktop Layout v0.2.10.61

Static guard: `tools/adaptive_desktop_layout_check.py`. Fresh Windows HIL має охопити 1366×768, 1600×900, 1920×1080 і 2560×1440 з типовими 100/125/150% scaling, hide/restore панелей, docked Log, Compact, Workspace-only, restart persistence та Night/Strict themes. Source/static qualification не замінює цей screen-size HIL.


## Gate R — Restricted-sky source gate — ✅ STATIC / 🟡 HIL

- Реалізовано Assisted Polar sample за selected target і plate solve.
- Local-horizontal SVD/Kabsch fit повертає signed Alt/Az correction, RMS, sky span і confidence.
- Реалізовано Observable Sky two-corner persistence, north-wrap, Sky Map overlay та local/remote API.
- За увімкненої policy automated GOTO reject працює для synchronous та async path.
- Scheduler відкладає цілі поза region лише на безпечних acquisition boundaries; manual joystick не обмежується.
- Fresh Windows build gate закритий через current buildfix4; далі потрібен real-mount/real-sky HIL.

## Gate 0 — current Windows build qualification — ✅ ЗАКРИТО

Поточна fresh Windows x64/MSVC build-qualified база — v0.2.10.61-buildfix4 (2026-09-21). Night Vision baseline HIL-positive; Adaptive Desktop current-display UI HIL-positive.

Підтверджено host log 2026-09-08:

- знайдено та ввімкнено `LibDataChannel::LibDataChannel`;
- staged п'ять WebRTC runtime DLL з per-user vcpkg runtime;
- QHY і ZWO ASI same-architecture vendor runtime staging;
- ZWO EAF static archive відхилено/замінено на `EAF_focuser.lib`, staged same-architecture runtime;
- Canon EDSDK `EDSDK_64/Library/EDSDK.lib` спарена з `EDSDK_64/Dll`, staged дві AMD64 runtime DLL;
- configure/generate успішні;
- build дійшов до `Linking CXX executable OpenAstroSuite.exe` без compile/link failure.

`WrapVulkanHeaders`/Vulkan SDK лишається optional informational discovery і не потрібен поточному GUI/WebRTC feature set.

## Gate 1 — native vendor plugin runtime — 🟡 НАЙБЛИЖЧИЙ

Наступний startup node має перевірити buildfix9 runtime pair corrections:

1. Запустити `openastrolink-node.exe` з buildfix9 tree.
2. Вимагати `oal.canon` і `oal.zwo.eaf` у native driver registry.
3. Не повинно бути `ERROR_BAD_EXE_FORMAT`, `%1 is not a valid Win32 application` або missing vendor DLL warning.
4. Якщо обидва load — Canon/ZWO EAF Windows ABI/runtime regression закритий.

Попередній `.58` runtime smoke вже підтвердив старт node після WebRTC runtime staging та OpenCV/UVC Live View. Canon/ZWO EAF retest потрібен саме з виправленою buildfix9 vendor-runtime pair.

## Gate 2 — WebRTC transport HIL

1. `/api/v1/node/info` має показувати WebRTC available.
2. Remote Live View telemetry має показати `webrtc-datachannel`, а не лише `websocket` fallback.
3. Зламати/відновити peer/channel однієї ролі й перевірити, що тільки ця роль переходить на `/video` fallback.
4. LAN без ICE server; routed/NAT path зі STUN/TURN, коли доречно.
5. При network loss/congestion preview drops можуть рости, але capture/record FPS мають лишатися стабільними і `recordDropped=0`.
6. Повторити з simultaneous Main + Guide.

## Gate 3 — high-rate QHY / SER

1. QHY5III462C, short exposure, `Capture FPS=MAX`, `Preview=60`.
2. Записати `captureFps`, `recordFps`, `previewFps`, `previewDropped`, `recordDropped`.
3. Capture rate має перевищувати 60 FPS, якщо exposure/ROI/USB hardware це дозволяє.
4. SER 5–10 хв; `recordDropped=0`.
5. Відкрити SER в AutoStakkert і звірити frame count з OAL telemetry/sidecar.
6. Preview 15/30/60/MAX під час recording; capture/record rate не має матеріально падати через GUI preview.
7. Створити slow-preview load і перевірити, що спочатку ростуть preview drops, а не recording drops.
8. Stop/cancel має cleanly finalize SER і звільнити camera locks.

## Gate 4 — Dual Live

1. Підключити дві різні physical cameras як Main і Guide.
2. Запустити обидва streams одночасно.
3. Незалежно змінювати exposure, gain, capture limit, preview limit.
4. Перевірити окремі resource locks і telemetry.
5. WebRTC partial failure/fallback має бути per role, без duplicate healthy stream.
6. Mount/focuser commands і `/events` мають залишатися responsive.

## Gate 5 — retained mount/focus/exposure HIL

- 30–50 rapid direct-Wi-Fi manual press/release/direction changes: без ignored press і без motion після release.
- Axis inversion checkboxes: GUI state має відповідати physical direction behavior.
- Sky Map target має populate Mount-tab J2000 fields.
- Scene AF near true focus, потім deliberately offset but in-range; вимагати repeatable verified improvement і rollback safety.
- Sparse daylight still auto-exposure на target, що раніше oscillated near ~0.64/1.43 s; вимагати stable LOCK.
- Night star-field/HFR autofocus.

## Gate 6 — workflow HIL

1. Scheduler DSO block end to end.
2. ASTAP solve + sync/recenter closed loop; acceptance ~1–2 arcmin, якщо тест не задає tighter tolerance.
3. Planetary block: acquisition → detect → center → AF → ROI → SER; ROI tracking/provenance.
4. Mosaic 2×2 з footprint overlay і per-tile solve/recenter/capture.
5. Polar Alignment real-sky workflow, convergence і final solve.
6. Discovery/hotplug/replug regression.
7. Full supervised night session.

## Regression invariants

- Mount geometry v9 не змінювати без нових HIL-доказів.
- Qualified direct-MC signs: `Axis1Sign=+1`, `Axis2Sign=-1`.
- Science FITS/RAW і SER лишаються raw/undebayered там, де це визначено capture path.
- Preview може drop-атися; recording — ні.
- WebRTC congestion не має блокувати camera acquisition/SER.
- Один native physical camera не можна призначити одночасно Main і Guide.
- Native drivers — default; INDI — optional/OFF by default.

## Поточний static evidence — v0.2.10.61

- Повна repository Python/static matrix: **93/93 PASS** (включно з qualification shell-parity guard).
- Adaptive Desktop Layout guard: **39/39 PASS**.
- Retained WebRTC transport: **43/43 PASS**.
- Retained high-rate/Dual-Live: **43/43 PASS**.
- Vendor runtime PE-machine та Canon pairing targeted guards: PASS.

Історичний `.58` evidence лишається у відповідних release/evidence records.


Static checks не замінюють HIL gates вище.

## v0.2.10.59 — acceptance Night Vision

- Fresh Windows MSVC build з Qt 6.10.
- Normal → Night Vision → Strict Night Mode → Normal через `Ctrl+Shift+N`.
- Restart зі збереженим Strict: core chooser має відкриватися вже в нічній палітрі.
- Справжній кольоровий UVC preview має лишатися кольоровим навіть при увімкненій black→red опції.
- Mono/raw, Debayer OFF + black→red має показувати чорно-червону шкалу.
- Debayer ON має вимикати black→red transform.
- Strict має переводити Sky Map, histogram, reticle, astrometry/star overlays та status accents у red-only.
- FITS/RAW/SER та OALV/WebRTC payload не повинні залежати від GUI palette.


## v0.2.10.59 Night Vision acceptance

HIL update 2026-09-10:

- ✅ Night Vision і Strict Night Mode видимо перемикаються у Windows.
- ✅ Strict custom graphics — red-only.
- ✅ Optional black→red monochrome Live View palette працює на simulated star camera.
- ✅ Capture/solve image лишається grayscale: display-only separation підтверджено візуально.
- 🟡 Persistence після restart/core chooser.
- 🟡 True-colour UVC protection.
- 🟡 RAW/Bayer Debayer OFF/ON gating.

## Static qualification v0.2.10.60 — 2026-09-14

- 86/86 Python regression scripts PASS.
- Dedicated restricted-sky / Assisted Polar guard: 70 assertions + synthetic 3-D SVD rotation recovery PASS.
- `docs/openapi.yaml` успішно parse-иться як OpenAPI 3.x з новими Assisted Polar / Observable Sky routes і schema `observableSky` у profile.
- Frozen `src/core/mount_geometry.cpp` та `drivers/eqdrive/oal_driver_eqdrive.cpp` byte-identical до бази v0.2.10.59 HIL1.
- Це **лише source/static qualification**: до build/HIL-qualified статусу v0.2.10.60 ще потрібні fresh Windows build і real mount/sky HIL.


## Static qualification v0.2.10.61 — 2026-09-15

- 87/87 Python regression scripts PASS на фінальному source tree.
- Dedicated Adaptive Desktop Layout guard: 39/39 assertions PASS.
- Navigation | Workspace | Context shell, scrollable Context pages, dockable Log, Compact mode, Workspace-only mode та QSettings persistence покриті static guards.
- Frozen `src/core/mount_geometry.cpp` та `drivers/eqdrive/oal_driver_eqdrive.cpp` зберігають HIL-qualified v9 hashes.
- Це **лише source/static qualification**: потрібні fresh Windows build та HIL matrix 1366×768 / 1600×900 / 1920×1080 / 2560×1440 і 100/125/150% scaling до build/UI-qualified статусу v0.2.10.61.


## Windows Qt discovery buildfix — 2026-09-17

Зафіксована помилка: Qt Creator передавав порожній `CMAKE_PREFIX_PATH`, а raw user preset продовжував посилатися на Qt prefix, який CMake не міг використати. Build system тепер імпортує `OAS_QT_ROOT` з `.oal/native-deps-windows-x64.json`, fallback-ить на `.oal/native-qt-windows-x64.json`, перевіряє повний набір Qt module configs, сканує `C:/Qt/*/msvc*_64` та per-user Qt cache OAL і явно задає `Qt6_DIR`. `scripts/build_windows.ps1` передає `OAS_QT_ROOT` та знаходить актуальні Visual Studio C++ tools через `vswhere` перед legacy fallback paths.

Static guard: `tests/windows_qt_discovery_smoke.py`. Повна Python regression matrix repository після buildfix: **90/90 PASS**. Наступний v0.2.10.61-buildfix4 Windows configure/build успішний 2026-09-21.


## Windows header self-containment buildfix2 — 2026-09-17

Fresh Windows configure з Qt 6.10 і Visual Studio 2026 пройшов до compilation. MSVC/MOC виявив, що `src/core/application_controller.h` використовував `std::optional<HorizontalCoord>` без прямого include `core/equatorial_frames.h`. Header тепер self-contained: додано defining include та явні `<optional>`/`<vector>`. Static guard: `tests/application_controller_header_smoke.py`. Повна Python regression matrix після fix: **90/90 PASS**. Наступний v0.2.10.61-buildfix4 fresh Windows build успішний 2026-09-21.


## Windows ZWO EAF import-library ABI buildfix3 — 2026-09-18

Fresh Windows configure з Qt 6.10 / Visual Studio 2026 завершився успішно. Build пройшов попередні Qt/header blockers і дійшов до link `oal_driver_zwo_eaf.dll`, де MSVC однозначно повідомив `LNK4272: library machine type 'x86' conflicts with target machine type 'x64'` для staged `EAF_focuser.lib`. Buildfix3 додає CMake-перевірку COFF machine самої `.lib` через active MSVC linker/dump mode, автоматичне відновлення на machine-correct AMD64 DLL import library та pair-check runtime DLL. Windows vendor bootstrap отримав ту саму COFF validation і більше не використовує `Release` як архітектурний сигнал для `.lib`. Static guard: `tools/windows_zwo_eaf_import_abi_check.py` (**24 assertions PASS**). Повна Python regression matrix: **90/90 PASS**. Наступний v0.2.10.61-buildfix4 fresh Windows build успішний 2026-09-21.

- OpenCV/UVC role hardening guard: **PASS** — наявні real-frame connect validation, Windows backend fallback, idempotent reconnect/replacement diagnostics та UVC identity guard для Main/Guide; basic physical webcam Main Live View і bright-region marker HIL — PASS; reconnect/hotplug ще pending.

## Canon EVF / Sky Map orientation — source qualification
- `tools/canon_edsdk_compile_check.py`: EDSDK API-shape compile PASS через repository stub.
- `tools/canon_evf_live_view_check.py`: перевіряє EVF start/download/publish/stop/keepalive та sky-view projection/toggle.
- Physical EOS 550D sustained EVF Live View і reconnect/transport-loss ще HIL-pending.

## Source qualification state machine Canon EOS 550D EVF — 2026-10-06

- `tools/canon_evf_live_view_check.py`: 14/14 PASS.
- `tools/canon_evf_550d_state_machine_check.py`: 12/12 PASS.
- `tools/canon_edsdk_compile_check.py`: PASS через repository EDSDK API-shape stub.
- Наявні Canon capture/discovery/native-driver/pairing guards лишаються PASS.
- Physical post-fix HIL EOS 550D Start/Stop/sustained EVF ще pending.
