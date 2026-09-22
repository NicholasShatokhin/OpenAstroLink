> **2026-09-22 night-workflow HIL regression + source hardening (post-buildfix4, rebuild pending):** physical QHY5III462C basic capture/FITS/native Live View мають позитивний HIL, але відтворено три release-critical defects. Star/Scene/Bahtinov AF доходив до near-focus, але міг зупинитися раніше найкращої точки; на sparse high-gain field star telemetry майже всюди впиралася в detector cap `stars=100`. Star detector тепер використовує local background/MAD/SNR/HFR, stellar AF — median HFR, generic AF отримав final micro-refinement/verification, а Scene AF — менш надмірно консервативний final selection. Direct SynScan/EQDrive Wi-Fi manual motion отримав **safety FAIL** при деградації UDP: STOP не підтвердився, одна вісь продовжила рух до reboot mount. Source тепер серіалізує UDP transactions, відкидає stale replies після timeout, жорстко обмежує latency manual/status і багаторазово шле out-of-band instant STOP **обом осям до будь-якого ACK/status wait**; synchronous full-state poll прибрано з press/release hot path. Plate solve на sparse field коректно мав лише 0–3 usable matches, але adaptive exposure міряв уже robust-stretched solver image і хибно зменшував темну експозицію `1.5 -> 0.975 -> 0.63375 s`; feedback переведено на raw-linear statistics, processed-frame stars рахуються окремо. Попередній baseline static qualification — **94/94 PASS**; targeted guards для цих змін, direct-MC v9/parity, QHY Live та high-rate/Dual-Live проходять. Fresh Windows compile і post-fix physical HIL ще обов'язкові. **Geometry v9, `Axis1Sign=+1`, `Axis2Sign=-1`, Home/Park і serial/Wi-Fi polarity parity не змінювались.**

> **Bright-region detector hotfix + UVC HIL evidence (2026-09-21):** наданий Windows screenshot підтверджує, що вбудована OpenCV/UVC camera реально дає Main Live View після відключення раніше активної simulated camera. Той самий run показав справжній finder defect: `Highlight brightest region` завжди повертав центр першого tile (`x=4,y=4` при 320x240/bin2). Причина — `quint64 count=0,best=-1`: `best` перетворювався на `UINT64_MAX`, тому жоден tile mean не міг його замінити. Detector винесено в окремий тестований алгоритм із floating-point maximum, mapping координат у original frame та reject для flat frame. Поточна source/static matrix — **94/94 PASS**. Post-fix Windows HIL тепер **PASS**: marker став на домінуючу лампу і повертає осмислені координати original frame (`x≈232,y≈24`) замість історичного `(4,4)`. Mount geometry v9 не змінювалась.

> **OpenCV/UVC failed-connect UI + warm-up hardening delta (2026-09-21):** desktop repro показав, що після вибору `opencv` і натискання Connect GUI міг миттєво виглядати так, ніби повернувся на legacy `simulated`. Причина: коли OpenCV connect не проходив, раніше підключена simulated camera коректно залишалася активною, але кожний state refresh без пояснення переписував backend combo на фактично активний backend. Тепер Devices UI зберігає вибрані користувачем backend/endpoint до успішного connect або Disconnect, показує `Selected ... is not applied`, якщо старе підключення ще активне, та явно показує/логує причину помилки. Windows UVC probe тепер має bounded warm-up першого кадру до 1.8 с для кожного MSMF/DirectShow/auto candidate замість восьми миттєвих read(), що прибирає false-negative на асинхронному старті вбудованих камер. ApplicationController також логує failed Main/Guide camera connect. Static regression лишається **93/93 PASS**. Main Live View з вбудованої webcam тепер фізично підтверджений; failed-connect/reconnect/hotplug edge cases лишаються окремими pending gates.

> **OpenCV/UVC role hardening source delta (2026-09-21):** польовий лог показав, що `OpenCV/UVC camera 0` успішно відкрилася як Guide, а потім була замінена на `Native OAL simulated star camera`; тобто це був role replacement, а не failure OpenCV discovery. Source тепер перевіряє реальний UVC-кадр до статусу Connected, на Windows пробує MSMF -> DirectShow -> auto, робить повторний connect тієї ж камери idempotent, логує кожний camera connect/replacement, забороняє один фізичний UVC index одночасно для Main+Guide, перевіряє коректність OpenCV index і чіткіше підписує Main/Guide у desktop UI. Static qualification — **93/93 PASS**. Main Live View з вбудованої webcam тепер HIL-positive; reconnect/hotplug і Dual-Live на двох фізичних камерах ще pending. buildfix4 лишається останнім повним binary-qualified checkpoint.

> **Post-buildfix4 runtime-qualification tooling (2026-09-21):** authoritative source тепер надає Beta gates через PowerShell (`scripts/qualify_windows_beta.ps1`), Windows CMD (`scripts/qualify_windows_beta.cmd`) і native Linux shell (`scripts/qualify_linux_beta.sh`, core — `scripts/qualify_beta.py`), а також зберігає фінальну telemetry у `cancelled` Live View operation results. Це закриває прогалину вимірювання/evidence для Beta gates 1–4; поточна source/static matrix — **93/93 PASS**, включно з shell-parity guard. Але це **не** є новим Windows/Linux build або physical HIL PASS; buildfix4 лишається останнім кваліфікованим binary checkpoint.

> **v0.2.10.61-buildfix4 Windows/UI qualification update (2026-09-21):** поточний repository тепер проходить fresh Windows x64 build з Qt 6.10 і Visual Studio 2026/MSVC 19.51 після Qt-discovery, header-contract, ZWO EAF import-ABI та Scheduler link fixes. Перебудований OpenAstroSuite запускається; надані скриншоти класу 1920×1080 підтверджують Adaptive Desktop shell для Devices, Live/Finder, Capture/Solve, Mount & Guide, Focus, Alignment, Scheduler, Operations, OAL Server і Profile. Довгі Context-панелі прокручуються всередині панелі, а головне вікно вміщується на поточному дисплеї. Отже v0.2.10.61-buildfix4 тепер **fresh-Windows-build-qualified і current-display UI-HIL-positive**. Ширша матриця resolution/DPI/persistence та physical-device workflow HIL ще pending. Static regression лишається **91/91 PASS**.

> **v0.2.10.61 Windows scheduler-link buildfix4 (2026-09-18):** Fresh Windows build після buildfix3 дійшов до 85/95 і виявив один відсутній linker symbol: `ApplicationController::setObservationPlan(const ObservationPlan&, QString*)` був оголошений і використовувався, але після scheduler/restricted-sky refactor не мав визначення. Реалізацію відновлено з безпечною семантикою заміни плану: порожній plan відхиляється, активну сесію не можна підмінити, Scheduler нормалізує plan, нормалізований plan зберігається, resume cursor скидається на block 0, armed flag очищається. Додано окремий linkage-contract regression guard. Static regression — **91/91 PASS**; fresh Windows link/build лишається qualification gate.

> **v0.2.10.61 Windows ZWO EAF import-library ABI buildfix3 (2026-09-18):** Fresh Windows configure з Qt 6.10 / Visual Studio 2026 успішно пройшов, а build дійшов до link ZWO EAF driver і виявив точний ABI blocker: staged `EAF_focuser.lib` мав COFF machine `I386`, тоді як target — `AMD64`. CMake тепер перевіряє machine type самої `.lib` через активний MSVC `link /dump /headers`, відкидає static/wrong-architecture archives і автоматично шукає machine-correct import library (зокрема `C:/SDK/ZWO/EAF/lib/Windows/x64/Release/EAF_focuser.lib`). Windows bootstrap також більше не вважає `Release` доказом x64: він stage-ить лише `.lib`, що реально пройшла AMD64 COFF validation. Додано dedicated regression guard. Static regression — **90/90 PASS**; fresh Windows build після buildfix3 лишається qualification gate.

> **v0.2.10.61 Windows header self-containment buildfix2 (2026-09-17):** Fresh Windows configure уже доходить до компіляції з Qt 6.10 і Visual Studio 2026. MSVC/MOC виявив, що `application_controller.h` зберігав `std::optional<HorizontalCoord>`, але не включав `core/equatorial_frames.h`, покладаючись на порядок include у `.cpp`. Header тепер прямо включає defining header і явні `<optional>`/`<vector>` залежності. Додано окремий regression guard. Static regression — 90/90 PASS; наступний v0.2.10.61-buildfix4 Windows build успішний 2026-09-21.

> **v0.2.10.61 Windows Qt discovery buildfix (2026-09-17):** Qt Creator був зафіксований із порожнім `CMAKE_PREFIX_PATH`, а raw user preset міг містити stale hard-coded Qt prefix. Native configure тепер імпортує `OAS_QT_ROOT`, читає окремий Qt record, сканує всі `msvc*_64` kits, перевіряє потрібні Qt modules і явно задає `Qt6_DIR`. `build_windows.ps1` передає `OAS_QT_ROOT` і вміє знаходити актуальні Visual Studio C++ tools через `vswhere`. Static regression тепер 90/90 PASS; наступний v0.2.10.61-buildfix4 Windows configure/build успішний 2026-09-21.

> **Historical v0.2.10.61 source checkpoint (2026-09-15):** adaptive desktop shell тоді був лише source/static-qualified. Build gate тепер закритий buildfix4 2026-09-21; лишається ширша resolution/DPI/persistence matrix.

> **v0.2.10.60 Assisted Polar / Observable Sky source checkpoint (2026-09-14):** Додано допоміжне полярне вирівнювання через ручне доцентрування з 3-D fit у локальній горизонтальній системі, RMS/розмахом/confidence та записом як вибраної цілі, так і plate-solved центра. Додано збережувану Observable Sky Region, яку задають двома кутами в локальних Alt/Az, overlay на Sky Map, policy для automated GOTO і відкладення/перехід Scheduler на безпечних межах exposure/SER. Реалізація входить до успішно зібраного дерева v0.2.10.61-buildfix4; реальний mount/sky HIL ще потрібен. Frozen direct-MC geometry v9 не змінювалася.

> **v0.2.10.59 Night Vision HIL update (2026-09-10):** Night Vision і Strict Night Mode у desktop OpenAstroSuite тепер Windows runtime/HIL-positive. Надані HIL-скриншоти підтверджують red-only custom-графіку в Strict і чорно-червоний монохромний Live View, тоді як capture/solve image лишається у вихідній сірій палітрі. Це підтверджує задумане display-only розділення. Окремо ще треба перевірити persistence після restart, захист true-colour UVC та RAW/Debayer gating. Останнє повністю задокументоване fresh Windows build-qualified дерево — v0.2.10.58-buildfix9.

# Поточний стан — OpenAstroLink / OpenAstroSuite v0.2.10.61

**Дата snapshot:** 2026-09-22  
**Core/source version:** `0.2.10.61`  
**Windows qualification checkpoint:** `v0.2.10.61-buildfix4`  
**Master checklist:** `docs/uk/CURRENT_CHECKLIST.md`

## Головний результат v0.2.10.61

Desktop client більше не показує main workspace і всі expert controls як дві постійно широкі колонки вкладок. Нова оболонка розділяє Navigation, центральний Imaging/Dual Live/Sky Map workspace і hideable Context inspector. Довгі control pages прокручуються; diagnostics винесені в dock; Compact і Workspace-only modes зберігаються. Цей checkpoint змінює тільки presentation layer і не змінює Node API, science capture, WebRTC/OALV, Scheduler semantics чи mount geometry.

## Головний поточний результат

Поточне Windows x64/MSVC дерево (`v0.2.10.61-buildfix4`) тепер успішно конфігурується і збирається з Qt 6.10, Visual Studio 2026/MSVC 19.51 та WebRTC через `libdatachannel 0.24.5`. Перебудований Adaptive Desktop GUI також успішно запускається і має позитивний UI HIL на наданому desktop capture класу 1920×1080. CMake stage-ить WebRTC runtime DLL, виправляє ZWO EAF linkage на DLL import library, перевіряє PE-архітектуру vendor DLL і жорстко спарює AMD64 Canon `EDSDK_64/Library/EDSDK.lib` з відповідним `EDSDK_64/Dll`. Фінальна збірка доходить до `Linking CXX executable OpenAstroSuite.exe` без compiler/link errors.

Історичний blocker **clean Windows build** закритий на current buildfix4 tree. Fresh Windows build gate для v0.2.10.61 тепер закритий. Для Adaptive Desktop лишається ширша screen-size/DPI/persistence matrix; runtime device/WebRTC/QHY qualification продовжується на цьому ж current tree.

## Фізично/build підтверджено

- ✅ Adaptive Desktop v0.2.10.61-buildfix4 fresh Windows build + current-display UI HIL; evidence: `evidence/hil/adaptive_desktop_2026-09-21/`.

- ✅ Fresh Windows x64/MSVC configure 2026-09-08 з `OAL WebRTC preview transport: enabled (LibDataChannel::LibDataChannel)`.
- ✅ WebRTC runtime staging: п'ять non-CRT DLL із per-user vcpkg runtime staged у build.
- ✅ QHY і ZWO ASI same-architecture runtime staging.
- ✅ ZWO EAF CMake recovery з `EAF_focuser-static.lib` на правильну DLL import library `EAF_focuser.lib`; same-architecture runtime staging.
- ✅ Canon EDSDK pair locking: AMD64 `EDSDK_64/Library/EDSDK.lib` спарена з `EDSDK_64/Dll`, stale x86 `EDSDK/Dll` замінений; staged дві AMD64 Canon DLL.
- ✅ Fresh Windows buildfix9 build доходить до фінального link `OpenAstroSuite.exe`.
- ✅ Попередній `.58` runtime smoke: node стартує після WebRTC DLL staging, OpenCV/UVC Live View працює з `Capture FPS=MAX`, `Preview=60`.
- ✅ v0.2.10.59 Windows UI HIL: Night Vision і Strict Night Mode видимо перемикаються, Strict custom-графіка відображається red-only.
- ✅ v0.2.10.59 HIL чорно-червоного монохромного Live View на simulated star camera.
- ✅ Візуально підтверджено display-only separation: capture/solve image лишається grayscale, а Strict UI/histogram — red-only.
- ✅ Direct-MC mount coordinate model **v9** HIL-кваліфікована на реальному монтуванні з `Axis1Sign=+1`, `Axis2Sign=-1`.
- ✅ Free-point Sky Map GOTO фізично рухає реальне монтування.
- ✅ Sky Map target → Scheduler transfer працює.
- ✅ QHY5III462C still FITS і native Live View історично HIL-positive.
- ✅ Gemini focuser basic motion/status та AF cancel/start-position restore HIL-positive.
- ✅ SER відкривається в AutoStakkert.
- ✅ Mount GOTO abort HIL-positive.

## Публічний сайт/документація

- ✅ `openastro.link` і `www.openastro.link` зараз доступні та віддають HTTPS.
- 🟡 Live deployment, перевірений 2026-09-09, усе ще віддає старіший snapshot сайту, тому DNS більше не blocker; blocker — **deploy current site source**.
- ✅ Поточний repository site source тепер містить rationale проєкту, public manifesto, документацію для users/astronomers, OAL core developers, third-party integrations та driver-SDK entry points з українськими mirrors.

## Найближчий runtime/HIL

1. Продовжити Adaptive Desktop HIL на 1366×768–2560×1440 і типових 100/125/150% scaling; окремо перевірити restart persistence, Workspace-only та dock restore.

Основний візуальний HIL Night Vision тепер позитивний. Для повного acceptance Night Vision лишаються: saved Strict після restart/core chooser, true-colour UVC не має ставати червоним при ввімкненій black→red option, а також RAW/Debayer OFF/ON gating.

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
- ✅ Основна поведінка Night Vision / Strict Night Mode та mono black→red Live View palette Windows HIL-positive.
- 🟡 Для Night Vision ще лишаються persistence, true-colour UVC protection і RAW/Debayer gating.
- 🟡 Actual WebRTC transport/fallback, high-rate QHY, zero-drop SER і simultaneous Main+Guide Dual Live.

## Frozen facts монтування

- Coordinate model: **v9**.
- Qualified signs: `Axis1Sign=+1`, `Axis2Sign=-1`.
- Native serial EQDrive і direct UDP/11880 SynScan/EQDrive Wi-Fi використовують спільну Core geometry/GOTO planning.
- **Не змінювати** v9 geometry, axis meaning, Home/Park convention, serial/Wi-Fi parity або polarity без нових суперечливих HIL-доказів.
- Hidden `maxNativeGotoDeg`/15° qualification gate видалений. Operator sky-safety та explicit raw-axis mechanical guards лишаються окремими mechanisms.

## Межа Beta

Старий Windows compilation blocker закритий. Supervised `0.3 Beta` тепер блокує переважно **runtime/HIL qualification**, а не відсутність базового core implementation. Повний список — `docs/uk/CURRENT_CHECKLIST.md`, порядок робіт — `docs/uk/ROADMAP_P0_P1_IMPLEMENTATION.md`.

Smart Telescope UX лишається scope OAL 1.0.
