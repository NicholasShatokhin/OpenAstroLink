# Windows OpenCV/UVC Main Live View + regression bright-region — 2026-09-21

## Що підтверджує наданий runtime screenshot

- Вбудована Windows-камера підключена через compatibility backend `opencv` як Main camera.
- Main Live View реально показує зображення кімнати в OpenAstroSuite.
- Попереднє видиме «скидання» backend combo було операційним: стара simulated camera не була відключена перед вибором OpenCV.
- Отже базові OpenCV/UVC Main-camera connect + Live View на цьому host — **HIL-positive**.

## Дефект, який проявився в тому самому run

`Highlight brightest region` показував приблизно `x=4, y=4`, хоча домінуюча яскрава лампа знаходиться далеко від верхнього лівого кута. У detector running maximum був оголошений разом із беззнаковим counter:

```cpp
quint64 count=0,best=-1;
```

Через це `best=-1` перетворювався на `UINT64_MAX`; жоден tile mean не міг його перевищити, тому лишалися default-координати першого блока. Для 320x240/bin2 центр першого 8x8 блока — рівно `(4,4)`.

## Source fix

- Bright-region detector винесений у `src/algorithms/bright_region_detector.{h,cpp}`.
- Tile maximum тепер `double bestMean=-1.0`.
- Після bounded internal downscale координати повертаються у pixel frame оригінального кадру.
- Майже рівномірний кадр відхиляється замість вигаданого target.
- `tests/bright_region_smoke.cpp` явно перевіряє, що історичний результат `(4,4)` не повертається, і тестує mapping координат великого кадру.
- `tools/bright_region_detector_check.py` додає static regression guard.

Поточна source/static matrix після fix: **94/94 PASS**. Fresh Windows rebuild і post-fix visual HIL marker/coordinates ще потрібні перед HIL-qualified статусом самого detector fix.
