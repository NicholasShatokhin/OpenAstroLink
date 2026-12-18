> **Примітка до Windows rebuild (2026-10-09):** після виправлення MSVC linker environment збірка дійшла до Canon driver і виявила C3487 в EVF restore lambda. Lambda тепер явно повертає `EdsError`, а EDSDK compile stub моделює long-valued error constants реального Canon header. Потрібно просто повторити clean Windows build; rollback source не потрібен.

> **Canon EOS 550D EVF repeated-restart HIL (2026-10-06; post-fix retest pending):** фізичний EVF/JPEG Live View підтверджено, перші цикли Start/Stop пройшли, але наступний restart завис: GUI отримував повторні HTTP timeout, а камера лишилась у Live View до power-cycle. Source analysis виявив, що `camera.liveStop` міг стояти за normal per-device loader lane, який утримував `camera.liveFrame`, а transient `DEVICE_BUSY`/`OBJECT_NOTREADY` під час EVF restore міг призвести до втрати збереженого pre-Live-View state. Source тепер дає Canon `camera.liveStop` lock-bypassing phase-1 path, викликає його одразу з operation cancellation, використовує timed camera operation mutex, робить retry+readback verification для `Evf_OutputDevice`/`Evf_Mode`, не забуває stale cleanup state при помилці, не дозволяє новий Live View до очищення попереднього state, а in-flight frame сам завершує cleanup після stop flag. Це поки **source-qualified only**; перед release потрібні 10 послідовних Start/Stop, потім 20–30 хв EVF + Stop + still capture + USB reconnect.


### Примітка щодо Windows build environment (2026-10-09)
Якщо встановлено Strawberry Perl/MinGW/MSYS, використовуйте `scripts/build_windows.cmd` / `.ps1`: wrapper тепер примусово бере MSVC `link.exe` з `VCToolsInstallDir` і автоматично виправляє закешований вибір GNU `ld.exe`.


> **Visual observation / current-sky source delta (2026-09-26; post-build HIL pending):** desktop source тепер має F11 fullscreen Projector Live View, latest-only GUI presenter з cadence 60 Гц і окремою telemetry capture/encoded-preview/GUI-present/record FPS, явний SER UX `ARMED`/final path/Open folder, live sky для поточного site/time із Sun/Moon/planet ephemerides та наявним star/DSO catalogue, Moon GOTO -> Lunar tracking і tracking-off Stellarium GOTO -> Sidereal tracking, calibrated Image Lock closed loop для стабільних wired/native OAL mount backends через core-owned bounded nudges, а також dedicated Moon/planet autofocus metric по limb + surface detail з pre-sweep auto-metering і final micro-refinement. Automatic Image Lock навмисно заблокований для `synscan-wifi`/`synscan-app`, доки цей transport окремо не пройде STOP HIL. Frozen direct-MC geometry v9 не змінювалась. Усі 82 поточні static guards `tools/*check.py` PASS; focused guards також PASS 43/43 high-rate та 21/21 visual/current-sky assertions. У цьому середовищі немає Qt6 development kit, тому нового native build не заявляємо; потрібні fresh Windows/MSVC build і physical HIL.

> **2026-09-26 visual-observation source delta:** Реалізовано F11 projector Live View, latest-frame FPS presentation, live current-sky solar-system overlay, wired/native Image Lock із node-owned timed nudges, Moon/planet AF metric, явний Moon tracking shortcut та SER path/folder UX. Fresh Windows build і physical HIL ще pending; SynScan Wi-Fi Image Lock лишається вимкненим після STOP safety failure 2026-09-25.

> **2026-09-22 night-workflow HIL regression + source hardening (post-buildfix4, rebuild pending):** physical QHY5III462C basic capture/FITS/native Live View мають позитивний HIL, але відтворено три release-critical defects. Star/Scene/Bahtinov AF доходив до near-focus, але міг зупинитися раніше найкращої точки; на sparse high-gain field star telemetry майже всюди впиралася в detector cap `stars=100`. Star detector тепер використовує local background/MAD/SNR/HFR, stellar AF — median HFR, generic AF отримав final micro-refinement/verification, а Scene AF — менш надмірно консервативний final selection. Direct SynScan/EQDrive Wi-Fi manual motion отримав **safety FAIL** при деградації UDP: STOP не підтвердився, одна вісь продовжила рух до reboot mount. Source тепер серіалізує UDP transactions, відкидає stale replies після timeout, жорстко обмежує latency manual/status і багаторазово шле out-of-band instant STOP **обом осям до будь-якого ACK/status wait**; synchronous full-state poll прибрано з press/release hot path. Plate solve на sparse field коректно мав лише 0–3 usable matches, але adaptive exposure міряв уже robust-stretched solver image і хибно зменшував темну експозицію `1.5 -> 0.975 -> 0.63375 s`; feedback переведено на raw-linear statistics, processed-frame stars рахуються окремо. Попередній baseline static qualification — **94/94 PASS**; targeted guards для цих змін, direct-MC v9/parity, QHY Live та high-rate/Dual-Live проходять. Fresh Windows compile і post-fix physical HIL ще обов'язкові. **Geometry v9, `Axis1Sign=+1`, `Axis2Sign=-1`, Home/Park і serial/Wi-Fi polarity parity не змінювались.**

> **2026-09-21 finder hotfix:** Windows integrated OpenCV/UVC Main Live View підтверджено HIL evidence. Окремий bright-region bug, який примусово давав `(4,4)`, знайдено в unsigned `best=-1` accumulator і виправлено окремим detector + regression test. Source/static matrix: **94/94 PASS**; post-fix Windows visual HIL тепер **PASS**: marker став на домінуючу лампу, `x≈232,y≈24`.

> **OpenCV/UVC hardening (2026-09-21, лише source):** runtime log показав, що UVC index 0 успішно підключився, але потім був замінений у Guide-role native simulated camera. Посилено camera-role diagnostics і UVC validation: Windows пробує MSMF/DirectShow/auto та вимагає реальний кадр до Connected; повторні connect тієї ж камери idempotent, replacement явно логується. Static matrix на тому source checkpoint: **93/93 PASS**; наступний evidence підтвердив basic integrated-webcam Main Live View.

# START HERE — OpenAstroLink / OpenAstroSuite v0.2.10.61-buildfix4

> **Shell parity note (2026-09-21):** Beta runtime qualification запускається з PowerShell, Windows CMD і native Linux shell; див. `docs/uk/HIGH_RATE_STREAMING.md`.


> **Post-buildfix4 source delta (2026-09-21):** для Beta gates 1–4 додано відтворювані entry points для PowerShell, Windows CMD і Linux shell (`scripts/qualify_windows_beta.ps1`, `.cmd`, `scripts/qualify_linux_beta.sh` / `scripts/qualify_beta.py`), а штатно скасований Live View тепер зберігає фінальні frame/FPS/drop/SER-path telemetry. Поточний source проходить static regression 94/94; physical Beta qualification ще pending.

**Authoritative snapshot:** 2026-09-21  
**Qualification:** fresh Windows x64 build PASS; Adaptive Desktop baseline UI HIL PASS; current source static regression 94/94 PASS.

## Читати спочатку

1. `CURRENT_STATUS_UA.md`
2. `docs/uk/CURRENT_CHECKLIST.md`
3. `docs/uk/RELEASE_0.2.10.61.md`
4. `docs/uk/ADAPTIVE_DESKTOP_LAYOUT.md`
5. `docs/uk/ASSISTED_POLAR_ALIGNMENT.md`
6. `docs/uk/OBSERVABLE_SKY_REGION.md`
7. `docs/uk/NEW_CHAT_HANDOFF.md`
8. `docs/uk/MOUNT_GEOMETRY.md`
9. `docs/uk/HIGH_RATE_STREAMING.md`
10. `docs/uk/WEBRTC_STREAMING.md`
11. `docs/uk/VALIDATION.md`
12. `docs/uk/ROADMAP_P0_P1_IMPLEMENTATION.md`
13. `PROJECT_MANIFEST_UA.md`

English documentation — canonical; `docs/uk/` і `*_UA.md` — українські mirrors.

## Frozen facts

- Direct-MC mount geometry **v9** HIL-qualified: `Axis1Sign=+1`, `Axis2Sign=-1`.
- Не змінювати geometry v9, Home/Park convention, axis meaning, polarity або serial/Wi-Fi parity без нових суперечливих HIL-доказів.
- Hidden 15° driver GOTO limit видалений; operator sky-safety і raw-axis mechanical guard — окремі mechanisms.
- Native OAL drivers — default; INDI — optional compatibility, OFF by default.
- Smart Telescope UX лишається scope OAL 1.0. Mobile Qt Quick/QML track уже стартував достроково як non-Beta-blocking source scaffold: Android Qt 6.10 + Sailfish Qt 5.6-compatible; див. `docs/uk/MOBILE_CLIENTS.md`.

## Поточний Windows state

- ✅ Qt 6.10 discovery працює навіть зі stale/empty Qt Creator `CMAKE_PREFIX_PATH`; Visual Studio 2026/MSVC 19.51 детектується.
- ✅ WebRTC/libdatachannel configure і runtime DLL staging.
- ✅ ZWO EAF wrong-architecture import-library recovery до перевіреної AMD64 `.lib`.
- ✅ Canon EDSDK AMD64 import/runtime pairing.
- ✅ Відновлено Scheduler link/persistence contract `ApplicationController::setObservationPlan()`.
- ✅ Fresh v0.2.10.61-buildfix4 build успішний; OpenAstroSuite запускається.
- ✅ Adaptive Desktop вміщується у наданий viewport класу 1920×1080; усі основні Context pages доступні, довгі панелі мають внутрішній scroll.
- 🟡 Ширша матриця 1366×768…2560×1440 і 100/125/150% DPI/persistence ще pending.

## Найближча Beta sequence

1. Canon + ZWO EAF node-registry runtime load на buildfix4.
2. QHY MAX/Preview-60 high-rate HIL + 5–10 хв zero-drop SER.
3. Actual WebRTC transport/fallback/reconnect + Main+Guide Dual Live.
4. 30–50 rapid direct-Wi-Fi press/release/direction-change HIL.
5. Scene AF і sparse-scene still auto-exposure repeatability/LOCK; потім night HFR AF.
6. Scheduler DSO + ASTAP/recenter.
7. Planetary SER/ROI.
8. Mosaic 2×2 + framing overlays.
9. Automatic + Assisted Polar Alignment і Observable Sky real-sky HIL.
10. Discovery/hotplug, portable Windows package, clean-machine test і full supervised night.

### Поточний source delta — Canon EVF / Sky orientation
Native Canon EDSDK Live View тепер використовує EVF-to-PC JPEG streaming замість repeated still captures. EOS 550D HIL ще pending. Sky Map default — observer-looking-up orientation (E ліворуч / W праворуч), як у Stellarium.

### Потрібен повторний HIL Canon EOS 550D EVF
HIL 2026-10-06 виявив дефект state machine start/stop для старого EOS. Поточний source використовує TFT+PC output, перевіряє реальний EVF-кадр до оголошення Live View готовим і перериває pending frame wait при Stop. Перед повторним тестом потрібен rebuild; Canon EVF поки HIL-pending.
