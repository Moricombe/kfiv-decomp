Balance v3 build fix v1
Требуется установленный Balance v3.
Установка: .venv/bin/python tools/install_quick_balance_buildfix_v1.py apply
Откат: .venv/bin/python tools/install_quick_balance_buildfix_v1.py clear
Возвращает оригинальный расчёт веса в Player_RecomputeStats; шесть конечных ограничителей ailment_defence и добавочный вес выполняет KF4Quick_FinalizeStats. Формулы, UI, MEM_END и сборщик не изменены.
Хостовые тесты: test_quick_balance_v3.py (включая реальное тело Player_RecomputeStats с заглушками двух не связанных с весом помощников), test_quick_items_v1.py, test_quick_slots_ui_v1.py. EE-сборка не проверена.
Не отключать Retail Slots для рабочей сборки; при повторном несовпадении предоставить объекты и ассемблерный вывод.
