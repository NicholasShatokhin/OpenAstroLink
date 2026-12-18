#!/usr/bin/env python3
from pathlib import Path
import re, sys

root = Path(__file__).resolve().parents[1]
build = (root/'scripts'/'build_windows.ps1').read_text(encoding='utf-8', errors='replace')
check = (root/'scripts'/'check_build_environment.ps1').read_text(encoding='utf-8', errors='replace')

checks = {
    'explicit_msvc_linker_resolution': 'function Resolve-MsvcLinker' in build and "VCToolsInstallDir" in build and "link.exe" in build,
    'clears_ld': "@('LD','AR','RANLIB','NM','STRIP','OBJCOPY','OBJDUMP')" in build,
    'explicit_cmake_linker': '-DCMAKE_LINKER:FILEPATH=' in build,
    'repairs_bad_cache': 'Repair-ContaminatedCMakeCache' in build and 'CMAKE_LINKER' in build and 'Strawberry' in build,
    'prefers_vs_ninja': "Prefer Visual Studio's Ninja" in build and 'CommonExtensions\\Microsoft\\CMake\\Ninja' in build,
    'environment_check_accepts_expected_linker': 'ExpectedMsvcLinker' in check,
    'environment_check_detects_non_msvc': 'Non-MSVC linker selected' in check,
    'environment_check_warns_ld': "GetEnvironmentVariable('LD'" in check,
    'no_old_any_ninja_early_return': 'if (Get-Command ninja.exe -ErrorAction SilentlyContinue) { return }\n    $candidates' not in build,
}
failed=[k for k,v in checks.items() if not v]
for k,v in checks.items():
    print(('PASS' if v else 'FAIL')+': '+k)
if failed:
    print('FAILED:', ', '.join(failed))
    sys.exit(1)
print(f'windows_msvc_linker_hardening_check: {len(checks)}/{len(checks)} PASS')
