# Мобільні клієнти — Android Qt 6 / Sailfish Qt 5

Статус: **source scaffold v0.1, build/HIL pending**.

Мобільний OpenAstroLink — це remote operator surface поверх чинного OAL node.
Окремої гілки hardware drivers для телефона немає: `openastrolink-node` лишається
єдиним власником пристроїв, resource locks і довгих operations.

## Розділення платформ

| Шар | Android | Sailfish OS |
|---|---|---|
| UI/runtime | Qt 6.10 + Qt Quick Controls | Qt 5.6-compatible + Sailfish Silica |
| Пакунок | APK/AAB | RPM |
| Shared client | `mobile/shared/` | `mobile/shared/` |
| Перше відео | OALV v1 `/video` WebSocket | OALV v1 `/video` WebSocket |
| Наступний fast transport | WebRTC DataChannel | оцінити після binary-stream HIL |

Shared layer навмисно не використовує Qt6-only API. Тому Sailfish baseline не
обмежує Android UI/graphics, але протокол і state logic лишаються спільними.

## Екрани v0.1

1. **Connect** — URL node, identity і connection status.
2. **Observatory** — health пристроїв, mount STOP/manual/tracking, focuser.
3. **Live View** — OALV preview, capture/preview/display/record FPS, опційний SER.

Команди збірки та qualification boundary — у `mobile/README_UA.md`.
