> **2026-09-22 night-workflow HIL regression + source hardening (post-buildfix4, rebuild pending):** physical QHY5III462C basic capture/FITS/native Live View мають позитивний HIL, але відтворено три release-critical defects. Star/Scene/Bahtinov AF доходив до near-focus, але міг зупинитися раніше найкращої точки; на sparse high-gain field star telemetry майже всюди впиралася в detector cap `stars=100`. Star detector тепер використовує local background/MAD/SNR/HFR, stellar AF — median HFR, generic AF отримав final micro-refinement/verification, а Scene AF — менш надмірно консервативний final selection. Direct SynScan/EQDrive Wi-Fi manual motion отримав **safety FAIL** при деградації UDP: STOP не підтвердився, одна вісь продовжила рух до reboot mount. Source тепер серіалізує UDP transactions, відкидає stale replies після timeout, жорстко обмежує latency manual/status і багаторазово шле out-of-band instant STOP **обом осям до будь-якого ACK/status wait**; synchronous full-state poll прибрано з press/release hot path. Plate solve на sparse field коректно мав лише 0–3 usable matches, але adaptive exposure міряв уже robust-stretched solver image і хибно зменшував темну експозицію `1.5 -> 0.975 -> 0.63375 s`; feedback переведено на raw-linear statistics, processed-frame stars рахуються окремо. Попередній baseline static qualification — **94/94 PASS**; targeted guards для цих змін, direct-MC v9/parity, QHY Live та high-rate/Dual-Live проходять. Fresh Windows compile і post-fix physical HIL ще обов'язкові. **Geometry v9, `Axis1Sign=+1`, `Axis2Sign=-1`, Home/Park і serial/Wi-Fi polarity parity не змінювались.**

> **Post-buildfix4 bright-region hotfix / UVC HIL evidence (2026-09-21):** наданий Windows runtime evidence підтверджує integrated OpenCV/UVC Main Live View. Finder overlay найяскравішої області повертав центр першого tile (`x=4,y=4`), бо `best` помилково був unsigned і ініціалізувався `-1`. Detector тепер окремий і тестований, використовує `double bestMean=-1.0`, повертає координати після downscale в original frame та відхиляє flat frames. Поточний source/static regression — **94/94 PASS**; post-fix Windows visual HIL тепер **PASS**, marker стоїть на домінуючій лампі (`x≈232,y≈24`).

> **Post-buildfix4 OpenCV/UVC failed-connect hardening delta (2026-09-21):** desktop більше не скидає backend combo назад на раніше активну `simulated` camera, якщо OpenCV connect не пройшов. Вибрані користувачем backend/endpoint залишаються видимими та pending до успіху/Disconnect, status пояснює, що вибрана конфігурація не застосована, core/UI логують реальну помилку, а Windows first-frame probe дає MSMF/DirectShow/auto до 1.8 с warm-up кожному. Static regression на тому checkpoint — **93/93 PASS**; basic Windows Main Live View з вбудованої webcam тепер фізично підтверджений, але failed-connect/reconnect/hotplug edge cases ще pending.

> **Post-buildfix4 OpenCV/UVC hardening delta (2026-09-21):** Windows UVC connect тепер перевіряє реальну видачу кадру й має fallback MSMF -> DirectShow -> auto; повторні camera connect idempotent, role replacement логується, некоректні OpenCV indices відхиляються, один UVC index не може бути одночасно Main і Guide. Repository static matrix — **93/93 PASS**. На тому етапі це було source-only; наступний Windows run уже підтвердив Main Live View з вбудованої webcam та виправлений bright-region marker, а reconnect/hotplug coverage ще pending.

> **Post-buildfix4 qualification-tooling delta (2026-09-21):** Beta qualification тепер має entry points для PowerShell, Windows CMD і native Linux shell (`qualify_windows_beta.ps1`, `.cmd`, `qualify_linux_beta.sh` з `qualify_beta.py`), а `cancelled` Live View зберігає фінальні counters/paths, щоб QHY/SER HIL точно звіряв telemetry, SER header і sidecar. Targeted high-rate regression — 43/43 PASS, repository-root static matrix тепер 93/93 PASS після додавання shell-parity guard; перед зміною HIL status все ще потрібні fresh platform builds і physical runs.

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
- Buildfix4-qualified source мав **91/91 PASS**. Post-buildfix4 shell parity додав один guard, а OpenCV/UVC role hardening — ще один, тому поточна source/static matrix — **93/93 PASS**; ці source-only delta не заявляють нового physical HIL.
