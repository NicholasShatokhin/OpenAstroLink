#!/usr/bin/env python3
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parent.parent
checks = []

def require(path: str, needle: str, label: str) -> None:
    text = (ROOT / path).read_text(encoding='utf-8')
    ok = needle in text
    checks.append((label, ok))
    if not ok:
        print(f'FAIL {label}: {needle!r} not found in {path}')

def require_file(path: str, label: str) -> None:
    ok = (ROOT / path).is_file()
    checks.append((label, ok))
    if not ok:
        print(f'FAIL {label}: missing {path}')

for path, label in [
    ('scripts/build_windows.cmd', 'CMD Windows build wrapper'),
    ('scripts/qualify_windows_beta.cmd', 'CMD Windows qualification wrapper'),
    ('scripts/qualify_linux_beta.sh', 'Linux shell qualification wrapper'),
    ('scripts/qualify_beta.py', 'cross-platform qualification core'),
]:
    require_file(path, label)

require('scripts/build_windows.cmd', 'build_windows.ps1', 'CMD build delegates to canonical PowerShell build')
require('scripts/qualify_windows_beta.cmd', 'qualify_windows_beta.ps1', 'CMD qualification delegates to canonical PowerShell runner')
require('scripts/qualify_linux_beta.sh', 'python3 "$root/scripts/qualify_beta.py"', 'Linux shell invokes stdlib Python core')
require('scripts/qualify_beta.py', 'choices=["Registry", "QhyHighRate", "PreviewMatrix", "All"]', 'cross-platform mode parity')
require('scripts/qualify_beta.py', 'recordDropped', 'cross-platform zero-record-drop gate')
require('scripts/qualify_beta.py', 'struct.unpack("<I", raw)[0]', 'cross-platform SER header frame parser')
require('scripts/qualify_beta.py', '15.0, 30.0, 60.0, 0.0', 'cross-platform 15/30/60/MAX defaults')
require('scripts/qualify_beta.py', 'wrong ELF class', 'Linux loader failure gate')
require('scripts/qualify_beta.py', 'ERROR_BAD_EXE_FORMAT', 'Windows loader failure gate in cross-platform core')
require('docs/HIGH_RATE_STREAMING.md', '### Windows CMD', 'canonical docs CMD commands')
require('docs/HIGH_RATE_STREAMING.md', '### Linux shell', 'canonical docs Linux commands')
require('docs/uk/HIGH_RATE_STREAMING.md', '### Windows CMD', 'UA docs CMD commands')
require('docs/uk/HIGH_RATE_STREAMING.md', '### Linux shell', 'UA docs Linux commands')

failed = [label for label, ok in checks if not ok]
if failed:
    sys.exit(1)
print(f'QUALIFICATION_SHELL_PARITY_CHECK_PASS {len(checks)}/{len(checks)}')
