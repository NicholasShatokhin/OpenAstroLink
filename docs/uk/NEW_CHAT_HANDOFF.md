> **2026-09-22 night-workflow HIL regression + source hardening (post-buildfix4, rebuild pending):** physical QHY5III462C basic capture/FITS/native Live View мають позитивний HIL, але відтворено три release-critical defects. Star/Scene/Bahtinov AF доходив до near-focus, але міг зупинитися раніше найкращої точки; на sparse high-gain field star telemetry майже всюди впиралася в detector cap `stars=100`. Star detector тепер використовує local background/MAD/SNR/HFR, stellar AF — median HFR, generic AF отримав final micro-refinement/verification, а Scene AF — менш надмірно консервативний final selection. Direct SynScan/EQDrive Wi-Fi manual motion отримав **safety FAIL** при деградації UDP: STOP не підтвердився, одна вісь продовжила рух до reboot mount. Source тепер серіалізує UDP transactions, відкидає stale replies після timeout, жорстко обмежує latency manual/status і багаторазово шле out-of-band instant STOP **обом осям до будь-якого ACK/status wait**; synchronous full-state poll прибрано з press/release hot path. Plate solve на sparse field коректно мав лише 0–3 usable matches, але adaptive exposure міряв уже robust-stretched solver image і хибно зменшував темну експозицію `1.5 -> 0.975 -> 0.63375 s`; feedback переведено на raw-linear statistics, processed-frame stars рахуються окремо. Попередній baseline static qualification — **94/94 PASS**; targeted guards для цих змін, direct-MC v9/parity, QHY Live та high-rate/Dual-Live проходять. Fresh Windows compile і post-fix physical HIL ще обов'язкові. **Geometry v9, `Axis1Sign=+1`, `Axis2Sign=-1`, Home/Park і serial/Wi-Fi polarity parity не змінювались.**

> **Latest source delta (2026-09-21):** integrated OpenCV/UVC Main Live View HIL-positive; deterministic brightest-region bug `(4,4)` виправлено в source. Поточна static matrix **94/94 PASS**; post-fix Windows visual HIL **PASS**, marker найяскравішої області стоїть на домінуючій лампі (`x≈232,y≈24`).

# OpenAstroLink / OpenAstroSuite — handoff у новий чат

**Authoritative snapshot:** v0.2.10.61-buildfix4, 2026-09-21.  
**Qualification:** fresh Windows x64 build PASS; Adaptive Desktop baseline UI HIL PASS; current source static 94/94 PASS.

Повний оперативний prompt лежить у root `NEW_CHAT_PROMPT_UA.md`. Поточні факти:

- Post-buildfix4 source надає відтворювані Beta gates 1–4 через PowerShell, Windows CMD і Linux shell (`qualify_windows_beta.ps1`, `.cmd`, `qualify_linux_beta.sh` / `qualify_beta.py`) та фінальну telemetry штатно скасованого Live View; current static matrix — 94/94 PASS; саме qualification tooling лишається source/static-only.
- Adaptive Desktop `Navigation | Workspace | Context` реально запускається і вміщується у наданий viewport класу 1920×1080; довгі Context pages мають внутрішній scroll.
- v0.2.10.60 Assisted Polar Alignment та Observable Sky входять у current successful Windows build, але real-sky/mount HIL ще pending.
- Night Vision/Strict Night baseline HIL-positive.
- WebRTC/high-rate/Dual-Live implementation/build-qualified, physical HIL pending.
- Mount geometry v9 (`Axis1Sign=+1`, `Axis2Sign=-1`) frozen/HIL-qualified.

## Обов'язковий порядок читання

1. `CURRENT_STATUS_UA.md`
2. `START_HERE_UA.md`
3. `docs/uk/CURRENT_CHECKLIST.md`
4. `docs/uk/RELEASE_0.2.10.61.md`
5. `docs/uk/ADAPTIVE_DESKTOP_LAYOUT.md`
6. `docs/uk/ASSISTED_POLAR_ALIGNMENT.md`
7. `docs/uk/OBSERVABLE_SKY_REGION.md`
8. `docs/uk/MOUNT_GEOMETRY.md`
9. `docs/uk/HIGH_RATE_STREAMING.md`
10. `docs/uk/WEBRTC_STREAMING.md`
11. `docs/uk/VALIDATION.md`
12. `docs/uk/ROADMAP_P0_P1_IMPLEMENTATION.md`
13. `PROJECT_MANIFEST_UA.md`

## Не відкривати вирішене заново

Не змінювати mount geometry v9, signs, Home/Park semantics або serial/Wi-Fi parity без нових суперечливих HIL-доказів. Observable Sky — visibility/scheduler constraint, не mechanical safety. Manual joystick не повинен блокуватися visibility region.

## Поточний Beta path

Canon/ZWO EAF runtime registry → QHY high-rate/zero-drop SER → WebRTC + Dual Live → Wi-Fi manual slew → Scene AF + still auto-exposure → Scheduler/ASTAP → Planetary → Mosaic → Polar/Assisted Polar/Observable Sky → hotplug → portable Windows package → full supervised night.
