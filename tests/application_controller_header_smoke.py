#!/usr/bin/env python3
from pathlib import Path

root = Path(__file__).resolve().parents[1]
header = (root / 'src/core/application_controller.h').read_text(encoding='utf-8')
frames = (root / 'src/core/equatorial_frames.h').read_text(encoding='utf-8')

assert 'struct HorizontalCoord' in frames, 'HorizontalCoord declaration moved or missing'
assert '#include "core/equatorial_frames.h"' in header, (
    'application_controller.h stores std::optional<HorizontalCoord> and must include '
    'the header that defines HorizontalCoord; relying on application_controller.cpp include order breaks MOC/MSVC'
)
include_pos = header.index('#include "core/equatorial_frames.h"')
use_pos = header.index('std::optional<HorizontalCoord>')
assert include_pos < use_pos
print('application_controller_header_smoke: PASS')
