Retail Slots Tail Fix v1

Устанавливается поверх Build Repair v1. Изменяет только tools/retail_slots.py;
игровые исходники, Frozen Baseline, MEM_END, cache stamps и modbuild.py не меняет.
Причина: в реальном EE probe последняя функция стала короче на 144 байта.
Все 21988 существующих байтов .text совпадают с прогнозом; ожидается 22132.
Добавляем завершающий .text / .org <retail text size>,0 в исходник ассемблера.
Строгий verify() полностью сохранён. Не дополняем ELF в production.

cd ~/ps2dev/kfiv-decomp-main
unzip -o /mnt/f/KF4/kfiv_retail_tail_fix_v1.zip
.venv/bin/python tools/install_retail_tail_fix_v1.py apply
.venv/bin/python tools/test_retail_tail_fix_v1.py --probe /mnt/f/KF4/player_update-slot-probe.zip
.venv/bin/python tools/test_build_repair_v1.py
set -o pipefail
KF4_PLAYER_RELOCATE=0 KF4_RETAIL_SLOTS=1 ./build_mod.sh build --extended 2>&1 | tee mod-retail-tail-fix-v1.log

Повторить ту же команду для проверки кеша. Проверить MOD BUILD OK, 224 функции
в семи группах Retail Slots, COMPILE CACHE и совпадение SHA-256 двух сборок.
При ошибке прислать лог и свежий probe; не отключать проверку.
Тест использует оригинальный присланный probe: нулевое дополнение ELF выполняется
только в временной тестовой фикстуре. Реальный EE ассемблер/линкер здесь недоступен.
Откат: .venv/bin/python tools/install_retail_tail_fix_v1.py clear
