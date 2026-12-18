# Візуальне спостереження, поточне небо, Image Lock та автофокус по Місяцю

**Source checkpoint:** 2026-09-26, v0.2.10.61-buildfix4 post-HIL hardening.  
**Qualification:** source/static PASS; fresh Windows build і physical HIL pending.

## Повноекранне візуальне спостереження

OpenAstroSuite тепер має F11 **Projector** mode у Live / Finder. Вибраний дисплей заповнюється latest main-camera preview з optional compact HUD. Режим призначений для outreach/visual observation — наприклад, щоб показувати Місяць на проекторі без engineering controls.

GUI presenter працює latest-only: новий high-rate preview замінює pending frame замість накопичення кадрів у Qt event queue. Main Live View малюється лише через dedicated `videoFrameCaptured`; science/still frames зберігають звичайний `frameCaptured`. Панель Live / Finder окремо показує capture FPS, encoded-preview FPS, GUI-present FPS, record FPS, preview drops і transport, щоб відрізняти bottleneck камери, transport та display.

## Поточне небо

Sky Map тепер явно залежить від часу й місця. Вона перераховує видимий горизонт для configured observing site/current UTC і додає offline low-precision ephemerides для Sun, Moon, Mercury, Venus, Mars, Jupiter, Saturn, Uranus і Neptune до наявного star/DSO catalogue. Інтернет не потрібен.

Moon GOTO з OAL Sky Map автоматично вмикає **Lunar** tracking. Legacy telescope protocol Stellarium не передає identity/rate об'єкта, тому якщо tracking був OFF, OAL вмикає Sidereal; для Місяця оператор має явно вибрати Lunar або запускати Moon GOTO з OAL Sky Map. One-click Sun GOTO лишається заблокованим поза dedicated solar-safety workflow.

## Image Lock

Image Lock — visual drift-correction loop для яскравої цілі. Він навмисно калібрує image-to-mount response і не припускає rotation камери чи signs mount axes:

1. Запустити Main Live View на стабільній цілі.
2. На stable wired/native OAL mount натиснути **Calibrate image→mount directions**.
3. OAL робить bounded positive/negative nudges по осях і вимірює image `dx/dy`.
4. Отримана 2×2 response matrix інвертується для перетворення наступного image drift у короткі corrective nudges.
5. Auto-correct утримує ціль у межах заданого pixel threshold.

Timed nudge належить node/core: start request містить duration, а STOP планує core. Тобто transient GUI disconnect не має навмисно залишати нескінченний corrective motion. `synscan-wifi` і `synscan-app` заблоковані для automatic Image Lock, доки network STOP path не пройде окрему physical safety qualification. Frozen direct-MC geometry v9 Image Lock не змінює.

## Moon / planet autofocus

Planet autofocus більше не трактує Місяць як star field. Dedicated metric:

- робить auto-meter exposure до sweep, а під час sweep тримає exposure сталим;
- знаходить dominant Moon/planet ROI без per-frame min/max normalization;
- оцінює limb gradient + surface/crater texture;
- відхиляє надто темні/кліпнуті кадри;
- використовує coarse → fine → micro-refinement → final verification.

Bahtinov лишається окремим mode. Якщо physical HIL покаже systematic offset, наступним кроком буде dedicated diffraction-spike offset solver замість generic Bahtinov sharpness score.

## Видимість SER

Коли SER увімкнено, Live / Finder показує **ARMED / writing on node**. Після Stop GUI показує точний final `.ser` path, повернений node, і активує **Open SER folder** для локального path. Raw SER path і далі upstream від droppable preview work.

## Необхідний HIL

Перед promotion потрібні fresh Windows/MSVC build і перевірки: F11/projector на другому дисплеї; QHY capture/encoded/display FPS при camera-max capture + Preview 60; SER 5–10 хв із zero record drops та точною рівністю header/sidecar frame count; repeatability Moon/planet AF з обох боків фокуса; current Moon position проти Stellarium; Moon GOTO + Lunar tracking; Image Lock calibration/recovery через stable wired/native OAL mount. Wi-Fi Image Lock лишається out of scope до STOP HIL.

## Орієнтація Sky Map

За замовчуванням all-sky horizon projection використовує observer-looking-up convention як у Stellarium: північ угорі, південь унизу, схід ліворуч, захід праворуч. Persistent GUI toggle дозволяє повернути terrestrial-map orientation (схід праворуч / захід ліворуч). Projection та inverse click-to-sky conversion перемикаються разом, тому GOTO координати не змінюються.
