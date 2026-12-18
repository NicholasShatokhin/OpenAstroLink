> **Canon EOS 550D EVF repeated-restart HIL (2026-10-06; post-fix retest pending):** physical EVF/JPEG Live View is confirmed working and the first Start/Stop cycles succeeded, but a later restart wedged: the GUI observed repeated HTTP timeouts and the body remained in Live View until power-cycle. Source analysis found that `camera.liveStop` could be blocked behind the normal per-device loader lane held by `camera.liveFrame`, and that transient `DEVICE_BUSY`/`OBJECT_NOTREADY` during EVF restore could discard the saved pre-Live-View state. The source now gives Canon `camera.liveStop` a lock-bypassing phase-1 path, requests it immediately from operation cancellation, uses a timed camera operation mutex, performs retry+readback verification for `Evf_OutputDevice`/`Evf_Mode`, preserves stale cleanup state on failure, refuses a new Live View until stale state is cleaned, and lets an in-flight frame finish cleanup after observing the stop flag. This is **source-qualified only**; require 10 consecutive Start/Stop cycles, then 20–30 min EVF + Stop + still capture + USB reconnect before Canon EVF is release-qualified.

> **Visual observation / current-sky source delta (2026-09-26; post-build HIL pending):** the desktop source now adds F11 fullscreen Projector Live View, a latest-only 60 Hz GUI presenter with separate capture/encoded-preview/GUI-present/record FPS telemetry, explicit SER ARMED/final-path/Open-folder UX, a live site/time sky with Sun/Moon/planet ephemerides plus the existing star/DSO catalogue, Moon GOTO -> Lunar tracking and tracking-off Stellarium GOTO -> Sidereal tracking, a calibrated Image Lock closed loop for stable wired/native OAL mount backends using core-owned bounded nudges, and a dedicated Moon/planet autofocus metric using limb + surface detail with pre-sweep auto-metering and final micro-refinement. Automatic Image Lock remains intentionally blocked on `synscan-wifi`/`synscan-app` until that transport passes a separate STOP HIL gate. Frozen direct-MC geometry v9 is unchanged. All 82 current `tools/*check.py` static guards pass; focused guards also pass 43/43 high-rate and 21/21 visual/current-sky assertions. This environment has no Qt6 development kit, so no new native build is claimed; fresh Windows/MSVC build and physical HIL remain required.

> **2026-09-22 night-workflow HIL regression + source hardening (post-buildfix4, rebuild pending):** physical QHY5III462C basic capture/FITS/native Live View are HIL-positive, while three release-critical defects were reproduced. Star/Scene/Bahtinov AF reached near-focus but could stop short; star telemetry repeatedly hit the detector cap `stars=100` on a sparse high-gain field. The star detector is now local-background/MAD/SNR/HFR based, stellar AF uses median HFR, generic AF adds final micro-refinement/verification, and Scene AF final selection is less over-conservative. Direct SynScan/EQDrive Wi-Fi manual motion had a **safety FAIL** under UDP degradation: STOP could not be confirmed and one axis continued until a mount reboot. The source now serializes UDP transactions, drains stale replies, bounds manual/status latency and sends repeated out-of-band instant STOP datagrams to **both axes before any ACK/status wait**; synchronous full-state polling was removed from the press/release hot path. Plate solve correctly found only 0–3 usable matches in the sparse field, but adaptive exposure had been metering the robust-stretched solver image and wrongly reduced a dark exposure `1.5 -> 0.975 -> 0.63375 s`; feedback now uses raw-linear statistics and tracks processed-frame stars separately. Previous baseline static qualification was **94/94 PASS**; targeted guards for these changes plus direct-MC v9/parity, QHY Live and high-rate/Dual-Live pass. Fresh Windows compile and post-fix physical HIL are still required. **Geometry v9, `Axis1Sign=+1`, `Axis2Sign=-1`, Home/Park and serial/Wi-Fi polarity parity are unchanged.**

## OpenCV/UVC failed-connect hardening — 2026-09-21

| Capability | State |
|---|---|
| Preserve operator-selected OpenCV backend/endpoint after failed connect | ✅ source/static |
| Explicit `selected configuration is not applied` status while previous camera remains active | ✅ source/static |
| Bounded 1.8 s first-frame warm-up for MSMF/DirectShow/auto | ✅ source/static |
| Main/Guide failed-connect diagnostics in core log | ✅ source/static |
| Full static regression after delta | ✅ 93/93 |
| Fresh Windows build + integrated webcam HIL | 🟡 |

# OpenAstroLink v0.2.10.61 — current master checklist

**Snapshot:** 2026-09-21  
**Canonical language:** English. Ukrainian mirror: `uk/CURRENT_CHECKLIST.md`.  
**Meaning of states:** ✅ implemented/qualified; 🟡 implemented but current HIL/runtime regression is still required; ⬜ not complete; 🔒 frozen by HIL evidence.

This checklist is the operational release-status view for the current repository. Historical release notes remain useful for provenance, but this file, `../CURRENT_STATUS.md`, `STATUS.md`, `VALIDATION.md`, and `ROADMAP_P0_P1_IMPLEMENTATION.md` define the current gates.


## Post-buildfix4 Beta qualification tooling

| Capability | State |
|---|---|
| PowerShell/CMD/Linux Beta qualification entry points (`qualify_windows_beta.ps1`, `.cmd`, `qualify_linux_beta.sh`) | ✅ source/static |
| Cancelled Live View final counters + SER/sidecar paths | ✅ source/static |
| Exact `recordFrames == SER header == sidecar` automated check | ✅ source/static |
| Current source static matrix after tooling delta | ✅ 93/93 |
| Fresh Windows rebuild of this post-buildfix4 source delta | 🟡 |
| Physical Canon/EAF/QHY execution of the new qualification runner | 🟡 |

## v0.2.10.61 — Adaptive Desktop Layout

| Capability | State |
|---|---|
| Navigation / workspace / context three-panel shell | ✅ implementation |
| Scrollable long Context pages | ✅ implementation |
| Hide/show Navigation and Context | ✅ |
| Dockable/hideable Log | ✅ |
| Compact layout | ✅ |
| Workspace-only mode | ✅ |
| Persistent geometry/splitter/layout state | ✅ |
| Responsive preview minimums | ✅ |
| Current 1920×1080-class desktop UI HIL | ✅ 2026-09-21 |
| 1366×768 / multi-DPI matrix HIL | 🟡 |
| Fresh Windows v0.2.10.61-buildfix4 build | ✅ 2026-09-21 |

## v0.2.10.60 — Assisted Polar Alignment / Observable Sky

| Capability | State |
|---|---|
| Assisted Polar manual-recenter samples | ✅ implementation |
| Assisted Polar plate-solved sample | ✅ implementation |
| Local Alt/Az SVD/Kabsch fit | ✅ implementation |
| RMS / sky-span / confidence diagnostics | ✅ |
| Assisted Polar remote/API path | ✅ |
| Assisted Polar real-sky convergence HIL | 🟡 |
| Observable Sky two-corner Alt/Az rectangle | ✅ implementation |
| North-wrap visible window | ✅ |
| Observable Sky profile persistence | ✅ |
| Sky Map visible-region overlay | ✅ implementation |
| Optional automated-GOTO rejection outside region | ✅ implementation |
| Manual joystick outside region | ✅ remains unrestricted |
| Scheduler eligibility + safe-boundary deferral | ✅ implementation |
| Deferred partial progress preserved in-process | ✅ |
| Durable out-of-order completion journal | ⬜ OAL 1.0 |
| Observable Sky / Scheduler HIL | 🟡 |
| Current Windows build containing v0.2.10.60 features | ✅ via v0.2.10.61-buildfix4 |

## Core / architecture

| Capability | State |
|---|---|
| Node owns hardware | ✅ |
| Remote/local GUI | ✅ |
| HTTP API | ✅ |
| JSON WebSocket events `/events` | ✅ |
| Binary OALV `/video` preview transport | ✅ |
| WebRTC signaling `/webrtc` | ✅ build-qualified |
| WebRTC DataChannel preview transport | ✅ build-qualified |
| Independent Main/Guide WebRTC channels | ✅ implementation |
| Automatic OALV/WebSocket fallback | ✅ implementation |
| Per-role Main/Guide fallback | ✅ implementation |
| Async operations | ✅ |
| Resource locking | ✅ |
| Independent Main/Guide camera locks | ✅ |
| Cancel operations | ✅ |
| Persisted device bindings | ✅ |
| Native driver ABI/registry | ✅ |
| Native OAL drivers default | ✅ |
| INDI compatibility optional/OFF by default | ✅ |
| English canonical docs + Ukrainian mirror | ✅ |
| Durable recovery inside an operation after crash | ⬜ OAL 1.0 |
| Persistent idempotency/event replay | ⬜ OAL 1.0 |
| TLS/auth/RBAC/audit | ⬜ OAL 1.0 |
| Process-isolated driver host | ⬜ OAL 1.0 |

### WebRTC

Current path is `camera → recording branch → preview worker → JPEG/OALV → WebRTC DataChannel`. Scientific SER/raw recording remains upstream of preview/network work.

| WebRTC item | State |
|---|---|
| libdatachannel 0.24.5 | ✅ |
| Windows dependency bootstrap | ✅ |
| Windows Qt discovery recovery (empty/stale Qt Creator/preset path) | ✅ buildfix1 static |
| Windows runtime DLL staging | ✅ |
| PeerConnection | ✅ |
| `oalv-main` DataChannel | ✅ |
| `oalv-guide` DataChannel | ✅ |
| Unordered delivery | ✅ |
| Partial reliability | ✅ 150 ms |
| OALW fragmentation/reassembly | ✅ |
| Latest-frame replacement | ✅ |
| 2 MiB backpressure/drop gate | ✅ |
| STUN/TURN configuration | ✅ |
| `/video` fallback | ✅ |
| Node starts with WebRTC runtime DLLs | ✅ runtime smoke |
| OpenCV/UVC Live View | ✅ runtime smoke |
| OpenCV/UVC Main Live View + bright-region target acquisition | ✅ Windows HIL PASS; marker `x≈232,y≈24` on dominant lamp |
| Confirm actual `webrtc-datachannel` transport, not fallback | 🟡 HIL |
| WebRTC disconnect/fallback/reconnect | 🟡 HIL |
| Simultaneous Main + Guide WebRTC | 🟡 HIL |
| H.264/H.265/AV1 RTP media track | ⬜ optimization |

## Mount

Direct Motor Controller coordinate model **v9 is frozen**: `Axis1Sign=+1`, `Axis2Sign=-1`. Do not change geometry, Home/Park convention, axis meaning, polarity, or serial/Wi-Fi parity without new contradictory HIL evidence.

| Capability | State |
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
| Hidden 15° driver GOTO limit | ✅ removed |
| Operator sky-safety separate from geometry | ✅ |
| Raw-axis mechanical guard | ✅ |
| Stateful axis inversion checkboxes | 🟡 repeat HIL |
| Wi-Fi retry + instant stop | ✅ implementation |
| Manual start/stop post-condition verification | ✅ implementation |
| Fail-safe stop | ✅ implementation |
| 30–50 rapid Wi-Fi press/release/direction changes | ❌ 2026-09-22 timeout/runaway reproduced; emergency-STOP source hardening applied, post-fix HIL required |
| Sky Map target → Scheduler | ✅ HIL |
| Sky Map target → Mount tab | 🟡 repeat HIL |
| Meridian flip automation | ⬜ OAL 1.0 |
| Collision model | ⬜ OAL 1.0 |
| Direct-MC pulse guiding | ⬜ |

The native mount stack is considered geometrically functional. Current mount-side work is robustness requalification, not another geometry rewrite.

## Camera / QHY

| Capability | State |
|---|---|
| QHY discovery/connect | ✅ historical HIL + 2026-09-22 physical QHY5III462C reconnect/capture |
| FITS | ✅ HIL |
| Native Live View | ✅ HIL |
| Still capture after Live View | ✅ HIL |
| Gain/offset/binning | ✅ |
| 8-bit high-rate mode | ✅ implementation; physical native Live View observed 2026-09-22, MAX-FPS telemetry gate still pending |
| 16-bit mode | ✅ |
| Bayer/raw | ✅ |
| Hardware ROI | ✅ implementation |
| SER | ✅ HIL |
| SER opens in AutoStakkert | ✅ HIL |
| SER `.txt` metadata | ✅ HIL |
| Raw SER before preview processing | ✅ |
| Artificial 30 FPS cap removed | ✅ |
| `captureFpsLimit=0` = camera maximum | ✅ |
| Preview 15/30/60/MAX | ✅ implementation |
| Preview droppable / recording non-droppable architecture | ✅ |
| Capture/record/preview FPS telemetry | ✅ implementation |
| `previewDropped` telemetry | ✅ |
| `recordDropped` telemetry | ✅ |
| OALV binary preview | ✅ |
| WebRTC preview | ✅ build-qualified |
| QHY MAX-FPS WebRTC HIL | 🟡 |
| 5–10 minute SER endurance | 🟡 |
| `recordDropped=0` endurance acceptance | 🟡 |
| AutoStakkert frame-count equality | 🟡 |
| Preview FPS independence from recording | 🟡 |
| QHY hotplug/replug | 🟡 |
| Simultaneous Main + Guide | 🟡 |

High-rate acceptance: short exposure, `Capture FPS=MAX`, `Preview=60`, record `captureFps`, `recordFps`, `previewFps`, `previewDropped`, `recordDropped`. Preview may drop; SER recording must not silently drop.

## Dual Live / two cameras

| Capability | State |
|---|---|
| Main camera independent lock | ✅ |
| Guide camera independent lock | ✅ |
| Main + Guide simultaneous operations | ✅ implementation |
| Independent exposure/gain | ✅ |
| Independent capture/preview limits | ✅ |
| Different physical camera requirement | ✅ |
| Duplicate native camera protection | ✅ |
| Two OALV/WebRTC streams | ✅ |
| Dual Live GUI | ✅ |
| Real Main+Guide HIL | 🟡 |
| Per-role partial WebRTC failure | 🟡 |
| Optical-axis alignment workflow | 🟡 HIL |

## ZWO

| Component | State |
|---|---|
| ZWO ASI native driver | ✅ |
| ASI hardware ROI | ✅ |
| SER/live path | ✅ |
| ZWO EAF native driver | ✅ |
| Windows EAF DLL import-library selection | ✅ buildfix5+ |
| Static-archive misuse guard | ✅ |
| Runtime DLL PE architecture validation | ✅ |
| ASI real HIL | ⬜ |
| EAF real HIL | 🟡 |
| `oal.zwo.eaf` node-registry runtime load after buildfix9 | 🟡 immediate |

## Canon EOS

| Capability | State |
|---|---|
| Native EDSDK backend | ✅ |
| EOS 550D historical real HIL | ✅ |
| CR2/original transfer | ✅ historical HIL |
| Normal exposure | ✅ |
| Bulb foundation | ✅ |
| Canon x64 import library | ✅ |
| Canon runtime PE architecture validation | ✅ |
| `EDSDK_64/Library` ↔ `EDSDK_64/Dll` pair locking | ✅ buildfix9 |
| Automatic x86 EDSDK rejection | ✅ |
| Fresh Windows configure/build with corrected pair | ✅ 2026-09-08 |
| `oal.canon` node-registry runtime load after buildfix9 | 🟡 immediate |
| reconnect/hotplug regression | 🟡 |
| exposure >30 s regression | 🟡 |
| Dedicated EDSDK EVF Live View | 🟡 source implemented; EOS 550D HIL pending |

## Focusing

| Capability | State |
|---|---|
| Gemini native driver | ✅ |
| Hardware movement | ✅ HIL |
| Manual focusing | ✅ |
| AF cancel | ✅ HIL |
| Restore after cancel | ✅ HIL |
| Astronomical/star AF engine | ✅ |
| Scene AF | ✅ implementation |
| Bright-tail AF exposure metering | ✅ |
| Tiled local contrast | ✅ |
| Compact coarse/fine search | ✅ |
| Rollback on flat curve/failure/cancel | ✅ |
| Repeatability gate | ✅ |
| Scheduler AF calls | ✅ |
| Nearly focused scene → AF must not degrade | 🟡 HIL |
| Deliberately defocused → recover focus | 🟡 HIL |
| Scene AF repeatability | 🟡 |
| Night star/HFR AF | 🟡 |
| Temperature coefficient calibration | ⬜ |
| Temperature compensation between exposures | ⬜ |
| Thermal compensation during long session | ⬜ OAL 1.0 |
| Focus-correction science metadata | ⬜ |

Scene AF is implemented but not yet HIL-qualified.

## Still auto exposure

| Capability | State |
|---|---|
| Normalized sensor-scale handling | ✅ |
| No remote min/max restretch | ✅ |
| Sparse-scene bright-tail metering | ✅ |
| P99.5 controller | ✅ |
| Clipping awareness | ✅ |
| Hysteresis | ✅ |
| Crossing logic | ✅ |
| Deadband/LOCK | ✅ |
| Reset on gain change | ✅ |
| Live/AF isolation from still state | ✅ implementation |
| Repeat old ~0.64 ↔ ~1.43 s sparse target | 🟡 |
| Stable convergence | 🟡 HIL |
| LOCK without limit cycle | 🟡 |
| Relock after real scene change | 🟡 |

## Scheduler

### Observation model

| Capability | State |
|---|---|
| `ObservationPlan` | ✅ |
| `ObservationBlock` | ✅ |
| `dso-fits` | ✅ |
| `planetary-ser` | ✅ |
| `mosaic-fits` | ✅ |
| Mixed block types | ✅ |

### Calendar / persistence

| Capability | State |
|---|---|
| Per-task date/time | ✅ |
| Start now / future start | ✅ |
| Months/year planning | ✅ |
| Calendar stored on node | ✅ |
| Persistent completed-block cursor | ✅ |
| Completed blocks not replayed after restart | ✅ |
| Optional Park after | ✅ |
| Auto-unpark before next task | ✅ |
| Resume inside unfinished block | ⬜ OAL 1.0 |

### GUI

| Capability | State |
|---|---|
| Add/Edit/Delete/Clear | ✅ |
| Move up/down | ✅ |
| Use current telescope coordinates | ✅ |
| Per-task date/time | ✅ |
| Park after | ✅ |
| Sky Map target → Scheduler | ✅ HIL |
| Calendar/timeline view | ⬜ nice-to-have |
| Overlap/conflict warning | ⬜ |
| Drag-and-drop | ⬜ non-blocker |

### DSO automation

| Stage | State |
|---|---|
| Slew | ✅ |
| Solve | ✅ |
| Sync/Recenter | ✅ framework |
| Autofocus | ✅ |
| FITS × N | ✅ |
| Autofocus every N | ✅ |
| Solve/recenter every N | ✅ |
| Scheduler camera preflight | ✅ |
| Auto-stop interactive Live View | ✅ |
| Full scheduler DSO HIL | 🟡 |
| ASTAP closed-loop real sky | 🟡 |
| Guiding | ⬜ |
| Dither | ⬜ |
| Filter changes | ⬜ |
| Meridian-flip recovery | ⬜ |

## Planetary automation

Current framework: **GOTO → acquisition → planet detect → center → autofocus → ROI → SER**.

| Capability | State |
|---|---|
| Planetary block | ✅ |
| Full-frame acquisition | ✅ |
| Planet detection | ✅ |
| Centering foundation | ✅ |
| Autofocus stage | ✅ |
| Hardware ROI | ✅ |
| Multiple SER runs | ✅ |
| Pauses | ✅ |
| Fast ROI tracking | ✅ |
| `.roi.jsonl` provenance | ✅ |
| Planet-lost detection | ✅ |
| Optional slow mount correction | ✅ implementation |
| Camera↔mount response calibration foundation | ✅ |
| Real planetary scheduler HIL | 🟡 |
| Automatic physical centering | 🟡 |
| ROI follows target | 🟡 |
| Slow mount correction HIL | 🟡 |
| Calibration-frame ROI reuse | ⬜ |
| Long-session ephemeris refresh | ⬜ |

## Mosaic capture

| Capability | State |
|---|---|
| `mosaic-fits` block | ✅ |
| Rows × columns | ✅ |
| Overlap % | ✅ |
| Camera rotation | ✅ |
| FOV from sensor + optics | ✅ |
| Tangent-plane tile calculation | ✅ |
| Serpentine traversal | ✅ |
| Slew per tile | ✅ |
| Solve/recenter per tile | ✅ |
| Optional AF per tile | ✅ |
| FITS × N per tile | ✅ |
| Camera footprints | ✅ implementation |
| Sky Map mosaic overlay | ✅ implementation |
| Stellarium FOV export | ✅ implementation |
| Real 2×2 mosaic HIL | 🟡 |
| Overlay end-to-end HIL | 🟡 |
| Mosaic manifest | 🟡 implementation |
| Resume individual missing tiles | ⬜ OAL 1.0 |

## Polar Alignment

| Capability | State |
|---|---|
| Manual sample workflow | ✅ |
| Automatic multi-solve workflow | ✅ |
| Controlled RA slews | ✅ |
| Polar-axis error estimate | ✅ |
| Optional safe-sky region | ✅ |
| Wrapped azimuth region | ✅ |
| Full slew-path validation | ✅ |
| Safe region OFF by default | ✅ |
| Real-sky HIL | 🟡 |
| Accuracy test | 🟡 |
| Guided Alt/Az bolt instructions | 🟡 |
| Iterative convergence | 🟡 |
| Final verification solve | 🟡 |

## Astrometry

| Capability | State |
|---|---|
| ASTAP integration | ✅ |
| Solve operation | ✅ |
| Scheduler solve | ✅ |
| Sync/recenter framework | ✅ |
| Real-sky ASTAP qualification | 🟡 |
| ~1–2 arcmin acceptance | 🟡 |
| Retries foundation | ✅ |
| Failure recovery | 🟡 |
| Alternative solver fallback | ⬜ |

## Guiding

| Capability | State |
|---|---|
| Guide-camera role | ✅ |
| Simultaneous Guide Live View | ✅ implementation |
| Calibration | ⬜ |
| Guide-star detection | ⬜ |
| RA/DEC correction loop | ⬜ |
| Direct pulse guide | ⬜ |
| Dithering | ⬜ |
| Settle | ⬜ |
| Lost-star recovery | ⬜ |
| Scheduler integration | ⬜ |

Guiding is not a hard blocker for the first supervised Beta, but remains a major production gap.

## Other observatory devices

API/profile foundations exist for Filter Wheel, Rotator, Dome/Roof, Weather, GPS, Power, Cover/Calibrator, Safety Monitor, and Switch. Production real-device drivers/workflows are primarily **OAL 1.0** scope rather than a supervised Beta blocker.

## Discovery / hotplug

| Capability | State |
|---|---|
| Async discovery | ✅ |
| Explicit Refresh | ✅ |
| Persisted bindings | ✅ |
| Gemini COM migration | ✅ HIL |
| Predictable QHY hotplug | 🟡 |
| Canon hotplug | 🟡 |
| Gemini unplug/replug | 🟡 |
| Stale GUI device cleanup | 🟡 |
| One-click Refresh guarantee | 🟡 |
| Automatic reconnect policy | ⬜ |

## Desktop GUI / Night Vision

| Capability | State |
|---|---|
| Qt Widgets expert/engineering desktop GUI | ✅ |
| Normal theme | ✅ |
| Night Vision black/red widget theme | ✅ Windows HIL 2026-09-10 |
| Strict Night Mode red-only custom graphics | ✅ Windows HIL 2026-09-10 |
| `Ctrl+Shift+N` theme cycle | ✅ |
| Persistent theme before startup/core chooser | ✅ |
| Live View unchanged by night mode by default | ✅ |
| Optional black→red monochrome preview | ✅ Windows HIL on simulated mono Live View |
| True-colour preview protected from accidental black→red mapping | ✅ implementation |
| v0.2.10.59 Windows UI HIL — core visual modes | ✅ |
| Strict mode leaves capture/solve image pixels unmodified | ✅ visual HIL |
| Persist Strict across restart/core chooser | 🟡 acceptance |
| True-colour UVC remains colour with black→red option | 🟡 acceptance |
| RAW/Bayer Debayer OFF→red, Debayer ON→original colour | 🟡 acceptance |
| Mobile Qt Quick/QML GUI | ⬜ OAL 1.0 |

## Website

| Item | State |
|---|---|
| Site source | ✅ |
| English | ✅ |
| Ukrainian | ✅ |
| Feature sections | ✅ |
| Project rationale / “Why OAL” | ✅ source |
| Public manifesto | ✅ source |
| User & astronomer guide | ✅ source |
| OAL core developer guide | ✅ source |
| Third-party integration guide | ✅ source |
| Native driver SDK entry point | ✅ source |
| High-rate/WebRTC content | ✅ source |
| Scheduler content | ✅ |
| Supported Hardware matrix | 🟡 |
| HIL Pending / Planned matrix | 🟡 |
| Protocol/API docs | ✅ foundation |
| Roadmap | ✅ |
| `openastro.link` DNS apex + `www` | ✅ live |
| HTTPS serving | ✅ live |
| Deploy current v0.2.10.61-buildfix4 site/docs | 🟡 source updated; live deployment may lag |
| Downloads/Releases | ⬜ |

## Windows release

| Item | State |
|---|---|
| Qt 6.10 `msvc2022_64` kit + Visual Studio 2026/MSVC 19.51 x64 | ✅ |
| Current source/core | **v0.2.10.61-buildfix4** |
| Last fresh Windows build-qualified checkpoint | **v0.2.10.61-buildfix4 — 2026-09-21** |
| Current Night Vision checkpoint | **v0.2.10.59 — Windows UI HIL-positive; remaining persistence/UVC/RAW gating acceptance pending** |
| WebRTC/libdatachannel bootstrap | ✅ |
| vcpkg dependency bootstrap | ✅ |
| WebRTC configure | ✅ |
| WebRTC runtime DLL staging | ✅ |
| QHY SDK/runtime staging | ✅ |
| ZWO ASI staging | ✅ |
| ZWO EAF import-library repair | ✅ |
| ZWO EAF import-library COFF machine validation | ✅ buildfix3; verified by successful buildfix4 build |
| Canon EDSDK x64 pair locking | ✅ |
| PE architecture validation | ✅ |
| Warning cleanup | ✅ |
| Fresh buildfix9 configure | ✅ 2026-09-08 |
| Fresh MSVC buildfix9 | ✅ 2026-09-08 |
| `Linking CXX executable OpenAstroSuite.exe` | ✅ |
| Fresh MSVC v0.2.10.61-buildfix4 | ✅ 2026-09-21 |
| Adaptive Desktop runtime on current display | ✅ HIL 2026-09-21 |
| Multi-resolution / 100–150% DPI matrix | 🟡 |
| Optional Vulkan SDK | ⬜ not required |
| OpenCV/UVC node+Live View runtime smoke | ✅ previous `.58` lineage |
| Canon driver runtime load on current buildfix4 | 🟡 immediate |
| ZWO EAF runtime load after buildfix9 | 🟡 immediate |
| Portable release package | ⬜ |
| Qt/OpenCV release deployment | 🟡 foundation |
| WebRTC runtime deployment | ✅ build tree |
| Vendor SDK runtimes | ✅ build tree/configure validation |
| Clean-machine install test | ⬜ |
| Installer/portable ZIP | ⬜ |
| Release notes | ✅ development checkpoint |
| Signed checksums | ⬜ release |

Current repository static qualification: **93/93 scripts PASS**, including Adaptive Desktop, Restricted Sky/Assisted Polar, WebRTC, high-rate/Dual-Live, Windows Qt discovery, ZWO EAF ABI, Scheduler link-contract and qualification shell-parity guards.

## What currently blocks 0.3 Beta

The old `Clean Windows build` blocker is closed. Current P0 is:

1. 🟡 Canon + ZWO EAF node-registry runtime load regression on current buildfix4.
2. 🟡 QHY high-rate HIL: MAX capture / Preview 60.
3. 🟡 5–10 minute SER, `recordDropped=0`, AutoStakkert frame-count verification.
4. 🟡 Preview 15/30/60/MAX without reducing recording FPS.
5. 🟡 Actual WebRTC transport + failure/fallback HIL.
6. 🟡 Main + Guide Dual Live HIL.
7. ❌ 2026-09-22 direct-Wi-Fi timeout/runaway safety regression reproduced; emergency STOP hardening is source-complete, now rerun 30–50 press/release/direction changes before promotion.
8. ✅ Brightest-region marker/coordinates verified on a known bright target after the `(4,4)` fix (`x≈232,y≈24`).
9. ❌/🟡 2026-09-22 AF near-focus regression reproduced in Stars/Scene/Bahtinov; source HFR/micro-refine hardening applied, post-fix repeatability HIL required.
10. 🟡 Sparse-scene still auto-exposure convergence/LOCK HIL.
11. 🟡 Scheduler DSO HIL.
12. 🟡 ASTAP solve + recenter HIL.
13. 🟡 Planetary SER/ROI executor HIL.
14. 🟡 Mosaic 2×2 + footprint overlay HIL.
15. 🟡 Polar Alignment real-sky HIL.
16. 🟡 Discovery/hotplug regression.
17. ⬜ Windows portable release + clean-machine test.
18. 🟡 Deploy the **current** site/docs to `openastro.link` (DNS/HTTPS are already live; deployed content is stale).

Mount geometry is no longer a Beta blocker. Windows compilation is no longer a blocker. WebRTC implementation is no longer a blocker; **physical transport/camera qualification is**.

## Beta → OAL 1.0

After the supervised 0.3 Beta, OAL 1.0 requires production reliability/autonomy rather than another rewrite of the current core. The current 1.0 checklist is:

### Durability / operation semantics

- ⬜ Durable resume inside FITS series, SER runs and unfinished scheduler blocks.
- ⬜ Persistent idempotent operation IDs and replayable operation/event journal.
- ⬜ Crash-safe state transitions and recovery after node/process restart.
- ⬜ Durable out-of-order Scheduler completion journal.

### Security / remote operation

- ⬜ TLS for remote OAL endpoints.
- ⬜ Authentication, users/API tokens and role-based authorization.
- ⬜ Persistent audit trail for device and automation actions.

### Guiding / unattended imaging

- ⬜ Production guide-star selection and calibration.
- ⬜ RA/DEC correction loop / direct pulse guiding.
- ⬜ Dithering, settle and lost-star recovery.
- ⬜ Scheduler integration and recovery.

### Meridian flip / safety / observatory automation

- ⬜ Automatic meridian-flip prediction and safe exposure boundary.
- ⬜ Post-flip solve/recenter, guide reacquisition, optional AF and scheduler resume.
- ⬜ Weather / cloud / rain / wind policy.
- ⬜ Roof/dome, power and emergency shutdown integration.
- ⬜ UPS/power-loss handling and unattended safety state machine.
- ⬜ Mechanical collision model beyond the existing explicit raw-axis guard.

### Focusing / calibration / devices

- ⬜ Temperature focus coefficient and automatic thermal compensation.
- ⬜ Filter offsets and production filter-wheel workflow.
- ⬜ Calibration manager for dark/bias/flat/dark-flat libraries and capture.
- ⬜ Production rotator, dome/roof, weather, GPS, power, cover/calibrator, safety-monitor and switch drivers/workflows.

### Storage / science data

- ⬜ Disk-space safeguards, quotas and session organization.
- ⬜ Checksummed/resumable remote downloads and interrupted-transfer recovery.
- ⬜ Durable provenance for focus/guiding/calibration corrections.

### Driver/platform hardening

- ⬜ Process-isolated native driver host and crash containment.
- ⬜ Stable public driver SDK, ABI/versioning policy and conformance suite.
- ⬜ Hardware qualification/certification workflow.

### Scheduler 1.0

- ⬜ Visibility/altitude/airmass/Moon/twilight constraints.
- ⬜ Resource-conflict/dependency handling.
- ⬜ Weather-aware suspension and multi-night projects.
- ⬜ Durable resume with guiding/dither/filter/meridian-flip integration.

### Preview/media evolution

- ⬜ Production RTP media track with codec negotiation.
- ⬜ H.264 hardware acceleration; optional H.265/AV1 where appropriate.
- ⬜ Adaptive bitrate/network telemetry while keeping RAW/FITS/SER science data upstream and lossless.

### Smart Telescope + mobile GUI

- ⬜ Smart Telescope UX: target browser, Observe workflow, setup/alignment assistants and automatic focus/center orchestration.
- 🟡 Separate Qt Quick/QML mobile/touch frontend for OAL 1.0 — v0.1 source scaffold now exists (Android Qt 6.10 + Sailfish Qt 5.6-compatible); SDK build/device HIL pending.
- 🟡 Android/tablet responsive layout — Connect/Dashboard/OALV Live View/SER/mount/focus vertical slice implemented; WebRTC, Sky Map, target selection and scheduler monitoring remain.
- ⬜ Night Vision / Strict Night equivalents in QML.
- ⬜ Hardware ownership remains in the OAL Node; the QML client uses the same API/events/WebRTC stack.

### Release engineering / ecosystem

- ⬜ Signed Windows releases, installer + portable ZIP and clean-machine CI.
- ⬜ Linux/Raspberry Pi packages and update/migration tooling.
- ⬜ Complete stable OpenAPI/protocol versioning, client examples/SDKs and third-party conformance.

### Canon EVF follow-up
- [x] Reproduce EOS 550D EVF start/stop compatibility problem.
- [x] Add TFT+PC output, startup-frame verification and interruptible Stop state machine.
- [x] Physical EOS 550D EVF/JPEG Live View and initial Start/Stop cycles confirmed.
- [x] Reproduce repeated-restart hang after successful cycles; add loader-bypass Stop + verified stale-state cleanup source hardening.
- [ ] Rebuild on Windows and verify 10x Start/Stop without touching camera controls.
- [ ] Run 20–30 min EVF, Stop, still capture, and USB reconnect regression.
