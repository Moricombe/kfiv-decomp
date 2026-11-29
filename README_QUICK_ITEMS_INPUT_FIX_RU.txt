KF IV Enhanced - Quick Items Input Fix
Требуется установленный Quick Items v1 (install fix).
cd ~/ps2dev/kfiv-decomp-main
unzip -o /mnt/f/KF4/kfiv_quick_items_input_fix.zip
.venv/bin/python tools/install_quick_items_input_fix.py apply
.venv/bin/python tools/test_quick_items_v1.py
.venv/bin/python tools/test_mod_memory_v1.py
.venv/bin/python tools/test_save_persistence_v2.py
.venv/bin/python tools/test_retail_slots_v2.py --helpers-only
set -o pipefail
./build_mod.sh build --extended 2>&1 | tee mod-quick-items-input-fix.log
.venv/bin/python tools/report_mod_memory.py

Исправляет отложенное движение курсора на отпускании D-pad: перехват
удерживается до полного отпускания направлений. Поддерживает два штатных
списка: Use Item и Visible Item/Inventory. L2 + D-pad назначает, R2 + D-pad
очищает. Звук 0 подтверждает назначение, звук 3 означает отказ. Обычная
навигация, Use Item и игровой путь применения предмета не изменены.
Проверять Herb (ID 6): потерять немного HP, выбрать Herb, удерживать L2,
нажать Up, отпустить. Курсор не должен двигаться. Закрыть меню и нажать Up.
Слот должен вызвать штатное использование Herb. Назначения пока RAM-only.

Хостовый тест компилирует реальные функции MenuPad_Update и четыре
функции MenuPad_Step*, проверяет отпускание, удержание, четыре направления,
два списка, нормальную навигацию и событие использования Herb. Моки для
остального движка. EE-сборка и реальные эффекты ещё не проверены.
Новый вызов в Menu_UpdateVisibleItem требует проверки Retail Slots.
Откат: .venv/bin/python tools/install_quick_items_input_fix.py clear
