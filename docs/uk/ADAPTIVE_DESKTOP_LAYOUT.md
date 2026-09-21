# Адаптивне компонування desktop GUI

**Додано:** v0.2.10.61  
**Стан:** fresh-Windows-build-qualified і UI-HIL-positive на поточному desktop viewport; широка resolution/DPI/persistence matrix ще pending.

OpenAstroSuite лишається експертним desktop-клієнтом на Qt Widgets. У v0.2.10.61 стару двоколонкову оболонку з великою кількістю вкладок замінено на адаптивне компонування з трьох областей:

```
меню / компактна панель workspace
┌──────────────┬──────────────────────────────┬───────────────────┐
│ Навігація    │ Основний workspace           │ Context-панель    │
│              │                              │                   │
│ Devices      │ Imaging / Live View          │ керування         │
│ Camera       │ Dual Live                    │ вибраним          │
│ Mount        │ Sky Map                      │ workflow          │
│ Focus        │                              │                   │
│ Alignment    │                              │                   │
│ Scheduler    │                              │                   │
└──────────────┴──────────────────────────────┴───────────────────┘
необов'язковий dock Log / diagnostics
```

## Мета

- Залишати максимум місця для зображення та Sky Map навіть зі зростанням кількості функцій OAL.
- Нормально працювати на ноутбучних екранах без зменшення шрифту чи глобального масштабування GUI.
- Довгі панелі керування прокручувати вертикально, а не збільшувати мінімальну висоту всього вікна.
- Зберегти експертні можливості, не показуючи всі controls одночасно.
- Залишити desktop Widgets-клієнт окремим presentation layer над Node/Core перед запланованим mobile QML GUI в OAL 1.0.

## Навігація та Context

Ліва навігація вибирає workflow: Devices, Camera, Mount, Focus, Alignment, Scheduler тощо. Праворуч показується відповідна Context-панель з уже наявними controls. Camera Live/Finder і Capture/Solve залишені окремими пунктами, бо обидва workflow достатньо великі.

Context можна сховати з toolbar або кнопкою `Hide ›`. Центральний workspace одразу отримує звільнену ширину; стан controls не втрачається.

## Основний workspace

Центральна область не залежить від Context і має три основні представлення:

- **Imaging** — camera frame, astrometry overlay та star/field view;
- **Dual Live** — незалежні preview основної й гайдової камер;
- **Sky Map** — офлайн-мапа неба, footprints, mosaic та restricted-sky overlays.

Workspace перемикається з компактної toolbar. Вибір пункту навігації задає логічний default, але користувач може в будь-який момент вибрати інший workspace.

## Compact і Workspace only

`Compact` зменшує ширину Navigation/Context, але не зменшує шрифт і не робить controls дрібними.

`Workspace only` (`Ctrl+Shift+Space`) тимчасово ховає Navigation, Context та Log, щоб Live View або Sky Map займали майже все вікно. Повторне перемикання відновлює попередню видимість панелей.

Night Vision і Strict Night Mode працюють незалежно від layout mode, тому, наприклад, `Compact + Strict Night` є нормальним режимом.

## Log

Log більше не займає постійну частину центрального layout. Він оформлений як `QDockWidget`, який можна сховати або пристикувати зверху/знизу.

## Адаптивний розмір

Старі жорсткі minimum size 420×300 / 360×300 для preview прибрані. Preview surfaces мають невеликі безпечні minimums та політику `Ignored/Expanding`, тому інтерфейс може стискатися до екранів класу 1366×768 без примусового виходу за межі дисплея.

Кожна довга права workflow-панель розміщується в `QScrollArea`. Кількість controls усередині більше не визначає мінімальний розмір всього головного вікна.

## Збереження стану

Desktop GUI зберігає:

- geometry головного вікна та state toolbar/dock;
- положення трьохпанельного splitter;
- вибраний workspace і context;
- видимість Navigation, Context та Log;
- Compact mode;
- Workspace-only mode.

Налаштування Night Vision не змінюються.

## Windows UI HIL 2026-09-21

Fresh Windows x64 build v0.2.10.61-buildfix4 завершився успішно на Qt 6.10 + Visual Studio 2026/MSVC 19.51. Перебудований GUI запущено; десять runtime-скриншотів класу 1920×1080 підтверджують Navigation/Workspace/Context, внутрішній scroll довгих Context pages та доступність усіх основних workflow. Evidence: `../evidence/hil/adaptive_desktop_2026-09-21/`.

Це закриває build gate і базовий current-display layout HIL. Повна матриця нижче ще лишається acceptance gate для різних ноутбуків/DPI.

## Acceptance matrix

Fresh Windows HIL потрібно провести щонайменше на:

1. 1366×768 @ 100%;
2. 1600×900 @ 100/125%;
3. 1920×1080 @ 100/125/150%;
4. 2560×1440 @ 100/125/150%;
5. Normal / Night Vision / Strict Night;
6. hide/restore Context і Navigation;
7. dock/hide Log;
8. Workspace-only enter/exit;
9. restart і перевірка persistence;
10. Live View, Dual Live, Sky Map, Scheduler та Assisted Polar без обрізаних controls.

Цей checkpoint змінює тільки presentation/layout desktop GUI. Node API, capture/recording, WebRTC/OALV, Scheduler semantics і frozen mount geometry v9 не змінюються.
