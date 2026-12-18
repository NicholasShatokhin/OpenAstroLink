# HIL адаптивного desktop GUI у Windows — 2026-09-21

**Checkpoint:** OpenAstroLink v0.2.10.61-buildfix4  
**Платформа:** Windows x64, Qt 6.10, Visual Studio 2026/MSVC 19.51  
**Результат:** PASS для поточного desktop viewport; широка матриця роздільних здатностей/DPI ще pending.

Користувач підтвердив, що збірка тепер завершується, і надав десять runtime-скриншотів перебудованого OpenAstroSuite. Скриншоти мають ширину 1919 px і висоту приблизно 1030 px (клас 1920×1080; Windows scaling не зафіксований).

Підтверджено:

- adaptive shell `Navigation | Workspace | Context` реально запускається;
- доступні основні context-и: Devices, Live/Finder, Capture/Solve, Mount & Guide, Focus, Alignment, Scheduler, Operations, OAL Server і Profile;
- центральний Imaging/Sky Map workspace лишається придатним до роботи разом із Context;
- довгі Context-панелі мають власний вертикальний scroll і не роздувають головне вікно за межі екрана;
- Assisted Polar controls присутні в Alignment context;
- Scheduler, Mount, Profile та camera pages доступні в новій оболонці;
- Strict Night/red presentation сумісний з adaptive layout.

Ці дані переводять v0.2.10.61-buildfix4 зі source/static-only у **fresh-Windows-build-qualified і current-display UI-HIL-positive**. Водночас ще не закриті повна матриця 1366×768 / 1600×900 / 1920×1080 / 2560×1440 при 100/125/150% scaling, persistence layout, Workspace-only та physical-device HIL.

## Файли

- `devices.png` — Devices context.
- `live_finder.png` — Camera Live / Finder context.
- `capture_solve.png` — Camera Capture / Solve context.
- `mount_guide.png` — Mount & Guide context.
- `focus.png` — Focus context.
- `alignment.png` — Alignment context with Automatic/Manual/Assisted Polar controls.
- `scheduler.png` — Scheduler context.
- `operations.png` — Operations context.
- `oal_server.png` — OAL Server context.
- `profile_skymap.png` — Profile context with Sky Map workspace.
