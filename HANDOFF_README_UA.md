> **Canon EOS 550D EVF repeated-restart HIL (2026-10-06; post-fix retest pending):** фізичний EVF/JPEG Live View підтверджено, перші цикли Start/Stop пройшли, але наступний restart завис: GUI отримував повторні HTTP timeout, а камера лишилась у Live View до power-cycle. Source analysis виявив, що `camera.liveStop` міг стояти за normal per-device loader lane, який утримував `camera.liveFrame`, а transient `DEVICE_BUSY`/`OBJECT_NOTREADY` під час EVF restore міг призвести до втрати збереженого pre-Live-View state. Source тепер дає Canon `camera.liveStop` lock-bypassing phase-1 path, викликає його одразу з operation cancellation, використовує timed camera operation mutex, робить retry+readback verification для `Evf_OutputDevice`/`Evf_Mode`, не забуває stale cleanup state при помилці, не дозволяє новий Live View до очищення попереднього state, а in-flight frame сам завершує cleanup після stop flag. Це поки **source-qualified only**; перед release потрібні 10 послідовних Start/Stop, потім 20–30 хв EVF + Stop + still capture + USB reconnect.

# OpenAstroLink v0.2.10.61-buildfix4 — handoff — 2026-09-21

Цей repository є authoritative точкою продовження. Це поточне дерево користувача з документацією, синхронізованою після успішної Windows збірки та runtime/UI скриншотів Adaptive Desktop.

Поточна qualification:
- fresh Windows x64 build: **PASS** (Qt 6.10, Visual Studio 2026/MSVC 19.51);
- static regression: **91/91 PASS**;
- Adaptive Desktop на наданому viewport класу 1920×1080: **UI HIL PASS**;
- Night Vision/Strict Night baseline: **HIL-positive**;
- Assisted Polar Alignment + Observable Sky: **built/static-qualified, real-sky HIL pending**;
- physical QHY/WebRTC/Dual-Live/AF/Scheduler workflow qualification: pending.

Спочатку читати `CURRENT_STATUS_UA.md`, `START_HERE_UA.md`, `docs/uk/CURRENT_CHECKLIST.md` і `docs/uk/NEW_CHAT_HANDOFF.md`. Evidence останнього GUI run лежить у `evidence/hil/adaptive_desktop_2026-09-21/`.

Mount geometry v9 frozen/HIL-qualified. Native drivers лишаються default; INDI — opt-in. Не відновлювати код зі старих фрагментів чату, якщо цей repository містить новіший файл.
