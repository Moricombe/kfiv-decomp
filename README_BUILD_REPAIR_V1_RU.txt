ModBuild — Compile Cache & Slot Probe v1

База: tools/modbuild.py SHA-256 ff990127849d80744618c3cc92beba01a492751e4cccdc0e2e9787017cd13bbe
(Dash I-frames / Retail Slots v2). Установщик не меняет игровые исходники,
Frozen Baseline, MEM_END, адресные исключения или retail_slots.py.

cd ~/ps2dev/kfiv-decomp-main
unzip -o /mnt/f/KF4/kfiv_build_repair_v1.zip
.venv/bin/python tools/install_build_repair_v1.py apply
.venv/bin/python tools/test_build_repair_v1.py

Собрать доказательства предыдущего сбоя (до следующей компиляции):
.venv/bin/python tools/collect_slot_probe.py --output /mnt/f/KF4/player_update-slot-probe.zip
Прислать архив. Он содержит исходник, базовый/обычный/фиксированный EE .o,
обычный/паддированный .s и slot-diff.txt. При отсутствующих файлах архив
содержит список недостающих. Не публиковать эти объекты в Git.

Строгая сборка:
set -o pipefail
./build_mod.sh build --extended 2>&1 | tee mod-build-repair-v1.log
При ошибке Retail Slots автоматически создаётся build/mod/<unit>-slot-probe.zip.
Ни одна проверка Retail Slots не ослаблена; несовпадение не исправлено без EE данных.

Кеш: приватные заголовки исключаются из retail hash только при проверенном
замкнутом наборе literal includes. При неизвестном include — прежняя глобальная
инвалидация и отключение кеша, если не удаётся доказать набор входов.
На первом запуске компилируются изменённые retail C и src/mod C (при условии,
что public headers hash равен Frozen Baseline); последующие используют CACHE.
Ключи включают исходник, заголовки, toolchain/скрипты и окружение. Проверяются
обе контрольные суммы .o/.s. Результат успешной компиляции кешируется ДО
проверок и линковки; провал поздней стадии не обнуляет кеш. При неудачной
компиляции нет cache stamp. Линковка, slot verify, layout и address audit
исполняются при каждой сборке. Не запускать две сборки одновременно.
Принудительная перекомпиляция: KF4_COMPILE_CACHE=0 ./build_mod.sh build --extended

Временный диагностический режим (только после сохранения probe):
KF4_PLAYER_RELOCATE=1 ./build_mod.sh build --extended
Переносит исключительно .text player_update.c по существующему механизму
whole-unit relocation; другие 199 функций Retail Slots остаются защищены.
Финальный audit и лимит памяти обязательны. Если не проходят — остановиться.
Это НЕ исправление verifier и не релизная сборка 224/224. Не ставить на PS2.
После успешной линковки выполнить report_mod_memory.py, проверить лимиты.

Откат: .venv/bin/python tools/install_build_repair_v1.py clear
Побочные cache stamps в build/mod безвредны. Не выполнять init повторно.

Проверено на хосте: cache invalidation/failure/tamper tests, original header
hash and include closure from restored source snapshot, exact original builder
hash, report on real old EE baseline object and synthetic one-word difference.
Реальный EE GCC/as/ld и текущие ошибочные .o/.s недоступны: новая строгая
сборка и временный перенос на ПК пользователя ещё не проверены.
