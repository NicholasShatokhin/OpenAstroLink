# HIL OpenCV/UVC bright-region — 2026-09-21

## Результат

**PASS** для перевіреного шляху з вбудованою Windows webcam.

- Main Live View реально надходить з фізичної OpenCV/UVC camera.
- `Highlight brightest region` ставить finder marker на домінуючу стельову лампу.
- Координати цілі приблизно `x=232, y=24` у системі координат original preview frame, з осмисленим offset від центра.
- Історичний deterministic результат `(4,4)` після виправлення detector (`double bestMean=-1.0`) відсутній.
- Поточний source/static regression лишається **94/94 PASS**.

## Межа evidence

Цей evidence закриває post-fix visual HIL для bright-region і підтверджує basic Main Live View з вбудованої webcam. Він ще не закриває reconnect/hotplug, Dual Live на двох фізичних камерах, high-rate QHY throughput або WebRTC transport. Frozen direct-MC mount geometry v9 не змінювалась.

## Evidence

- `postfix_bright_region_pass.png` — наданий Windows runtime screenshot.
