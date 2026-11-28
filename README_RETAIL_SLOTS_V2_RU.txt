Retail Slots v2 — расширение проверенного v1.
Требуется стабильная версия Retail Slots v1 и все предыдущие модификации.
Frozen baseline НЕ переинициализировать. MEM_END = 0x01E80000.

Установка: .venv/bin/python tools/install_retail_slots_v2.py apply
Тест перед сборкой: .venv/bin/python tools/test_retail_slots_v2.py
Или с сохранёнными исходными объектами:
.venv/bin/python tools/test_retail_slots_v2.py --probe /mnt/f/KF4/relocation_probe_v2.zip

Сборка: ./build_mod.sh build --extended
Retail Slots теперь включены по умолчанию в extended, но только для
menu_screens.c, player_update.c, magic_ladder.c, game_loop.c, input.c, game.c.
Если функция превышает свой исходный слот, только этот модуль переносится
старым методом. Ошибки проверки ассемблера и релокаций не игнорируются.
Для диагностики KF4_RETAIL_SLOTS=0 ./build_mod.sh build --extended
(это старое размещение с новыми C-обёртками, НЕ полный откат).
Полный откат v2: .venv/bin/python tools/install_retail_slots_v2.py clear
затем KF4_RETAIL_SLOTS=1 ./build_mod.sh build --extended

Извлечён код движения (включая оригинальную ветвь), копирования PadState,
применения FOV перед построением матрицы переноса. Расчёты не изменены.
Валидатор проверяет .text, .rodata, .data и прочие allocated секции,
размеры NOBITS, символы и порядок релокаций. Реальные объектные файлы
из probe не включены в комплект. Только исходники, патч и тесты.

После MOD BUILD OK:
.venv/bin/python tools/report_mod_memory.py | tee mod-retail-slots-v2-memory.log
mkdir -p ~/ps2dev/iso_backups
.venv/bin/python tools/iso_slot.py patch /mnt/f/KF4/aKF4test.iso build/mod/kfiv.elf --apply --backup "$(mktemp -d "$HOME/ps2dev/iso_backups/local-XXXXXXXX")/previous.elf"
Опционально (игра закрыта, OPL не читает ISO):
.venv/bin/python tools/iso_slot.py patch /mnt/opl/DVD/aKF4test.iso build/mod/kfiv.elf --apply --backup "$(mktemp -d "$HOME/ps2dev/iso_backups/opl-XXXXXXXX")/previous.elf"
Ресурсы не менялись.

Host tests: девять присланных объектов, 4601 relocation, исходный
menu probe, 2097152 сравнения извлечённого движения, FOV/Pad call order.
Предсказание размещения проверено синтетическими объектами; фактическая
повторная ассемблировка и итоговая линковка на EE требуют проверки.
Особенно проверить лестницы, движение, переназначение L2/R2, вибрацию,
FOV и отражения, сохранение/загрузку, все оригинальные меню.
