# HIL Night Vision — 2026-09-10

## Середовище

- OpenAstroSuite v0.2.10.59 Night Vision checkpoint.
- Windows desktop Qt Widgets GUI.
- Для показаного монохромного Live View використано simulated star camera.

## Підтверджено

- Night Vision і Strict Night Mode коректно перемикаються та відображаються.
- Strict Night Mode переводить custom-графіку/overlays, видимі в GUI, у red-only.
- Опціональна black→red палітра для монохромного Live View працює.
- Capture/solve image лишається у вихідній grayscale палітрі, тоді як Strict UI та histogram red-only. Це саме задумана display-only межа: нічний renderer не перефарбовує глобально image/science pixels.

## Ще треба перевірити

- Saved Strict переживає restart і фарбує startup/core chooser до його появи.
- True-colour UVC лишається кольоровим при ввімкненій black→red preview option.
- RAW/Bayer acceptance: Debayer OFF + black→red змінює лише display; Debayer ON вимикає transform.
- Де практично — byte/data-path перевірка, що FITS/RAW/SER та OALV/WebRTC payload не змінюються.

## Evidence

- `strict_night_live_black_red.png` — Strict UI + black→red mono Live View.
- `strict_night_capture_solve_grayscale.png` — Strict red-only UI/histogram, але capture/solve image лишається grayscale.
