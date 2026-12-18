> **2026-09-22 night-workflow HIL regression + source hardening (post-buildfix4, rebuild pending):** physical QHY5III462C basic capture/FITS/native Live View мають позитивний HIL, але відтворено три release-critical defects. Star/Scene/Bahtinov AF доходив до near-focus, але міг зупинитися раніше найкращої точки; на sparse high-gain field star telemetry майже всюди впиралася в detector cap `stars=100`. Star detector тепер використовує local background/MAD/SNR/HFR, stellar AF — median HFR, generic AF отримав final micro-refinement/verification, а Scene AF — менш надмірно консервативний final selection. Direct SynScan/EQDrive Wi-Fi manual motion отримав **safety FAIL** при деградації UDP: STOP не підтвердився, одна вісь продовжила рух до reboot mount. Source тепер серіалізує UDP transactions, відкидає stale replies після timeout, жорстко обмежує latency manual/status і багаторазово шле out-of-band instant STOP **обом осям до будь-якого ACK/status wait**; synchronous full-state poll прибрано з press/release hot path. Plate solve на sparse field коректно мав лише 0–3 usable matches, але adaptive exposure міряв уже robust-stretched solver image і хибно зменшував темну експозицію `1.5 -> 0.975 -> 0.63375 s`; feedback переведено на raw-linear statistics, processed-frame stars рахуються окремо. Попередній baseline static qualification — **94/94 PASS**; targeted guards для цих змін, direct-MC v9/parity, QHY Live та high-rate/Dual-Live проходять. Fresh Windows compile і post-fix physical HIL ще обов'язкові. **Geometry v9, `Axis1Sign=+1`, `Axis2Sign=-1`, Home/Park і serial/Wi-Fi polarity parity не змінювались.**

> **OpenCV/UVC role hardening (2026-09-21, source-only):** реалізовано real-frame validation, Windows MSMF/DirectShow fallback, idempotent camera reconnect, явну діагностику replacement і захист від одного UVC index у Main+Guide. Static matrix **93/93 PASS**; physical Windows webcam HIL pending.

> **Post-buildfix4 runtime-qualification tooling (2026-09-21):** authoritative source тепер надає Beta gates через PowerShell (`scripts/qualify_windows_beta.ps1`), Windows CMD (`scripts/qualify_windows_beta.cmd`) і native Linux shell (`scripts/qualify_linux_beta.sh`, core — `scripts/qualify_beta.py`), а також зберігає фінальну telemetry у `cancelled` Live View operation results. Це закриває прогалину вимірювання/evidence для Beta gates 1–4; поточна source/static matrix — **93/93 PASS**, включно з shell-parity guard. Але це **не** є новим Windows/Linux build або physical HIL PASS; buildfix4 лишається останнім кваліфікованим binary checkpoint.

> **v0.2.10.61-buildfix4 Windows/UI qualification update (2026-09-21):** поточний repository тепер проходить fresh Windows x64 build з Qt 6.10 і Visual Studio 2026/MSVC 19.51 після Qt-discovery, header-contract, ZWO EAF import-ABI та Scheduler link fixes. Перебудований OpenAstroSuite запускається; надані скриншоти класу 1920×1080 підтверджують Adaptive Desktop shell для Devices, Live/Finder, Capture/Solve, Mount & Guide, Focus, Alignment, Scheduler, Operations, OAL Server і Profile. Довгі Context-панелі прокручуються всередині панелі, а головне вікно вміщується на поточному дисплеї. Отже v0.2.10.61-buildfix4 тепер **fresh-Windows-build-qualified і current-display UI-HIL-positive**. Ширша матриця resolution/DPI/persistence та physical-device workflow HIL ще pending. Static regression лишається **91/91 PASS**.

> **Windows buildfix3 (2026-09-18):** Qt discovery і `HorizontalCoord` header issue вже пройдені на реальному configure/compile. Останній Windows build дійшов до ZWO EAF linking і виявив I386 `EAF_focuser.lib` у staged x64 SDK. CMake/bootstrap тепер перевіряють COFF machine `.lib` archives та відновлюють verified AMD64 import library. Static matrix: **90/90 PASS**.

> Buildfix 2026-09-17: Windows Qt discovery тепер стійкий до порожнього `CMAKE_PREFIX_PATH` у Qt Creator або stale path у preset. OAL сам знаходить/валідує `OAS_QT_ROOT`, явно задає `Qt6_DIR` і сканує всі `msvc*_64` kits. Static regression: 88/88 PASS.

> v0.2.10.61 перебудовує desktop Qt Widgets GUI у Navigation | Main workspace | Context, робить усі довгі control pages scrollable, переносить Log у dock і додає persistent Compact/Workspace-only modes. `.61` fresh-Windows-build-qualified і current-display UI-HIL-positive; ширша multi-resolution/DPI/persistence HIL ще pending.

> v0.2.10.60 додала Assisted Polar Alignment через manual-recenter/plate-solve samples та persisted Observable Sky Region із Sky Map overlay, optional automated-GOTO policy і Scheduler deferral на межі завершеного exposure/SER. Функціонал `.60` compile/build-qualified через v0.2.10.61-buildfix4; real-sky/mount HIL ще pending.

# Поточний стан — OpenAstroLink / OpenAstroSuite v0.2.10.61

**Дата snapshot:** 2026-09-15  
**Core/source version:** `0.2.10.61`  
**Windows qualification checkpoint:** `buildfix9`  
**Master checklist:** `uk/CURRENT_CHECKLIST.md`

## v0.2.10.61 headline

Desktop Qt Widgets GUI тепер побудований як **Navigation | Main workspace | Context inspector**. Довгі workflow pages прокручуються замість розширення головного вікна, Log винесений у dock, Navigation/Context можна приховати, а Compact і Workspace-only режими зберігаються разом із splitter/window state. Assisted Polar / Observable Sky із v0.2.10.60 не змінювалися.

## Головний поточний результат

Поточне Windows x64/MSVC build-qualified дерево — `v0.2.10.61-buildfix4` (2026-09-21): Qt 6.10, Visual Studio 2026/MSVC 19.51, WebRTC через `libdatachannel 0.24.5`, успішний full build і позитивний Adaptive Desktop current-display UI HIL. CMake stage-ить WebRTC runtime DLL, виправляє ZWO EAF linkage на DLL import library, перевіряє PE-архітектуру vendor DLL і жорстко спарює AMD64 Canon `EDSDK_64/Library/EDSDK.lib` з відповідним `EDSDK_64/Dll`. Фінальна збірка доходить до `Linking CXX executable OpenAstroSuite.exe` без compiler/link errors.

Історичний blocker **clean Windows build** закритий на current buildfix4 tree. Fresh Windows build gate v0.2.10.61 закритий на buildfix4. Для UI лишається ширша resolution/DPI/persistence matrix; runtime device/WebRTC/QHY qualification продовжується на тому самому current tree.

## Фізично/build підтверджено

- ✅ Adaptive Desktop v0.2.10.61-buildfix4 fresh Windows build + current-display UI HIL; evidence: `evidence/hil/adaptive_desktop_2026-09-21/`.

- ✅ Fresh Windows x64/MSVC configure 2026-09-08 з `OAL WebRTC preview transport: enabled (LibDataChannel::LibDataChannel)`.
- ✅ WebRTC runtime staging: п'ять non-CRT DLL із per-user vcpkg runtime staged у build.
- ✅ QHY і ZWO ASI same-architecture runtime staging.
- ✅ ZWO EAF CMake recovery з `EAF_focuser-static.lib` на правильну DLL import library `EAF_focuser.lib`; same-architecture runtime staging.
- ✅ Canon EDSDK pair locking: AMD64 `EDSDK_64/Library/EDSDK.lib` спарена з `EDSDK_64/Dll`, stale x86 `EDSDK/Dll` замінений; staged дві AMD64 Canon DLL.
- ✅ Fresh Windows buildfix9 build доходить до фінального link `OpenAstroSuite.exe`.
- ✅ Попередній `.58` runtime smoke: node стартує після WebRTC DLL staging, OpenCV/UVC Live View працює з `Capture FPS=MAX`, `Preview=60`.
- ✅ Direct-MC mount coordinate model **v9** HIL-кваліфікована на реальному монтуванні з `Axis1Sign=+1`, `Axis2Sign=-1`.
- ✅ Free-point Sky Map GOTO фізично рухає реальне монтування.
- ✅ Sky Map target → Scheduler transfer працює.
- ✅ QHY5III462C still FITS і native Live View історично HIL-positive.
- ✅ Gemini focuser basic motion/status та AF cancel/start-position restore HIL-positive.
- ✅ SER відкривається в AutoStakkert.
- ✅ Mount GOTO abort HIL-positive.

## Найближчий runtime/HIL

1. Продовжити Adaptive Desktop HIL на 1366×768–2560×1440 і типових 100/125/150% scaling; окремо перевірити restart persistence, Workspace-only та dock restore.

2. Запустити buildfix9 node і вимагати `oal.canon` + `oal.zwo.eaf` у native registry без `ERROR_BAD_EXE_FORMAT` / `%1 is not a valid Win32 application`.
3. Підтвердити, що Live View telemetry показує actual `webrtc-datachannel`, а не лише `/video` fallback.
4. QHY short-exposure HIL: `Capture FPS=MAX`, `Preview=60`; виміряти capture/record/preview FPS і drop counters.
5. SER 5–10 хв з `recordDropped=0`, потім звірити AutoStakkert frame count з telemetry/sidecar.
6. Preview 15/30/60/MAX під час recording; preview policy не має знижувати acquisition/recording throughput.
7. Main + Guide Dual Live на двох physical cameras з independent exposure/gain/rates і per-role WebRTC fallback.
8. 30–50 rapid direct-Wi-Fi manual press/release/direction changes; жодного ignored press або continued motion after release.
9. Repeat Scene AF і sparse-scene still auto-exposure HIL; потім night star/HFR AF.
10. Scheduler → ASTAP/recenter → planetary → mosaic → Polar Alignment → full supervised night.

## High-rate/WebRTC architecture

- `captureFpsLimit=0` означає camera maximum; preview має незалежний limit, default 60 FPS.
- Raw SER append відбувається до preview/debayer/JPEG/network work.
- `/events` — JSON control/state.
- `/video` — binary OALV v1 fallback preview.
- `/webrtc` — signaling; `oalv-main` і `oalv-guide` — незалежні unordered, partially reliable DataChannel.
- OALW v1 fragments несуть наявний OALV/JPEG packet. RTP H.264/H.265/AV1 media tracks ще не реалізовані.
- Slow networking може drop-ати preview; SER recording не має silently drop-атися.

Current v0.2.10.61 static evidence: **91/91 repository regression scripts PASS**, including **39/39 Adaptive Desktop Layout**, **43/43 WebRTC**, and **43/43 high-rate/Dual-Live** checks.

## Реалізовано, але потрібен актуальний HIL

- 🟡 Direct SynScan/EQDrive Wi-Fi manual-slew retry + instant-stop + post-condition verification + fail-safe stop.
- 🟡 Stateful mount-axis inversion checkboxes.
- 🟡 Sky Map target synchronization у Mount tab.
- 🟡 Scene AF: bright-tail metering + tiled contrast + compact search + repeatability gate.
- 🟡 Sparse-scene still auto-exposure P99.5 + hysteresis/crossing + gain-change reset.
- 🟡 Camera footprints, mosaic overlay і Stellarium FOV export.
- 🟡 Actual WebRTC transport/fallback, high-rate QHY, zero-drop SER і simultaneous Main+Guide Dual Live.

## Frozen facts монтування

- Coordinate model: **v9**.
- Qualified signs: `Axis1Sign=+1`, `Axis2Sign=-1`.
- Native serial EQDrive і direct UDP/11880 SynScan/EQDrive Wi-Fi використовують спільну Core geometry/GOTO planning.
- **Не змінювати** v9 geometry, axis meaning, Home/Park convention, serial/Wi-Fi parity або polarity без нових суперечливих HIL-доказів.
- Hidden `maxNativeGotoDeg`/15° qualification gate видалений. Operator sky-safety та explicit raw-axis mechanical guards лишаються окремими mechanisms.

## Межа Beta

Старий Windows compilation blocker закритий. Supervised `0.3 Beta` тепер блокує переважно **runtime/HIL qualification**, а не відсутність базового core implementation. Повний список — `uk/CURRENT_CHECKLIST.md`, порядок робіт — `uk/ROADMAP_P0_P1_IMPLEMENTATION.md`.

## Мобільний клієнт розпочато достроково (source scaffold)

OAL 1.0 mobile/touch track уже стартував, але межа поточного 0.3 Beta від цього не змінюється. У `mobile/` є перший функціональний thin-client vertical slice:

- Android: Qt 6.10 / Qt Quick Controls, окремий CMake target для APK/AAB;
- Sailfish OS: Qt 5.6-compatible / Sailfish Silica, qmake + RPM target;
- shared C++ client у Qt-5.6-compatible підмножині: HTTP state/commands, `/events`, OALV `/video`, Live View/SER, mount STOP/manual/tracking і focuser controls.

Поки це **source/static**, доки не виконані Android/Sailfish SDK builds та device/emulator HIL. Mobile work не є blocker для 0.3 Beta. Див. `docs/uk/MOBILE_CLIENTS.md`.

Smart Telescope UX лишається scope OAL 1.0.
