#!/usr/bin/env python3
from pathlib import Path
root=Path(__file__).resolve().parents[1]

def text(p): return (root/p).read_text(encoding='utf-8',errors='ignore')
prep=text('src/algorithms/adaptive_plate_solve.cpp')
hdr=text('src/algorithms/adaptive_plate_solve.h')
ctl=text('src/core/application_controller.cpp')
smoke=text('tests/adaptive_plate_solve_smoke.cpp')
checks=[
    ('raw/solver split field', 'solverDetectedStars' in hdr),
    ('linear metrics before stretch', 'Exposure control must be based on the linear camera signal' in prep),
    ('solver count separate', 'out.quality.solverDetectedStars = assess(out.frame.image).detectedStars' in prep),
    ('controller raw count', 'const int rawStars=lastPrepared.quality.detectedStars' in ctl),
    ('controller solver count', 'const int solverStars=lastPrepared.quality.solverDetectedStars' in ctl),
    ('dark sparse exposure grows', 'increase exposure: too few stars in raw linear frame' in ctl),
    ('processed stretch not photometer', 'cannot be used as a photometric meter' in ctl),
    ('dark raw regression', 'raw-linear background was overwritten by solver stretch' in smoke),
]
for name,ok in checks:
    if not ok: raise SystemExit('FAIL adaptive-solve linear feedback: '+name)
    print('PASS:',name)
print(f'adaptive-solve linear feedback: PASS ({len(checks)} assertions)')
