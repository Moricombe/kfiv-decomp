KFIV Enhanced — Retail Function Slots v1 (эксперимент)

Основа: стабильные FOV Font Fix, FOV Audit Fix и Mod Memory v1.
В присланных EE GCC объектах menu_screens.c.o 100 функций, retail .text
78108 байт, mod .text 78132 байта. Menu_UpdateOptions вырос 2020 -> 2052,
доступный слот 2024. Цикл отрисовки перенесён в src/mod/fov.c без изменения
порядка вызовов. Все остальные функции в предоставленном объекте помещаются
в свои слоты. Никаких изменений ресурсов, MEM_END, frozen baseline или
исключений Address Audit.

Новый режим использует обычный EE GCC и его .s. В .s перед каждой .ent
вставляется .org с исходным смещением. Тот же периодический EE assembler
собирает отдельный объект. Проверка независимо пересчитывает ссылки на
.text (J26, HI16/LO16, R_MIPS_32), сохраняет порядок relocations, проверяет
все функции/символы, .text/.rodata, прочие данные и локальные ветвления.
Это НЕ перенос отдельных функций в extension; все функции menu_screens.c
должны поместиться по прежним адресам. При несовпадении сборка прекращается.
Остальные изменённые модули по-прежнему перемещаются старым алгоритмом.

Host tests: реальные присланные объекты, identity и синтетический сдвиг +
обратное восстановление; отказ при переполнении и изменении инструкции.
FOV: исходный тест плюс сравнение вызовов перенесённого цикла.
Сам EE assembler/ld на хосте не доступен; реальный новый объект не проверен.

cd ~/ps2dev/kfiv-decomp-main
unzip -o /mnt/f/KF4/kfiv_retail_slots_v1.zip
.venv/bin/python tools/install_retail_slots_v1.py apply
.venv/bin/python tools/test_retail_slots_v1.py --probe /mnt/f/KF4/relocation_probe.zip
set -o pipefail
KF4_RETAIL_SLOTS=1 ./build_mod.sh build --extended 2>&1 | tee mod-retail-slots-v1.log
.venv/bin/python tools/report_mod_memory.py | tee mod-retail-slots-memory.log

Только после MOD BUILD OK:
mkdir -p ~/ps2dev/iso_backups
.venv/bin/python tools/iso_slot.py patch /mnt/f/KF4/aKF4test.iso build/mod/kfiv.elf --apply --backup "$(mktemp -d "$HOME/ps2dev/iso_backups/local-XXXXXXXX")/previous.elf"

PS2 — отдельно, после проверки эмулятора:
.venv/bin/python tools/iso_slot.py patch /mnt/opl/DVD/aKF4test.iso build/mod/kfiv.elf --apply --backup "$(mktemp -d "$HOME/ps2dev/iso_backups/opl-XXXXXXXX")/previous.elf"

Откат режима: обычный ./build_mod.sh build --extended без переменной
использует прежнюю компоновку, но с вынесенным циклом. Для точного отката
всех трёх файлов используйте .venv/bin/python tools/install_retail_slots_v1.py clear,
затем обычную сборку. Не запускайте init повторно.

Тесты в PCSX2: загрузка игры, титульное меню Settings и Controls, игровое
System, FOV, все вкладки Controls, Load/Save, экипировка, предметы, магия,
переходы между меню, пауза, звук, выход из меню. Особое внимание к ранее
неизменённым меню: их функции теперь снова выполняются в retail .text.
