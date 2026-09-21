# Екваторіальні системи координат

> Поточний synchronized snapshot: **v0.2.10.61-buildfix4 (2026-09-21)**. Fresh Windows x64 build і базовий Adaptive Desktop UI HIL позитивні; physical-device/restricted-sky workflow HIL лишається pending там, де це зазначено. Див. `STATUS.md`, `CURRENT_CHECKLIST.md` та `RELEASE_0.2.10.61.md`.



> **Поточний development checkpoint:** v0.2.10.61-buildfix4. J2000 interchange contract і розділення mount frames не змінені HIL-кваліфікацією v9.

OpenAstroLink використовує **J2000** як канонічну екваторіальну систему координат на межах API, сесій, Stellarium та plate solving.

## Підтримувані вхідні системи

- `J2000` — середній екватор/рівнодення епохи J2000.0. Це значення за замовчуванням, якщо `coordinateFrame` не вказано.
- `JNOW` — середній екватор/рівнодення поточної UTC-дати. OAL виконує прецесію до J2000 перед передачею координат у mount-control layer.

На вкладці Mount GUI є такий самий перемикач. Node канонізує статус монтування до J2000, а GUI може показувати його як J2000 або JNow.

## Модель прецесії

Core використовує стандартне обертання прецесії IAU-1976 / Meeus J2000→date. Навмисно враховується лише **прецесія**. Нутація, річна аберація, атмосферна рефракція та повні apparent/topocentric поправки не входять у загальний перехід J2000/JNow. Остаточну похибку наведення має прибирати closed-loop plate solving.

## Classic ASCOM

Classic ASCOM driver експонує `EquatorialSystem`; OAL helper його читає. `equJ2000=2` використовується як J2000, `equTopocentric=1` — як поточний topocentric/of-date frame (у поточному Core наближено JNow). EQMOD часто рекламує legacy `equOther=0`; для `EQMOD.*` OAL явно трактує це як topocentric/JNow compatibility fallback і показує assumption у diagnostics. Для production краще явно вибрати JNOW або J2000 у EQMOD Setup.

## Stellarium

Stellarium telescope bridge трактується як інтерфейс каталогових координат J2000. Вхідні GOTO надходять у OAL як J2000, а позиція монтування перед відправкою в Stellarium канонізується до J2000.

## Синхронні поля цілі на Mount (v0.2.10.35)

На вкладці Mount одна й та сама ціль редагується у чотирьох представленнях:

- екваторіальні J2000 RA/DEC;
- екваторіальні JNow RA/DEC;
- горизонтальні азимут/висота (азимут від істинної півночі через схід);
- галактичні довгота/широта `l/b`.

Зміна будь-якої пари одразу перераховує інші три. Перетворення використовує поточний UTC та latitude/longitude обсерваторії з активного профілю, тому Az/Alt залежить від часу і місця. GUI показує UTC та координати спостерігача, використані для останнього перерахунку.

J2000 лишається канонічною command-frame. Незалежно від того, в якій системі користувач ввів ціль, GOTO/Sync перед mount-backend переводиться у J2000.

Preset Полярної лише заповнює J2000-поля і **не** виконує прихований Sync. Mechanical Park теж не є sky-coordinate Sync. Для raw EQDrive безпечний початок сесії: прийти у відому home/park-позу, встановити реальний небесний anchor (Полярна/інша відома ціль або plate solve), один раз зробити Sync, після чого використовувати Stellarium чи координатний GOTO.
