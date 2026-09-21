# Windows: перевірка ABI import library ZWO EAF

## Проблема

Реальний Windows build v0.2.10.61 від 2026-09-17 дійшов до link `oal_driver_zwo_eaf.dll` і впав із MSVC `LNK4272`: staged `EAF_focuser.lib` мав machine type `x86`, тоді як OpenAstroLink збирався для `x64`/AMD64. При цьому парна runtime DLL могла бути AMD64, тому перевірки лише архітектури DLL було недостатньо.

Причина — staging vendor SDK віддавав перевагу шляхам із `x64`, `win64`, `64` **або `Release`**, не перевіряючи COFF machine самої `.lib`. `Release` описує конфігурацію збірки, а не архітектуру CPU.

## Політика buildfix3

Для native Windows build:

1. CMake перевіряє обрану ZWO EAF `.lib` через активний MSVC `link.exe /dump /headers` (або `dumpbin /headers`).
2. За реальним dump розрізняються `AMD64`, `I386`, `ARM64` та mixed archives.
3. Static archive або import library неправильної архітектури відкидається до етапу link драйвера.
4. CMake шукає machine-correct DLL import library у staged SDK, configured ZWO EAF root і стандартних локальних SDK roots, зокрема `C:/SDK/ZWO/EAF`.
5. Де можливо, replacement import library спарюється з runtime `EAF_focuser.dll` / `EAFFocuser.dll` тієї самої архітектури.
6. `scripts/bootstrap_vendor_sdks.ps1` застосовує ту саму COFF-machine validation перед staging ZWO ASI/EAF `.lib`. Назва каталогу `Release` більше не вважається доказом x64.

Ця перевірка навмисно окрема від PE validation runtime DLL: Windows `.lib` — це COFF archive, а не PE image.

## Очікуваний configure output

При автоматичному recovery очікується повідомлення на кшталт:

```text
ZWO EAF: replaced I386 import library for AMD64 target with AMD64 DLL import library: C:/SDK/ZWO/EAF/lib/Windows/x64/Release/EAF_focuser.lib
```

Якщо library уже правильна:

```text
ZWO EAF: verified import-library machine AMD64: .../EAF_focuser.lib
```

Якщо відповідної AMD64 import library немає, configure навмисно завершується зрозумілою помилкою до linker stage.

## Що запускати користувачу

Після накладання buildfix3 повторний Qt/vcpkg bootstrap для вже налаштованої машини не потрібен:

```bat
cmake --preset my-windows-observatory
cmake --build --preset my-windows-observatory --parallel
```

Щоб також фізично перевідновити staged vendor SDK для майбутніх дерев, після buildfix3 можна один раз повторити:

```bat
scripts\bootstrap_native_dependencies.cmd
```

## Qualification boundary

Static regression після buildfix3: **90/90 PASS**, включно з `tools/windows_zwo_eaf_import_abi_check.py` (24 assertions). Для build-qualified статусу v0.2.10.61 все ще потрібен fresh реальний Windows build.
