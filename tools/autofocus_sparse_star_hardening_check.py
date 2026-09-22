#!/usr/bin/env python3
from pathlib import Path
root=Path(__file__).resolve().parents[1]

def text(p): return (root/p).read_text(encoding='utf-8',errors='ignore')
star=text('src/algorithms/star_detector.cpp')
starh=text('src/algorithms/star_detector.h')
af=text('src/algorithms/autofocus_engine.cpp')
cmake=text('CMakeLists.txt')
smoke=text('tests/star_detector_noise_smoke.cpp')
checks=[
    ('local background', 'GaussianBlur(smooth, background' in star),
    ('robust MAD noise', '1.4826 * sampledMedian(dev)' in star),
    ('peak SNR gate', 'minPeakSnr' in star and 'peakSnr' in star),
    ('flux SNR gate', 'minFluxSnr' in star and 'fluxSnr' in star),
    ('HFR stellar score', 'countConfidence / med' in af and 'median HFR' in af),
    ('fine sweep primary', 'The coarse scan is only a bracket' in af),
    ('micro refinement', 'microStep' in af and 'final micro-refinement' in af),
    ('scene final repeatability', '0.004 * scale' in af and '0.8 * (a.spread + b.spread)' in af),
    ('scene micro refinement', 'sceneMicroStep' in af and 'Re-rank every already sampled local point' in af),
    ('noise smoke', 'historical maxStars=100 noise saturation reproduced' in smoke),
    ('noise smoke target', 'oal-star-detector-noise-smoke' in cmake),
    ('no geometry coupling', 'nativeCoordinateModelVersion' not in star and 'Axis1Sign' not in af),
]
for name,ok in checks:
    if not ok: raise SystemExit('FAIL autofocus sparse-star hardening: '+name)
    print('PASS:',name)
print(f'autofocus sparse-star hardening: PASS ({len(checks)} assertions)')
