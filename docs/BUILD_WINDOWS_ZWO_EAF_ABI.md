# Windows ZWO EAF import-library ABI validation

## Problem

A real v0.2.10.61 Windows build on 2026-09-17 reached `oal_driver_zwo_eaf.dll` linking and failed with MSVC `LNK4272`: the staged `EAF_focuser.lib` reported machine type `x86` while the OpenAstroLink target was `x64`/AMD64. The paired runtime DLL could still be AMD64, so validating only the DLL architecture was insufficient.

The root cause was vendor-SDK staging that preferred paths containing `x64`, `win64`, `64`, **or `Release`** without inspecting the COFF machine of the `.lib` archive itself. `Release` describes configuration, not CPU architecture.

## Buildfix3 policy

For native Windows builds:

1. CMake inspects the selected ZWO EAF `.lib` using the active MSVC `link.exe /dump /headers` (or `dumpbin /headers`).
2. `AMD64`, `I386`, `ARM64`, and mixed archives are distinguished from the actual dump output.
3. A static archive or wrong-machine import library is rejected before the driver link step.
4. CMake searches the staged SDK, the configured ZWO EAF root, and standard local SDK roots such as `C:/SDK/ZWO/EAF` for a machine-correct DLL import library.
5. When possible, the replacement import library is paired with a same-machine `EAF_focuser.dll` / `EAFFocuser.dll` runtime.
6. `scripts/bootstrap_vendor_sdks.ps1` applies the same COFF-machine validation before staging ZWO ASI/EAF `.lib` files. Directory name `Release` is no longer treated as x64 evidence.

This is intentionally separate from PE validation of runtime DLLs: Windows `.lib` files are COFF archives and need archive/header inspection rather than PE-header parsing.

## Expected configure output after recovery

A machine-mismatch recovery should produce a message similar to:

```text
ZWO EAF: replaced I386 import library for AMD64 target with AMD64 DLL import library: C:/SDK/ZWO/EAF/lib/Windows/x64/Release/EAF_focuser.lib
```

A verified already-correct library should report:

```text
ZWO EAF: verified import-library machine AMD64: .../EAF_focuser.lib
```

If no matching import library exists, configure fails deliberately before link with an actionable error.

## User workflow

After applying buildfix3, no vcpkg or Qt bootstrap is required for the already configured workstation. Run:

```bat
cmake --preset my-windows-observatory
cmake --build --preset my-windows-observatory --parallel
```

If the local staged vendor SDK itself should be repaired for future trees, rerun:

```bat
scripts\bootstrap_native_dependencies.cmd
```

after applying buildfix3; the bootstrap will restage only machine-validated AMD64 import libraries.

## Qualification boundary

Static regression after buildfix3 is **90/90 PASS**, including `tools/windows_zwo_eaf_import_abi_check.py` (24 assertions). A fresh real Windows build is still required to promote v0.2.10.61 to build-qualified status.
