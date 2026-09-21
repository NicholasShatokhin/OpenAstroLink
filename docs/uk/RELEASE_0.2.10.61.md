> **Post-buildfix4 qualification-tooling delta (2026-09-21):** додано `scripts/qualify_windows_beta.ps1` і збереження фінальних counters/paths у `cancelled` Live View operation results, щоб QHY/SER HIL точно звіряв telemetry, SER header і sidecar. Targeted high-rate regression — 43/43 PASS, а corrected repository-root static matrix — 91/91 PASS; перед зміною HIL status все ще потрібні fresh Windows rebuild і physical run.

> **v0.2.10.61-buildfix4 qualification update (2026-09-21):** fresh Windows x64 build успішний на Qt 6.10 + Visual Studio 2026/MSVC 19.51, а перебудований Adaptive Desktop GUI реально запускається. Надані runtime-скриншоти класу 1920×1080 підтверджують основні Navigation/Context workflows і внутрішній scroll довгих панелей. Build gate закритий; широка resolution/DPI/persistence matrix та physical-device HIL ще pending. Static regression: **91/91 PASS**.

> **v0.2.10.61-buildfix4 (2026-09-18):** Windows link на 85/95 виявив відсутнє визначення `ApplicationController::setObservationPlan()`. Реалізацію відновлено разом із persistence/resume semantics; static regression 91/91 PASS. Наступний v0.2.10.61-buildfix4 fresh Windows build успішний 2026-09-21.

# OpenAstroLink v0.2.10.61 — Adaptive Desktop Layout source checkpoint

v0.2.10.61 перебудовує desktop-клієнт Qt Widgets так, щоб OpenAstroSuite більше не виходив за межі практичних ноутбучних екранів зі зростанням кількості observatory workflow.

## Додано

- Трьохпанельну оболонку: Navigation | Main workspace | Context inspector.
- Окрему workspace toolbar для Imaging, Dual Live і Sky Map.
- Scrollable Context pages для всіх довгих expert workflow.
- Navigation та Context, які можна сховати.
- Dockable/hideable Log / diagnostics.
- Compact layout без зменшення шрифту.
- Workspace-only (`Ctrl+Shift+Space`).
- Persistence geometry, splitter, dock, panel visibility, current workflow та layout mode.
- Невеликі адаптивні minimum sizes preview замість старих 420×300 / 360×300.

## Збережено

- Night Vision / Strict Night Mode і black→red mono/raw preview.
- Assisted Polar Alignment та Observable Sky Region із v0.2.10.60.
- WebRTC/OALV high-rate preview, Dual Live та незалежний raw SER path.
- Native-driver architecture і Scheduler/capture semantics.
- Frozen direct-MC mount geometry v9.

## Межа кваліфікації

Це source/static checkpoint до fresh Windows build та multi-resolution UI HIL. Див. `ADAPTIVE_DESKTOP_LAYOUT.md` і `VALIDATION.md`.


## Buildfix: стійкий пошук Qt у Windows

Зафіксовано конфігурацію Windows/Qt Creator, яка передавала порожній `CMAKE_PREFIX_PATH`, тоді як raw preset міг зберігати застарілий жорстко заданий Qt prefix. Native configure тепер імпортує `OAS_QT_ROOT` із dependency record OpenAstroLink, перевіряє окремий Qt record, сканує всі desktop kits `msvc*_64`, валідує потрібні модулі Qt і явно задає `Qt6_DIR`. `build_windows.ps1` також передає `OAS_QT_ROOT`. Це лише build-system fix; Adaptive Desktop та runtime логіка mount/camera не змінювалися.


## Buildfix2 / Buildfix3 — Windows qualification hardening

- `application_controller.h` тепер self-contained і прямо включає defining header для `HorizontalCoord`.
- ZWO EAF `.lib` тепер перевіряється за фактичним COFF machine type, а не за назвою каталогу.
- Wrong-architecture/stale staged `EAF_focuser.lib` автоматично замінюється на verified AMD64 DLL import library, якщо вона доступна.
- `bootstrap_vendor_sdks.ps1` використовує MSVC `dumpbin`/`link /dump /headers`, stage-ить лише AMD64 import libraries і більше не трактує `Release` як ознаку x64.
- Поточна static regression matrix: **91/91 PASS**; наступний v0.2.10.61-buildfix4 Windows build і baseline current-display UI HIL успішні 2026-09-21.
