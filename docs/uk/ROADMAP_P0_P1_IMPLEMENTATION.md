> **Canon EOS 550D EVF repeated-restart HIL (2026-10-06; post-fix retest pending):** фізичний EVF/JPEG Live View підтверджено, перші цикли Start/Stop пройшли, але наступний restart завис: GUI отримував повторні HTTP timeout, а камера лишилась у Live View до power-cycle. Source analysis виявив, що `camera.liveStop` міг стояти за normal per-device loader lane, який утримував `camera.liveFrame`, а transient `DEVICE_BUSY`/`OBJECT_NOTREADY` під час EVF restore міг призвести до втрати збереженого pre-Live-View state. Source тепер дає Canon `camera.liveStop` lock-bypassing phase-1 path, викликає його одразу з operation cancellation, використовує timed camera operation mutex, робить retry+readback verification для `Evf_OutputDevice`/`Evf_Mode`, не забуває stale cleanup state при помилці, не дозволяє новий Live View до очищення попереднього state, а in-flight frame сам завершує cleanup після stop flag. Це поки **source-qualified only**; перед release потрібні 10 послідовних Start/Stop, потім 20–30 хв EVF + Stop + still capture + USB reconnect.

> **Visual observation / current-sky source delta (2026-09-26; post-build HIL pending):** desktop source тепер має F11 fullscreen Projector Live View, latest-only GUI presenter з cadence 60 Гц і окремою telemetry capture/encoded-preview/GUI-present/record FPS, явний SER UX `ARMED`/final path/Open folder, live sky для поточного site/time із Sun/Moon/planet ephemerides та наявним star/DSO catalogue, Moon GOTO -> Lunar tracking і tracking-off Stellarium GOTO -> Sidereal tracking, calibrated Image Lock closed loop для стабільних wired/native OAL mount backends через core-owned bounded nudges, а також dedicated Moon/planet autofocus metric по limb + surface detail з pre-sweep auto-metering і final micro-refinement. Automatic Image Lock навмисно заблокований для `synscan-wifi`/`synscan-app`, доки цей transport окремо не пройде STOP HIL. Frozen direct-MC geometry v9 не змінювалась. Усі 82 поточні static guards `tools/*check.py` PASS; focused guards також PASS 43/43 high-rate та 21/21 visual/current-sky assertions. У цьому середовищі немає Qt6 development kit, тому нового native build не заявляємо; потрібні fresh Windows/MSVC build і physical HIL.

> **2026-09-26 source delta:** Visual Observation/Projector, live local-sky solar-system overlay, wired/native Image Lock baseline, Moon/planet AF metric та SER-path UX реалізовані й очікують Windows/HIL qualification. SynScan Wi-Fi closed-loop лишається заблокованим STOP safety.

> **2026-09-22 night-workflow HIL regression + source hardening (post-buildfix4, rebuild pending):** physical QHY5III462C basic capture/FITS/native Live View мають позитивний HIL, але відтворено три release-critical defects. Star/Scene/Bahtinov AF доходив до near-focus, але міг зупинитися раніше найкращої точки; на sparse high-gain field star telemetry майже всюди впиралася в detector cap `stars=100`. Star detector тепер використовує local background/MAD/SNR/HFR, stellar AF — median HFR, generic AF отримав final micro-refinement/verification, а Scene AF — менш надмірно консервативний final selection. Direct SynScan/EQDrive Wi-Fi manual motion отримав **safety FAIL** при деградації UDP: STOP не підтвердився, одна вісь продовжила рух до reboot mount. Source тепер серіалізує UDP transactions, відкидає stale replies після timeout, жорстко обмежує latency manual/status і багаторазово шле out-of-band instant STOP **обом осям до будь-якого ACK/status wait**; synchronous full-state poll прибрано з press/release hot path. Plate solve на sparse field коректно мав лише 0–3 usable matches, але adaptive exposure міряв уже robust-stretched solver image і хибно зменшував темну експозицію `1.5 -> 0.975 -> 0.63375 s`; feedback переведено на raw-linear statistics, processed-frame stars рахуються окремо. Попередній baseline static qualification — **94/94 PASS**; targeted guards для цих змін, direct-MC v9/parity, QHY Live та high-rate/Dual-Live проходять. Fresh Windows compile і post-fix physical HIL ще обов'язкові. **Geometry v9, `Axis1Sign=+1`, `Axis2Sign=-1`, Home/Park і serial/Wi-Fi polarity parity не змінювались.**

> **Finder delta 2026-09-21:** OpenCV/UVC Main Live View фізично підтверджено. Post-fix finder check тепер закритий: Windows HIL ставить marker найяскравішої області на відому домінуючу лампу (`x≈232,y≈24`). Scene-AF repeatability HIL можна продовжувати з виправленим target acquisition.

> **2026-09-21:** v0.2.10.61-buildfix4 fresh Windows build і baseline Adaptive Desktop runtime/UI HIL закриті. Наступний P0 більше не build plumbing: physical-device/WebRTC/QHY, Wi-Fi manual-control robustness, Scene AF/auto-exposure та end-to-end Scheduler/Astrometry/Planetary/Mosaic/Polar HIL. Multi-resolution/DPI desktop matrix лишається UI hardening, але не повертає старий compile blocker.

# Roadmap OpenAstroLink — immediate execution після v0.2.10.61

**Snapshot:** 2026-09-21  
**Master checklist:** `CURRENT_CHECKLIST.md`

Попередній blocker `fresh Windows build` закритий. Точний current Windows x64/MSVC build тепер успішно configure/link з WebRTC, WebRTC runtime staging, правильним ZWO EAF DLL import library і Canon EDSDK, жорстко спареним з AMD64 `EDSDK_64` runtime.

Найближча програма — **runtime/HIL qualification**, а не новий широкий architecture rewrite.

## v0.2.10.61 restricted-sky acceptance

1. Current buildfix4 already includes `.60` functionality in a successful Windows build; next step is real-sky/mount HIL.
2. Assisted Polar: 3–5 manual-recenter/plate-solve sample на реальному небі.
3. Фізично внести Alt/Az correction і повторити; error має зменшитися.
4. Observable Sky: записати два кути та перевірити overlay на Sky Map, включно з north-wrap за можливості.
5. Увімкнути automated-GOTO reject і перевірити відмову поза region до початку руху.
6. Перевірити, що manual joystick поза visibility region працює.
7. Scheduler: дати цілі вийти з region під час FITS/SER; активний acquisition має завершитися до deferral.
8. Перевірити перехід до іншої due/visible цілі та подальше resume deferred partial work.

## v0.2.10.61-buildfix4 execution order


Qualification helpers надають ті самі gates через PowerShell (`scripts/qualify_windows_beta.ps1`), Windows CMD (`scripts/qualify_windows_beta.cmd`) і Linux shell (`scripts/qualify_linux_beta.sh` / `scripts/qualify_beta.py`). Вони фіксують gates 1–4 як JSON/CSV/SER evidence і не замінюють physical HIL requirement.

1. Runtime-regression native plugin registry: `oal.canon` і `oal.zwo.eaf` мають load без Win32 error 193.
2. QHY high-rate HIL: short exposure, `Capture FPS=MAX`, `Preview=60`; capture/record/preview FPS і drops.
3. SER 5–10 хв з `recordDropped=0`; AutoStakkert frame count проти OAL telemetry/sidecar.
4. Preview 15/30/60/MAX під час recording; GUI preview не має матеріально знижувати recording throughput.
5. Підтвердити actual WebRTC DataChannel transport, потім failure/fallback/reconnect.
6. Main + Guide Dual Live на двох physical cameras з per-role fallback.
7. Repeat 30–50 direct-Wi-Fi manual press/release/direction changes.
8. Repeat Scene AF і sparse-scene still auto-exposure HIL; потім night HFR AF.
9. Scheduler DSO + ASTAP/recenter HIL.
10. Planetary SER/ROI executor HIL.
11. Mosaic 2×2 + footprint overlay HIL.
12. Polar Alignment real-sky HIL.
13. Discovery/hotplug regression.
14. Portable Windows package + clean-machine test.
15. Full supervised night qualification і deploy **current** `site/` source на вже live `openastro.link` DNS/HTTPS endpoint.

Не відкривати знову mount coordinate model v9 без нових суперечливих HIL-доказів. Smart Telescope UX і broad unattended-observatory automation лишаються scope OAL 1.0.

# Roadmap OpenAstroLink після v0.2.10.52

Позначки: ✅ зроблено; 🟡 частково/HIL pending; ⏳ не зроблено.

## P0

1. **Capabilities/identity/discovery — 🟡**: registry/identity/device capabilities є; треба заморозити normative schemas/versioning.  
2. **Async operations — 🟡**: slew/exposure/autofocus готові; треба перевести решту довгих workflows і додати durable recovery.  
3. **Idempotency/locks — 🟡**: locks/queueing є; `Idempotency-Key` і повний lock graph ще немає.  
4. **Security/safety — ⏳**: TLS/auth/roles/scopes/audit/emergency stop/weather/roof/power policy.  
5. **Science data plane — 🟡**: native frame/preview foundation є; FITS/RAW/SER/checksum/resume/zero-copy/object storage ще треба.  
6. **Reliable WS — ⏳**: stream ID/sequence/replay/lastSequence/snapshot contract.  
7. **Error model — 🟡**: structured operation problems є; повний RFC 9457 HTTP ще ні.  
8. **Conformance — 🟡**: simulator/checks є; public black-box suite ще ні.

## P1

- **Sky Map navigation — ✅ MVP**: v0.2.10.51 додав offline left-side map з catalogue targets, pan/zoom/search і telescope/solved/FOV overlays. v0.2.10.52 додає вибір довільної видимої точки неба з тим самим Slew/Sync/Scheduler contract. Catalogue-object → Scheduler transfer уже підтверджений у працюючому GUI; free-point UI/HIL smoke ще треба швидко перевірити. Full planetarium/Smart Telescope presentation лишається later scope.
- **Sky Map framing — ✅ implemented / HIL pending**: measured solved rectangle, predicted main/guide footprints, Scheduler-synchronized mosaic grid та optional Stellarium Remote Control export є у v0.2.10.53. Full planetarium/Smart Telescope presentation лишається для 1.0.
- Filter wheel, rotator, dome/roof, weather/safety, power/switch, cover/calibrator, GPS/time — ⏳.
- ASTAP — 🟡; astrometry.net production adapter — ⏳.
- Durable mixed-mode scheduler — 🟡 supervised DSO executor / ⏳ durable + planetary: v0.2.10.46 вже виконує slew → solve/recenter → autofocus → FITS/RAW × N і periodic recenter/autofocus; v0.2.10.47 додає planetary SER, full-frame acquisition, ROI tracking/provenance та опційний calibrated mount recenter; далі temperature focus, constraints, checkpoints/restart, meridian flip, weather/recovery. Повна модель — `SCHEDULER.md`.
- Guiding — 🟡 foundation; calibration/RMS/dither/backlash/lost-star recovery — ⏳.
- Geometric Bahtinov — ⏳.
- Sandboxed driver host + public C++/Python/Rust SDKs — ⏳.

## Найближча послідовність

1. Fresh build current high-rate branch.
2. High-rate main-camera + SER zero-drop HIL.
3. Dual Live main+guide HIL.
4. Repeat direct-Wi-Fi manual-slew HIL.
5. Repeat scene autofocus і still auto-exposure HIL; потім night star/HFR AF.
6. Scheduler HIL.
7. Mosaic HIL.
8. Polar Alignment HIL.
9. Full supervised night qualification.
10. Після Beta workflow gates продовжити production guiding, durable session/data-plane та решту P0 hardening.
11. Smart Telescope UX лишити в OAL 1.0 track.

**Supervised first-light:** build + HIL + ASTAP + autofocus.  
**Повний imaging workflow:** додати closed-loop GOTO, polar alignment, DSO storage, SER.  
**Autonomous observatory:** guiding + durable scheduler + safety/recovery.  
**Public OAL ecosystem:** усі P0 + conformance suite.

## Ціль OAL 1.0 — автономна обсерваторія

Заплановано, але ще не завершено: TLS/auth/roles/audit, idempotency, durable operations, replayable events, safety/weather/roof/power interlocks, emergency stop, production guiding, durable mixed DSO/planetary scheduler, automatic meridian flip recovery, durable science data/provenance, driver isolation та public conformance. Це явні roadmap-вимоги 1.0, а не твердження про поточну beta.

## Immediate Windows gate після buildfix8
Перед high-rate/QHY WebRTC throughput sequence треба закрити два native vendor plugin loader failures: виконати AMD64 runtime repair/diagnostic, вимагати завантаження Canon EDSDK і ZWO EAF без `ERROR_BAD_EXE_FORMAT`, а вже потім продовжити camera-max/Preview-60 та zero-record-drop SER HIL.

## Desktop night UI та mobile GUI OAL 1.0

- **v0.2.10.59 / Beta:** Qt Widgets Normal + Night Vision + Strict Night Mode; optional black→red display palette для mono/raw; завершити Windows/UI HIL.
- **OAL 1.0:** залишити Widgets expert desktop client і доростити окремий mobile/touch frontend. Уже є v0.1 source scaffold: Android Qt 6.10 + Sailfish Qt 5.6-compatible зі спільним OAL HTTP/events/OALV client. Android WebRTC, Sky Map, target workflows, Night/Strict Night і device HIL ще pending. Hardware ownership лишається в OAL Node.

### OpenCV/UVC compatibility hardening

- Source hardening: readable-frame connect validation, Windows MSMF -> DirectShow -> auto fallback, idempotent reconnect/replacement diagnostics та Main/Guide same-index guard — реалізовано; **93/93 static PASS**.
- Залишковий gate: fresh Windows build і HIL на вбудованій webcam (connect, Live View, restart persistence, true-colour path).

- Canon EOS EVF Live View: source implementation завершено; наступний gate — EOS 550D sustained HIL (FPS, 20–30 хв thermal/power stability, stop/restart, USB loss/reconnect).
- Sky Map orientation: observer sky-view тепер default; map-view лишається operator preference.

### P0 follow-up сумісності Canon EVF
- Source hardening EOS 550D для TFT+PC EVF, перевірки реального старту та interruptible Stop завершено.
- Залишковий gate: 10x Start/Stop, 20–30 хв sustained EVF, still capture після Stop та USB reconnect на фізичному EOS 550D.
