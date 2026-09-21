#!/usr/bin/env python3
from pathlib import Path
import re

root = Path(__file__).resolve().parents[1]
cm = (root / 'CMakeLists.txt').read_text(encoding='utf-8')
ps = (root / 'scripts' / 'bootstrap_vendor_sdks.ps1').read_text(encoding='utf-8')
checks = 0

def need(text, token, label):
    global checks
    checks += 1
    if token not in text:
        raise SystemExit(f'FAIL {label}: missing {token}')

# Configure-time defense: inspect the actual COFF archive, not its path name.
need(cm, 'function(oal_windows_coff_library_machine', 'CMake')
need(cm, 'COMMAND "${_oal_dump_tool}" ${_oal_dump_args}', 'CMake')
need(cm, '/dump /headers "${lib_path}"', 'CMake')
need(cm, 'set(_oal_has_amd64 FALSE)', 'CMake')
need(cm, 'set(_oal_has_i386 FALSE)', 'CMake')
need(cm, 'set(_oal_lib_machine "MIXED")', 'CMake')
need(cm, 'oal_windows_coff_library_machine("${ZWO_EAF_LIBRARY}"', 'CMake')
need(cm, 'NOT "${_oas_zwo_eaf_lib_machine}" STREQUAL "${_oas_zwo_eaf_expected_machine}"', 'CMake')
need(cm, 'C:/SDK/ZWO/EAF', 'CMake')
need(cm, 'file(GLOB_RECURSE _oas_zwo_eaf_root_candidates CONFIGURE_DEPENDS', 'CMake')
need(cm, 'oal_windows_coff_library_machine("${_oas_zwo_eaf_candidate}"', 'CMake')
need(cm, 'oal_windows_pe_machine("${_oas_zwo_eaf_candidate_dir}/${_oas_zwo_eaf_runtime_name}"', 'CMake')
need(cm, 'ZWO EAF: replaced ${_oas_zwo_eaf_recovery_reason} with ${_oas_zwo_eaf_expected_machine} DLL import library', 'CMake')

# Bootstrap defense: use VS dump tools and only stage AMD64 import libraries.
need(ps, 'function Find-MsvcCoffDumpTool', 'bootstrap')
need(ps, "@('dumpbin.exe','link.exe')", 'bootstrap')
need(ps, 'Microsoft Visual Studio\\Installer\\vswhere.exe', 'bootstrap')
need(ps, 'function Get-CoffLibraryMachine', 'bootstrap')
need(ps, '& $tool /dump /headers $Path', 'bootstrap')
need(ps, "return 'AMD64'", 'bootstrap')
need(ps, "return 'I386'", 'bootstrap')
need(ps, "$amd64Libs = @($machineLibs | Where-Object { $_.Machine -eq 'AMD64' }", 'bootstrap')
need(ps, 'no AMD64 import library passed COFF machine validation', 'bootstrap')

# Regression for the exact bug: Release must not be accepted as architecture evidence for .lib selection.
lib_select = re.search(r"\$l = \$amd64Libs \| Where-Object \{ \$_\.FullName -match '([^']+)' \}", ps)
checks += 1
if not lib_select:
    raise SystemExit('FAIL bootstrap: AMD64 library selection expression not found')
if 'Release' in lib_select.group(1):
    raise SystemExit('FAIL bootstrap: Release is still treated as .lib architecture evidence')

# Runtime DLL selection may use directory names only after PE-machine filtering.
need(ps, '$amd64Dlls = @($dlls | Where-Object { (Get-PeMachine $_.FullName) -eq \'AMD64\' })', 'bootstrap')

print(f'WINDOWS_ZWO_EAF_IMPORT_ABI_CHECK_PASS ({checks} assertions)')
