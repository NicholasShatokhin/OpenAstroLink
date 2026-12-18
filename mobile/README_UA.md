# Мобільні клієнти OpenAstroLink — каркас v0.1

Мобільні застосунки OpenAstroLink — це **віддалені thin clients**. Драйвери
обладнання, resource locks, solver, autofocus, guiding, scheduler і safety policy
залишаються в `openastrolink-node`.

Навмисно використовуємо різні покоління Qt:

- `android/` — Qt **6.10**, Qt Quick Controls, APK/AAB.
- `sailfish/` — сумісний із Qt **5.6** shell на Sailfish Silica, RPM.
- `shared/` — спільний C++ OAL HTTP/WebSocket client і Live View item, написані в
  підмножині API, сумісній із Qt 5.6.

## Реалізований vertical slice v0.1

- Підключення до OAL node за HTTP URL.
- Node identity і live `/api/v1/state`.
- `/events` та `/video` WebSocket streams.
- Декодування OALV v1 JPEG preview без OpenCV.
- Dashboard Main/Guide camera, mount і focuser.
- Main-camera Live View із Capture/Preview/Display/Record FPS.
- Start/Stop Live View, опційний SER і показ фінального server-side шляху `.ser`.
- Mount emergency STOP, press/release Axis 1/Axis 2, Sidereal/Lunar tracking і park API.
- Відносні рухи фокусера та HALT.

У першій версії **обидві** платформи використовують уже наявний binary `/video`
WebSocket fallback. Android WebRTC/DataChannel — наступний transport milestone;
публічний QML/C++ контракт для цього міняти не доведеться.

## Android

Для helper scripts задаються:

- `OAL_QT_ANDROID_ROOT` — корінь Qt 6 Android `arm64_v8a` kit;
- `OAL_QT_HOST_PATH` — matching desktop Qt host tools, якщо kit їх вимагає;
- Android SDK/NDK/JDK — відповідно до конкретного Qt kit.

PowerShell:

```powershell
.\scripts\build_mobile_android.ps1
```

CMD:

```bat
scripts\build_mobile_android.cmd
```

Linux shell:

```bash
./scripts/build_mobile_android.sh
```

За замовчуванням збирається `apk`; для bundle передайте `aab`.
Android manifest дозволяє `INTERNET` і cleartext HTTP у локальній мережі, бо
поточний OAL node baseline використовує HTTP/WS. TLS/auth лишаються P0 API/node.

## Sailfish OS

Потрібен встановлений і налаштований Sailfish SDK. Якщо build target уже вибраний:

```powershell
.\scripts\build_mobile_sailfish.ps1
```

```bat
scripts\build_mobile_sailfish.cmd
```

```bash
./scripts/build_mobile_sailfish.sh
```

Першим аргументом можна передати Sailfish target. Це звичайний `sailfishapp`
qmake-проєкт з RPM metadata у `mobile/sailfish/rpm/`.

## Qualification boundary

Це **source scaffold**, а не mobile HIL PASS. Static checks перевіряють розділення
платформ, Qt-5.6-compatible shared code, потрібні OAL endpoints, packaging і build
wrappers. Реальна збірка APK/RPM та device/emulator HIL потребують зовнішніх SDK.
