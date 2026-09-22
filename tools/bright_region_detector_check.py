#!/usr/bin/env python3
from pathlib import Path

root = Path(__file__).resolve().parents[1]
checks = {
    'src/algorithms/bright_region_detector.cpp': [
        'double bestMean = -1.0;',
        'out.contrast = bestMean - out.globalMean;',
        'if (out.contrast < 2.0) return out;',
        'out.centerPx = QPointF(',
    ],
    'src/gui/main_window.cpp': [
        '#include "algorithms/bright_region_detector.h"',
        'const BrightRegionResult brightResult=detectBrightRegion(image);',
    ],
    'tests/bright_region_smoke.cpp': [
        'x=4,y=4 unsigned-best bug',
        'BRIGHT_REGION_SMOKE_PASS',
    ],
    'CMakeLists.txt': [
        'src/algorithms/bright_region_detector.cpp',
        'oal-bright-region-smoke',
    ],
}

n = 0
for rel, needles in checks.items():
    text = (root / rel).read_text(encoding='utf-8')
    for needle in needles:
        if needle not in text:
            raise SystemExit(f'FAIL: {rel}: missing {needle}')
        print(f'PASS: {rel}: {needle}')
        n += 1
print(f'BRIGHT_REGION_DETECTOR_CHECK_PASS {n}/{n}')
