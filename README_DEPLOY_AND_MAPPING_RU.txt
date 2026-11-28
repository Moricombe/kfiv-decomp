KFIV Enhanced PS2 — Dev ISO Slot v1 + Native Button Mapping core v1

Основа: рабочие Analog v1, Input Isolation v1 и ModBuild v2. Независимые инструменты;
не запускать init, не менять старый патч. Рабочий каталог ~/ps2dev/kfiv-decomp-main.

ISO
1. Установить из архива в корень репозитория. В .venv уже нужен PyCdlib.
   .venv/bin/python tools/test_iso_slot.py
2. На текущем рабочем ELF (до mapping) один раз:
   .venv/bin/python tools/iso_slot.py prepare build/mod/kfiv.elf /mnt/f/KF4/original/SLUS_203.18
   cd /mnt/f/KF4
   rm -f KFIV_TEST.iso
   mkps2iso compact.xml
3. Проверить новый ISO на PCSX2 и PS2. Скопировать только один раз на SMB.
   Никаких DUMMY. Резерв 8 MiB, размер ELF на диске фиксированный, в памяти нет лишней загрузки
   сегментов (заголовки не меняются; поведение самого загрузчика проверить на железе).
4. Пример монтирования Windows SMB mapped drive X: из WSL:
   sudo mkdir -p /mnt/opl
   sudo mount -t drvfs 'X:' /mnt/opl
   ISO_REMOTE='/mnt/opl/DVD/KFIV_TEST.iso'  # заменить фактическим путём
5. В корне репозитория (OPL не должен читать образ!):
   .venv/bin/python tools/iso_slot.py patch "$ISO_REMOTE" build/mod/kfiv.elf
   mkdir -p "$HOME/ps2dev/iso_backups"
   .venv/bin/python tools/iso_slot.py patch "$ISO_REMOTE" build/mod/kfiv.elf --apply --backup "$HOME/ps2dev/iso_backups/$(date +%Y%m%d-%H%M%S).elf"
   Без --apply только dry run. Логика пишет только изменившиеся 2048-байтные сектора,
   а смещения и длины ISO9660/UDF должны совпадать. После записи fsync и readback.
   Если новая версия превышает 8 MiB, отказ до любых записей; нужен новый ISO с большим резервом.
   При прерывании восстановить доверенный предыдущий backup (вместо build/mod/kfiv.elf)
   с --recover --apply --backup <новый уникальный путь для аварийного снимка>.
   --recover разрешает повреждённый старый ELF, но не неправильный ISO layout. Не запускайте
   игру, пока readback не подтвердится. Бэкапы держать на ПК, не на microSD.

MAPPING CORE
В текущей фазе изменяются только input.c, player_update.c, magic_ladder.c, analog.c.
Установка с проверкой SHA256, откат из build/mod/button_mapping_v1_backup.
   .venv/bin/python tools/install_button_mapping_v1.py apply
   .venv/bin/python tools/test_button_mapping_v1.py
   ./build_mod.sh build --extended 2>&1 | tee mod-button-mapping-v1.log
Новые дефолты: R1 атака, R2 магия, L1 удержание бег, Cross взаимодействие,
Square штатный быстрый предмет, Circle меню, Start пауза. L2 / D-pad пока свободны.
Tap Dash и дополнительные слоты не реализованы. Внутри private gameplay word используются
PAD_* как числовые идентификаторы логических действий, не физические кнопки.
Математика Analog v1 не меняется. Сохраняется pad_state для штатных меню.
Для теста использовать новую игру с чистой Memory Card: старый сейв загружает старую таблицу.
Run пока хранится в бывшем step_left_button; оригинальный экран Key Config ещё не изменён,
сброс кнопок в нём вернёт старую раскладку, названия старые. Не пользоваться Key Config в тесте.
Штатный shortcut_button хранится в сейве, но отсутствует в редактируемых 12 строках UI.
Отдельные внешние потребители pad_state (FX, gold, message, scripts) ещё нужно проверять
при произвольных ремапах на D-pad/плечи. Полное переназначение и миграция сейвов — следующая фаза.
Откат: .venv/bin/python tools/install_button_mapping_v1.py clear, затем заново собрать.

Проверено: apply/idempotence/clear на точных исходниках; реальный C-код map_actions и analog
с моками на хосте для всех 65536 масок кнопок; ISO write core и trace на синтетическом файле.
Не проверены: EE GCC/LD для Mapping, настоящий MKPS2ISO ISO, гибридный интеграционный тест
PyCdlib (нет библиотеки в окружении автора), SMB и PS2. Не отключать валидатор modbuild.
