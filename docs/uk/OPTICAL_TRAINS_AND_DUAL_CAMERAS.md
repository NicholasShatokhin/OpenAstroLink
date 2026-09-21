# Оптичні тракти та одночасна робота двох камер

> Поточний synchronized snapshot: **v0.2.10.61-buildfix4 (2026-09-21)**. Fresh Windows x64 build і базовий Adaptive Desktop UI HIL позитивні; physical-device/restricted-sky workflow HIL лишається pending там, де це зазначено. Див. `STATUS.md`, `CURRENT_CHECKLIST.md` та `RELEASE_0.2.10.61.md`.



> **Поточний development checkpoint:** v0.2.10.61-buildfix4. Optical-train і dual-camera semantics лишаються частиною supervised Beta foundation.

Версія: 0.2.10

## Чому параметри телескопа зберігає core

Фокусна, апертура та sampling камери впливають на FOV hints для solver, перевірку plate scale, масштаб guiding, autofocus diagnostics та майбутні scheduler/safety checks. Тому вони зберігаються в node-side `TelescopeProfile`, а не лише в GUI.

## Головний оптичний тракт

Зберігаються тип оптики, апертура/діаметр головного дзеркала, центральне екранування за потреби, ефективна фокусна після reducer/Barlow, pixel size та розміри сенсора main camera.

```text
f-ratio = focalLengthMm / apertureMm
plate scale = 206.265 × pixelSizeUm / focalLengthMm  [arcsec/pixel]
```

## Гідуючий тракт

Окремо зберігаються назва guide scope, його апертура, фокусна та параметри guide camera. Для OAG ефективна guide focal length зазвичай відповідає головному оптичному шляху.

## Main + guide

Одночасно можна підключити дві камери. Registry розрізняє `role:"main"` і `role:"guide"`. Основна камера має resource `camera`, гідуюча — `camera.guide`, тому їхні exposure можуть виконуватись паралельно, якщо high-level workflow не блокує обидва ресурси.

Guide camera підключається через `POST /api/v1/devices/connect` із `"role":"guide"`, а guide exposure — через `POST /api/v1/cameras/guide/capture`.

## Поточна зрілість guiding

Dual-camera ownership і capture реалізовані. Повний production guider ще потребує calibration, star selection/centroid, subframes, dither, backlash compensation та star-loss recovery.
