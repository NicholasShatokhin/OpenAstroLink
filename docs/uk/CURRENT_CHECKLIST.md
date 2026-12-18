> **Canon EOS 550D EVF repeated-restart HIL (2026-10-06; post-fix retest pending):** фізичний EVF/JPEG Live View підтверджено, перші цикли Start/Stop пройшли, але наступний restart завис: GUI отримував повторні HTTP timeout, а камера лишилась у Live View до power-cycle. Source analysis виявив, що `camera.liveStop` міг стояти за normal per-device loader lane, який утримував `camera.liveFrame`, а transient `DEVICE_BUSY`/`OBJECT_NOTREADY` під час EVF restore міг призвести до втрати збереженого pre-Live-View state. Source тепер дає Canon `camera.liveStop` lock-bypassing phase-1 path, викликає його одразу з operation cancellation, використовує timed camera operation mutex, робить retry+readback verification для `Evf_OutputDevice`/`Evf_Mode`, не забуває stale cleanup state при помилці, не дозволяє новий Live View до очищення попереднього state, а in-flight frame сам завершує cleanup після stop flag. Це поки **source-qualified only**; перед release потрібні 10 послідовних Start/Stop, потім 20–30 хв EVF + Stop + still capture + USB reconnect.

> **Visual observation / current-sky source delta (2026-09-26; post-build HIL pending):** desktop source тепер має F11 fullscreen Projector Live View, latest-only GUI presenter з cadence 60 Гц і окремою telemetry capture/encoded-preview/GUI-present/record FPS, явний SER UX `ARMED`/final path/Open folder, live sky для поточного site/time із Sun/Moon/planet ephemerides та наявним star/DSO catalogue, Moon GOTO -> Lunar tracking і tracking-off Stellarium GOTO -> Sidereal tracking, calibrated Image Lock closed loop для стабільних wired/native OAL mount backends через core-owned bounded nudges, а також dedicated Moon/planet autofocus metric по limb + surface detail з pre-sweep auto-metering і final micro-refinement. Automatic Image Lock навмисно заблокований для `synscan-wifi`/`synscan-app`, доки цей transport окремо не пройде STOP HIL. Frozen direct-MC geometry v9 не змінювалась. Усі 82 поточні static guards `tools/*check.py` PASS; focused guards також PASS 43/43 high-rate та 21/21 visual/current-sky assertions. У цьому середовищі немає Qt6 development kit, тому нового native build не заявляємо; потрібні fresh Windows/MSVC build і physical HIL.

> **2026-09-22 night-workflow HIL regression + source hardening (post-buildfix4, rebuild pending):** physical QHY5III462C basic capture/FITS/native Live View мають позитивний HIL, але відтворено три release-critical defects. Star/Scene/Bahtinov AF доходив до near-focus, але міг зупинитися раніше найкращої точки; на sparse high-gain field star telemetry майже всюди впиралася в detector cap `stars=100`. Star detector тепер використовує local background/MAD/SNR/HFR, stellar AF — median HFR, generic AF отримав final micro-refinement/verification, а Scene AF — менш надмірно консервативний final selection. Direct SynScan/EQDrive Wi-Fi manual motion отримав **safety FAIL** при деградації UDP: STOP не підтвердився, одна вісь продовжила рух до reboot mount. Source тепер серіалізує UDP transactions, відкидає stale replies після timeout, жорстко обмежує latency manual/status і багаторазово шле out-of-band instant STOP **обом осям до будь-якого ACK/status wait**; synchronous full-state poll прибрано з press/release hot path. Plate solve на sparse field коректно мав лише 0–3 usable matches, але adaptive exposure міряв уже robust-stretched solver image і хибно зменшував темну експозицію `1.5 -> 0.975 -> 0.63375 s`; feedback переведено на raw-linear statistics, processed-frame stars рахуються окремо. Попередній baseline static qualification — **94/94 PASS**; targeted guards для цих змін, direct-MC v9/parity, QHY Live та high-rate/Dual-Live проходять. Fresh Windows compile і post-fix physical HIL ще обов'язкові. **Geometry v9, `Axis1Sign=+1`, `Axis2Sign=-1`, Home/Park і serial/Wi-Fi polarity parity не змінювались.**

## OpenCV/UVC failed-connect hardening — 2026-09-21

| Можливість | Стан |
|---|---|
| Зберігати вибраний оператором OpenCV backend/endpoint після failed connect | ✅ source/static |
| Явний status `selected configuration is not applied`, поки стара камера лишається активною | ✅ source/static |
| Bounded warm-up першого кадру до 1.8 с для MSMF/DirectShow/auto | ✅ source/static |
| Діагностика failed Main/Guide connect у core log | ✅ source/static |
| Повний static regression після delta | ✅ 93/93 |
| Fresh Windows build + HIL на вбудованій webcam | 🟡 |

# OpenAstroLink v0.2.10.61 — актуальний master checklist

**Snapshot:** 2026-09-21  
**Canonical:** англійський `../CURRENT_CHECKLIST.md`; цей файл — український mirror.  
**Позначення:** ✅ реалізовано/кваліфіковано; 🟡 реалізовано, але потрібен актуальний HIL/runtime regression; ⬜ не завершено; 🔒 frozen за HIL-доказами.

Цей checklist є оперативним release-status view для поточного repository. Історичні release notes зберігають provenance, але поточні gates визначають цей файл, `../../CURRENT_STATUS_UA.md`, `../STATUS_UA.md`, `VALIDATION.md` і `ROADMAP_P0_P1_IMPLEMENTATION.md`.


## Post-buildfix4 Beta qualification tooling

| Можливість | Стан |
|---|---|
| PowerShell/CMD/Linux Beta qualification entry points (`qualify_windows_beta.ps1`, `.cmd`, `qualify_linux_beta.sh`) | ✅ source/static |
| Фінальні counters + SER/sidecar paths у штатно скасованому Live View | ✅ source/static |
| Автоматична точна звірка `recordFrames == SER header == sidecar` | ✅ source/static |
| Static matrix поточного source після tooling delta | ✅ 93/93 |
| Fresh Windows rebuild цього post-buildfix4 source delta | 🟡 |
| Physical Canon/EAF/QHY запуск нового qualification runner | 🟡 |

## v0.2.10.61 — Adaptive Desktop Layout

| Можливість | Стан |
|---|---|
| Трьохпанельна оболонка Navigation / workspace / context | ✅ implementation |
| Scrollable довгі Context pages | ✅ implementation |
| Hide/show Navigation і Context | ✅ |
| Dockable/hideable Log | ✅ |
| Compact layout | ✅ |
| Workspace-only mode | ✅ |
| Persistence geometry/splitter/layout state | ✅ |
| Адаптивні minimum sizes preview | ✅ |
| Current 1920×1080-class desktop UI HIL | ✅ 2026-09-21 |
| HIL 1366×768 / DPI matrix | 🟡 |
| Fresh Windows v0.2.10.61-buildfix4 build | ✅ 2026-09-21 |

## v0.2.10.60 — Assisted Polar Alignment / Observable Sky

| Можливість | Стан |
|---|---|
| Assisted Polar: manual recenter samples | ✅ implementation |
| Assisted Polar: plate-solved sample | ✅ implementation |
| Local Alt/Az SVD/Kabsch fit | ✅ implementation |
| RMS / sky span / confidence diagnostics | ✅ |
| Assisted Polar remote/API path | ✅ |
| Assisted Polar real-sky convergence HIL | 🟡 |
| Observable Sky: two-corner Alt/Az rectangle | ✅ implementation |
| North-wrap visible window | ✅ |
| Observable Sky persistence/profile | ✅ |
| Sky Map visible-region overlay | ✅ implementation |
| Optional automated-GOTO reject outside region | ✅ implementation |
| Manual joystick outside region | ✅ remains unrestricted |
| Scheduler eligibility + safe-boundary deferral | ✅ implementation |
| Scheduler deferred partial progress in-process | ✅ |
| Durable out-of-order completion journal | ⬜ OAL 1.0 |
| Observable Sky / Scheduler HIL | 🟡 |
| Current Windows build containing v0.2.10.60 features | ✅ via v0.2.10.61-buildfix4 |

## Core / архітектура

| Можливість | Стан |
|---|---|
| Node володіє обладнанням | ✅ |
| Remote/local GUI | ✅ |
| HTTP API | ✅ |
| JSON WebSocket events `/events` | ✅ |
| Binary OALV `/video` preview transport | ✅ |
| WebRTC signaling `/webrtc` | ✅ build-qualified |
| WebRTC DataChannel preview transport | ✅ build-qualified |
| Окремі Main/Guide WebRTC channels | ✅ implementation |
| Automatic OALV/WebSocket fallback | ✅ implementation |
| Per-role Main/Guide fallback | ✅ implementation |
| async operations | ✅ |
| resource locking | ✅ |
| independent Main/Guide camera locks | ✅ |
| cancel operations | ✅ |
| persisted device bindings | ✅ |
| native driver ABI/registry | ✅ |
| Native OAL drivers default | ✅ |
| INDI optional compatibility, OFF by default | ✅ |
| EN canonical docs + UA mirror | ✅ |
| durable recovery всередині operation після crash | ⬜ OAL 1.0 |
| persistent idempotency/event replay | ⬜ OAL 1.0 |
| TLS/auth/RBAC/audit | ⬜ OAL 1.0 |
| process-isolated driver host | ⬜ OAL 1.0 |

### WebRTC

Поточний path: `camera → recording branch → preview worker → JPEG/OALV → WebRTC DataChannel`. Scientific SER/raw recording залишається upstream від preview/network work.

| WebRTC | Стан |
|---|---|
| libdatachannel 0.24.5 | ✅ |
| Windows dependency bootstrap | ✅ |
| Windows Qt discovery recovery (empty/stale Qt Creator/preset path) | ✅ buildfix1 static |
| Windows runtime DLL staging | ✅ |
| PeerConnection | ✅ |
| `oalv-main` DataChannel | ✅ |
| `oalv-guide` DataChannel | ✅ |
| unordered delivery | ✅ |
| partial reliability | ✅ 150 ms |
| OALW fragmentation/reassembly | ✅ |
| latest-frame replacement | ✅ |
| 2 MiB backpressure/drop gate | ✅ |
| STUN/TURN configuration | ✅ |
| `/video` fallback | ✅ |
| node стартує з WebRTC runtime DLL | ✅ runtime smoke |
| OpenCV/UVC Live View | ✅ runtime smoke |
| OpenCV/UVC Main Live View + bright-region target acquisition | ✅ Windows HIL PASS; marker `x≈232,y≈24` на домінуючій лампі |
| підтвердити actual `webrtc-datachannel`, а не fallback | 🟡 HIL |
| WebRTC disconnect/fallback/reconnect | 🟡 HIL |
| Main + Guide simultaneous WebRTC | 🟡 HIL |
| H.264/H.265/AV1 RTP media track | ⬜ optimization |

## Монтування

Direct Motor Controller coordinate model **v9 frozen**: `Axis1Sign=+1`, `Axis2Sign=-1`. Не змінювати geometry, Home/Park convention, axis meaning, polarity або serial/Wi-Fi parity без нових суперечливих HIL-доказів.

| Можливість | Стан |
|---|---|
| ASCOM Classic / EQMOD | ✅ HIL |
| Native EQDrive | ✅ HIL |
| Direct SynScan/EQDrive Wi-Fi basic motion | ✅ HIL |
| Backend geometry parity | ✅ |
| Free-point Sky Map GOTO | ✅ HIL |
| GOTO | ✅ |
| Home/Park | ✅ HIL |
| Tracking | ✅ |
| Manual control | ✅ |
| Sync | ✅ |
| GOTO abort | ✅ HIL |
| Stellarium bridge | ✅ |
| J2000/JNow | ✅ |
| GEM/pier geometry | ✅ 🔒 v9 HIL |
| прихований 15° driver GOTO limit | ✅ removed |
| operator sky-safety окремо від geometry | ✅ |
| raw-axis mechanical guard | ✅ |
| stateful axis inversion checkboxes | 🟡 repeat HIL |
| Wi-Fi retry + instant stop | ✅ implementation |
| start/stop post-condition verification | ✅ implementation |
| fail-safe stop | ✅ implementation |
| 30–50 rapid Wi-Fi press/release/direction changes | ❌ 2026-09-22 відтворено timeout/runaway; emergency-STOP source hardening внесено, потрібен post-fix HIL |
| Sky Map target → Scheduler | ✅ HIL |
| Sky Map target → Mount tab | 🟡 repeat HIL |
| Meridian flip automation | ⬜ OAL 1.0 |
| Collision model | ⬜ OAL 1.0 |
| Pulse guiding direct-MC | ⬜ |

Native mount stack вважається геометрично працездатним. Поточна mount-side робота — robustness requalification, а не новий geometry rewrite.

## Камера / QHY

| Можливість | Стан |
|---|---|
| QHY discovery/connect | ✅ historical HIL + 2026-09-22 physical QHY5III462C reconnect/capture |
| FITS | ✅ HIL |
| Native Live View | ✅ HIL |
| Capture після Live View | ✅ HIL |
| Gain/offset/binning | ✅ |
| 8-bit high-rate mode | ✅ implementation; physical native Live View спостерігався 2026-09-22, MAX-FPS telemetry gate ще pending |
| 16-bit mode | ✅ |
| Bayer/raw | ✅ |
| Hardware ROI | ✅ implementation |
| SER | ✅ HIL |
| SER відкривається в AutoStakkert | ✅ HIL |
| SER `.txt` metadata | ✅ HIL |
| Raw SER before preview processing | ✅ |
| artificial 30 FPS cap removed | ✅ |
| `captureFpsLimit=0` = camera maximum | ✅ |
| Preview 15/30/60/MAX | ✅ implementation |
| preview droppable / recording non-droppable architecture | ✅ |
| capture/record/preview FPS telemetry | ✅ implementation |
| `previewDropped` telemetry | ✅ |
| `recordDropped` telemetry | ✅ |
| OALV binary preview | ✅ |
| WebRTC preview | ✅ build-qualified |
| QHY MAX-FPS WebRTC HIL | 🟡 |
| SER 5–10 хв endurance | 🟡 |
| `recordDropped=0` endurance acceptance | 🟡 |
| AutoStakkert frame-count equality | 🟡 |
| Preview FPS independence from recording | 🟡 |
| QHY hotplug/replug | 🟡 |
| simultaneous Main + Guide | 🟡 |

High-rate acceptance: short exposure, `Capture FPS=MAX`, `Preview=60`; виміряти `captureFps`, `recordFps`, `previewFps`, `previewDropped`, `recordDropped`. Preview може drop-атися; SER recording — ні.

## Dual Live / дві камери

| Можливість | Стан |
|---|---|
| Main camera independent lock | ✅ |
| Guide camera independent lock | ✅ |
| Main + Guide simultaneous operations | ✅ implementation |
| independent exposure/gain | ✅ |
| independent capture/preview limits | ✅ |
| different physical camera requirement | ✅ |
| duplicate native camera protection | ✅ |
| два OALV/WebRTC streams | ✅ |
| Dual Live GUI | ✅ |
| real Main+Guide HIL | 🟡 |
| per-role partial WebRTC failure | 🟡 |
| optical-axis alignment workflow | 🟡 HIL |

## ZWO

| Компонент | Стан |
|---|---|
| ZWO ASI native driver | ✅ |
| ASI hardware ROI | ✅ |
| SER/live path | ✅ |
| ZWO EAF native driver | ✅ |
| Windows EAF DLL import-library selection | ✅ buildfix5+ |
| static-archive misuse guard | ✅ |
| runtime DLL PE architecture validation | ✅ |
| ASI real HIL | ⬜ |
| EAF real HIL | 🟡 |
| `oal.zwo.eaf` node-registry runtime load після buildfix9 | 🟡 immediate |

## Canon EOS

| Можливість | Стан |
|---|---|
| Native EDSDK backend | ✅ |
| EOS 550D historical real HIL | ✅ |
| CR2/original transfer | ✅ historical HIL |
| normal exposure | ✅ |
| Bulb foundation | ✅ |
| Canon x64 import library | ✅ |
| Canon runtime PE architecture validation | ✅ |
| `EDSDK_64/Library` ↔ `EDSDK_64/Dll` pair locking | ✅ buildfix9 |
| automatic x86 EDSDK rejection | ✅ |
| fresh Windows configure/build з corrected pair | ✅ 2026-09-08 |
| `oal.canon` node-registry runtime load після buildfix9 | 🟡 immediate |
| reconnect/hotplug regression | 🟡 |
| exposure >30 s regression | 🟡 |
| dedicated EDSDK EVF Live View | 🟡 source implemented; EOS 550D HIL pending |

## Фокусування

| Можливість | Стан |
|---|---|
| Gemini native driver | ✅ |
| hardware movement | ✅ HIL |
| manual focusing | ✅ |
| AF cancel | ✅ HIL |
| restore after cancel | ✅ HIL |
| astronomical/star AF engine | ✅ |
| Scene AF | ✅ implementation |
| bright-tail AF exposure metering | ✅ |
| tiled local contrast | ✅ |
| compact coarse/fine search | ✅ |
| rollback flat curve/failure/cancel | ✅ |
| repeatability gate | ✅ |
| scheduler AF calls | ✅ |
| nearly-focused scene → AF не погіршує | 🟡 HIL |
| deliberately defocused → recover focus | 🟡 HIL |
| Scene AF repeatability | 🟡 |
| night star/HFR AF | 🟡 |
| temperature coefficient calibration | ⬜ |
| temperature compensation між exposures | ⬜ |
| thermal compensation during long session | ⬜ OAL 1.0 |
| focus-correction science metadata | ⬜ |

Scene AF = implemented, але ще не HIL-qualified.

## Still Auto Exposure

| Можливість | Стан |
|---|---|
| normalized sensor-scale handling | ✅ |
| no remote min/max restretch | ✅ |
| sparse-scene bright-tail metering | ✅ |
| P99.5 controller | ✅ |
| clipping awareness | ✅ |
| hysteresis | ✅ |
| crossing logic | ✅ |
| deadband/LOCK | ✅ |
| reset при gain change | ✅ |
| Live/AF isolation from still state | ✅ implementation |
| repeat old ~0.64 ↔ ~1.43 s sparse target | 🟡 |
| stable convergence | 🟡 HIL |
| LOCK without limit cycle | 🟡 |
| relock after real scene change | 🟡 |

## Scheduler

### Observation model

| Можливість | Стан |
|---|---|
| `ObservationPlan` | ✅ |
| `ObservationBlock` | ✅ |
| `dso-fits` | ✅ |
| `planetary-ser` | ✅ |
| `mosaic-fits` | ✅ |
| mixed block types | ✅ |

### Calendar / persistence

| Можливість | Стан |
|---|---|
| per-task date/time | ✅ |
| Start now / future start | ✅ |
| planning months/year | ✅ |
| calendar stored on node | ✅ |
| persistent completed-block cursor | ✅ |
| completed blocks not replayed after restart | ✅ |
| optional Park after | ✅ |
| auto-unpark before next task | ✅ |
| resume всередині unfinished block | ⬜ OAL 1.0 |

### GUI

| Можливість | Стан |
|---|---|
| Add/Edit/Delete/Clear | ✅ |
| Move up/down | ✅ |
| Use current telescope coordinates | ✅ |
| per-task date/time | ✅ |
| Park after | ✅ |
| Sky Map target → Scheduler | ✅ HIL |
| calendar/timeline view | ⬜ nice-to-have |
| overlap/conflict warning | ⬜ |
| drag-and-drop | ⬜ non-blocker |

### DSO automation

| Етап | Стан |
|---|---|
| Slew | ✅ |
| Solve | ✅ |
| Sync/Recenter | ✅ framework |
| Autofocus | ✅ |
| FITS × N | ✅ |
| autofocus every N | ✅ |
| solve/recenter every N | ✅ |
| scheduler camera preflight | ✅ |
| auto-stop interactive Live View | ✅ |
| full scheduler DSO HIL | 🟡 |
| ASTAP closed-loop real sky | 🟡 |
| guiding | ⬜ |
| dither | ⬜ |
| filter changes | ⬜ |
| meridian-flip recovery | ⬜ |

## Planetary automation

Поточний каркас: **GOTO → acquisition → planet detect → center → autofocus → ROI → SER**.

| Можливість | Стан |
|---|---|
| planetary block | ✅ |
| full-frame acquisition | ✅ |
| planet detection | ✅ |
| centering foundation | ✅ |
| autofocus stage | ✅ |
| hardware ROI | ✅ |
| multiple SER runs | ✅ |
| pauses | ✅ |
| fast ROI tracking | ✅ |
| `.roi.jsonl` provenance | ✅ |
| planet-lost detection | ✅ |
| optional slow mount correction | ✅ implementation |
| camera↔mount response calibration foundation | ✅ |
| real planetary scheduler HIL | 🟡 |
| automatic physical centering | 🟡 |
| ROI follows target | 🟡 |
| slow mount correction HIL | 🟡 |
| calibration-frame ROI reuse | ⬜ |
| long-session ephemeris refresh | ⬜ |

## Mosaic capture

| Можливість | Стан |
|---|---|
| `mosaic-fits` block | ✅ |
| rows × columns | ✅ |
| overlap % | ✅ |
| camera rotation | ✅ |
| FOV from sensor + optics | ✅ |
| tangent-plane tile calculation | ✅ |
| serpentine traversal | ✅ |
| slew per tile | ✅ |
| solve/recenter per tile | ✅ |
| optional AF per tile | ✅ |
| FITS × N per tile | ✅ |
| camera footprints | ✅ implementation |
| Sky Map mosaic overlay | ✅ implementation |
| Stellarium FOV export | ✅ implementation |
| real 2×2 mosaic HIL | 🟡 |
| overlay end-to-end HIL | 🟡 |
| mosaic manifest | 🟡 implementation |
| resume individual missing tiles | ⬜ OAL 1.0 |

## Polar Alignment

| Можливість | Стан |
|---|---|
| manual sample workflow | ✅ |
| automatic multi-solve workflow | ✅ |
| controlled RA slews | ✅ |
| polar-axis error estimate | ✅ |
| optional safe-sky region | ✅ |
| wrapped azimuth region | ✅ |
| full slew-path validation | ✅ |
| safe region OFF by default | ✅ |
| real-sky HIL | 🟡 |
| accuracy test | 🟡 |
| guided Alt/Az bolt instructions | 🟡 |
| iterative convergence | 🟡 |
| final verification solve | 🟡 |

## Astrometry

| Можливість | Стан |
|---|---|
| ASTAP integration | ✅ |
| solve operation | ✅ |
| scheduler solve | ✅ |
| Sync/recenter framework | ✅ |
| real-sky ASTAP qualification | 🟡 |
| ~1–2 arcmin acceptance | 🟡 |
| retries foundation | ✅ |
| failure recovery | 🟡 |
| alternative solver fallback | ⬜ |

## Guiding

| Можливість | Стан |
|---|---|
| guide-camera role | ✅ |
| simultaneous Guide Live View | ✅ implementation |
| calibration | ⬜ |
| guide-star detection | ⬜ |
| RA/DEC correction loop | ⬜ |
| direct pulse guide | ⬜ |
| dithering | ⬜ |
| settle | ⬜ |
| lost-star recovery | ⬜ |
| scheduler integration | ⬜ |

Guiding поки не hard blocker для першої supervised Beta, але лишається великою production-прогалиною.

## Інші observatory devices

API/profile foundation існує для Filter Wheel, Rotator, Dome/Roof, Weather, GPS, Power, Cover/Calibrator, Safety Monitor і Switch. Production real-device drivers/workflows — переважно **OAL 1.0**, а не blocker supervised Beta.

## Discovery / hotplug

| Можливість | Стан |
|---|---|
| async discovery | ✅ |
| explicit Refresh | ✅ |
| persisted bindings | ✅ |
| Gemini COM migration | ✅ HIL |
| predictable QHY hotplug | 🟡 |
| Canon hotplug | 🟡 |
| Gemini unplug/replug | 🟡 |
| stale GUI device cleanup | 🟡 |
| one-click Refresh guarantee | 🟡 |
| automatic reconnect policy | ⬜ |

## Desktop GUI / Night Vision

| Можливість | Стан |
|---|---|
| Qt Widgets expert/engineering desktop GUI | ✅ |
| Normal theme | ✅ |
| Night Vision чорно-червона widget theme | ✅ Windows HIL 2026-09-10 |
| Strict Night Mode red-only custom graphics | ✅ Windows HIL 2026-09-10 |
| `Ctrl+Shift+N` cycle | ✅ |
| Persistent theme ще до startup/core chooser | ✅ |
| Live View за замовчуванням не перефарбовується night mode | ✅ |
| Optional black→red для mono preview | ✅ Windows HIL на simulated mono Live View |
| True-colour preview захищений від випадкового black→red | ✅ implementation |
| v0.2.10.59 Windows UI HIL — основні visual modes | ✅ |
| Strict не перефарбовує capture/solve image pixels | ✅ visual HIL |
| Persist Strict після restart/core chooser | 🟡 acceptance |
| True-colour UVC лишається кольоровим з black→red option | 🟡 acceptance |
| RAW/Bayer Debayer OFF→red, Debayer ON→original colour | 🟡 acceptance |
| Mobile Qt Quick/QML GUI | ⬜ OAL 1.0 |

## Website

| Частина | Стан |
|---|---|
| source website | ✅ |
| EN | ✅ |
| UA | ✅ |
| feature sections | ✅ |
| Project rationale / «Навіщо OAL» | ✅ source |
| Public manifesto | ✅ source |
| User/astronomer guide | ✅ source |
| OAL core developer guide | ✅ source |
| Third-party integration guide | ✅ source |
| Native driver SDK entry point | ✅ source |
| high-rate/WebRTC content | ✅ source |
| scheduler content | ✅ |
| Supported Hardware matrix | 🟡 |
| HIL Pending / Planned matrix | 🟡 |
| Protocol/API docs | ✅ foundation |
| Roadmap | ✅ |
| `openastro.link` DNS apex + `www` | ✅ live |
| HTTPS serving | ✅ live |
| Deploy current v0.2.10.61-buildfix4 site/docs | 🟡 source updated; live deployment may lag |
| Downloads/Releases | ⬜ |

## Windows release

| Можливість | Стан |
|---|---|
| Qt 6.10 `msvc2022_64` kit + Visual Studio 2026/MSVC 19.51 x64 | ✅ |
| Current source/core | **v0.2.10.61-buildfix4** |
| Last fresh Windows build-qualified checkpoint | **v0.2.10.61-buildfix4 — 2026-09-21** |
| Current Night Vision checkpoint | **v0.2.10.59 — Windows UI HIL-positive; persistence/UVC/RAW gating acceptance ще pending** |
| WebRTC/libdatachannel bootstrap | ✅ |
| vcpkg dependency bootstrap | ✅ |
| WebRTC configure | ✅ |
| WebRTC runtime DLL staging | ✅ |
| QHY SDK/runtime staging | ✅ |
| ZWO ASI staging | ✅ |
| ZWO EAF import-lib repair | ✅ |
| Canon EDSDK x64 pair locking | ✅ |
| PE architecture validation | ✅ |
| warning cleanup | ✅ |
| fresh buildfix9 configure | ✅ 2026-09-08 |
| fresh MSVC buildfix9 | ✅ 2026-09-08 |
| `Linking CXX executable OpenAstroSuite.exe` | ✅ |
| Fresh MSVC v0.2.10.61-buildfix4 | ✅ 2026-09-21 |
| Adaptive Desktop runtime on current display | ✅ HIL 2026-09-21 |
| Multi-resolution / 100–150% DPI matrix | 🟡 |
| optional Vulkan SDK | ⬜ not required |
| OpenCV/UVC node+Live View runtime smoke | ✅ previous `.58` lineage |
| Canon driver runtime load on current buildfix4 | 🟡 immediate |
| ZWO EAF driver runtime load on current buildfix4 | 🟡 immediate |
| portable release package | ⬜ |
| Qt/OpenCV release deployment | 🟡 foundation |
| WebRTC runtime deployment | ✅ build tree |
| vendor SDK runtimes | ✅ build tree/configure validation |
| clean-machine install test | ⬜ |
| installer/portable ZIP | ⬜ |
| release notes | ✅ development checkpoint |
| signed checksums | ⬜ release |

Поточна static qualification repository: **93/93 scripts PASS**, включно з Adaptive Desktop, Restricted Sky/Assisted Polar, WebRTC, high-rate/Dual-Live, Windows Qt discovery, ZWO EAF ABI, Scheduler link-contract та qualification shell-parity guards.

## Що зараз реально блокує 0.3 Beta

Старий blocker `Clean Windows build` закритий. Поточний P0:

1. 🟡 Canon + ZWO EAF node-registry runtime load regression на current buildfix4.
2. 🟡 QHY high-rate HIL: MAX capture / Preview 60.
3. 🟡 SER 5–10 хв, `recordDropped=0`, AutoStakkert frame-count verification.
4. 🟡 Preview 15/30/60/MAX без зниження recording FPS.
5. 🟡 Actual WebRTC transport + failure/fallback HIL.
6. 🟡 Main + Guide Dual Live HIL.
7. ❌ 2026-09-22 відтворено direct-Wi-Fi timeout/runaway safety regression; emergency STOP hardening source-complete, тепер обов’язково повторити 30–50 press/release/direction changes перед promotion.
8. ✅ Marker/coordinates найяскравішої області перевірено на відомій яскравій цілі після fix `(4,4)` (`x≈232,y≈24`).
9. 🟡 Scene autofocus HIL + repeatability.
10. 🟡 Sparse-scene still auto-exposure convergence/LOCK HIL.
11. 🟡 Scheduler DSO HIL.
12. 🟡 ASTAP solve + recenter HIL.
13. 🟡 Planetary SER/ROI executor HIL.
14. 🟡 Mosaic 2×2 + footprint overlay HIL.
15. 🟡 Polar Alignment real-sky HIL.
16. 🟡 Discovery/hotplug regression.
17. ⬜ Windows portable release + clean-machine test.
18. 🟡 Deploy **current** site/docs на `openastro.link` (DNS/HTTPS уже live; deployed content stale).

Mount geometry більше не Beta blocker. Windows compilation більше не blocker. WebRTC implementation більше не blocker; **physical transport/camera qualification — blocker**.

## Beta → OAL 1.0

Після supervised 0.3 Beta для OAL 1.0 потрібна передусім production-надійність та автономність, а не чергове переписування нинішнього core. Поточний checklist 1.0:

### Durability / semantics операцій

- ⬜ Durable resume усередині FITS series, SER runs і незавершених Scheduler blocks.
- ⬜ Persistent idempotent operation IDs та replayable operation/event journal.
- ⬜ Crash-safe state transitions і recovery після restart node/process.
- ⬜ Durable out-of-order Scheduler completion journal.

### Security / remote operation

- ⬜ TLS для remote OAL endpoints.
- ⬜ Authentication, users/API tokens і role-based authorization.
- ⬜ Persistent audit trail для device/automation actions.

### Guiding / unattended imaging

- ⬜ Production guide-star selection і calibration.
- ⬜ RA/DEC correction loop / direct pulse guiding.
- ⬜ Dithering, settle і lost-star recovery.
- ⬜ Scheduler integration та recovery.

### Meridian flip / safety / observatory automation

- ⬜ Automatic meridian-flip prediction і safe exposure boundary.
- ⬜ Post-flip solve/recenter, guide reacquisition, optional AF і Scheduler resume.
- ⬜ Weather / cloud / rain / wind policy.
- ⬜ Roof/dome, power та emergency shutdown integration.
- ⬜ UPS/power-loss handling і unattended safety state machine.
- ⬜ Mechanical collision model понад уже наявний explicit raw-axis guard.

### Focusing / calibration / devices

- ⬜ Temperature focus coefficient та automatic thermal compensation.
- ⬜ Filter offsets і production filter-wheel workflow.
- ⬜ Calibration manager для dark/bias/flat/dark-flat libraries та capture.
- ⬜ Production rotator, dome/roof, weather, GPS, power, cover/calibrator, safety-monitor і switch drivers/workflows.

### Storage / science data

- ⬜ Disk-space safeguards, quotas та session organization.
- ⬜ Checksummed/resumable remote downloads і interrupted-transfer recovery.
- ⬜ Durable provenance для focus/guiding/calibration corrections.

### Driver/platform hardening

- ⬜ Process-isolated native driver host і crash containment.
- ⬜ Stable public driver SDK, ABI/versioning policy та conformance suite.
- ⬜ Hardware qualification/certification workflow.

### Scheduler 1.0

- ⬜ Visibility/altitude/airmass/Moon/twilight constraints.
- ⬜ Resource-conflict/dependency handling.
- ⬜ Weather-aware suspension і multi-night projects.
- ⬜ Durable resume з guiding/dither/filter/meridian-flip integration.

### Preview/media evolution

- ⬜ Production RTP media track із codec negotiation.
- ⬜ H.264 hardware acceleration; optional H.265/AV1 де це доцільно.
- ⬜ Adaptive bitrate/network telemetry при збереженні RAW/FITS/SER science data upstream і lossless.

### Smart Telescope + mobile GUI

- ⬜ Smart Telescope UX: target browser, Observe workflow, setup/alignment assistants та automatic focus/center orchestration.
- 🟡 Окремий Qt Quick/QML mobile/touch frontend для OAL 1.0 — є v0.1 source scaffold (Android Qt 6.10 + Sailfish Qt 5.6-compatible); SDK build/device HIL pending.
- 🟡 Android/tablet responsive layout — Connect/Dashboard/OALV Live View/SER/mount/focus vertical slice реалізовано; WebRTC, Sky Map, target selection і Scheduler monitoring лишаються.
- ⬜ Night Vision / Strict Night equivalents у QML.
- ⬜ Hardware ownership лишається в OAL Node; QML client використовує той самий API/events/WebRTC stack.

### Release engineering / ecosystem

- ⬜ Signed Windows releases, installer + portable ZIP і clean-machine CI.
- ⬜ Linux/Raspberry Pi packages та update/migration tooling.
- ⬜ Complete stable OpenAPI/protocol versioning, client examples/SDKs і third-party conformance.

### Follow-up Canon EVF
- [x] Відтворено проблему сумісності start/stop EVF на EOS 550D.
- [x] Додано TFT+PC output, перевірку стартового кадру та interruptible Stop state machine.
- [x] Фізичний EOS 550D EVF/JPEG Live View та перші Start/Stop цикли підтверджено.
- [x] Відтворено repeated-restart hang після успішних циклів; додано source hardening із loader-bypass Stop та verified stale-state cleanup.
- [ ] Перезібрати Windows і перевірити 10x Start/Stop без ручного керування камерою.
- [ ] Прогнати 20–30 хв EVF, Stop, still capture та USB reconnect regression.
