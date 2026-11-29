Quick Slots Cursor v1 — поверх Quick Slots UI v2.
Меняет только визуал активной вкладки и строки Assigned/Available. Подложка с обычным альфа-смешиванием (54,82,88; A=48), свечению A=36 вместо 110, RGB=64,96,96 вместо 144,160,112. Центральная четверть UV по вертикали растянута на полосу. Высота строк 12, вкладки 18; заголовок не изменен. Исходная текстура не изменяется.
Установка из корня репозитория:
  .venv/bin/python tools/install_quick_slots_cursor_v1.py apply
Откат: clear; проверка: status.
  .venv/bin/python tools/test_quick_slots_ui_v1.py
  .venv/bin/python tools/test_quick_items_v1.py
  ./build_mod.sh build --extended
  .venv/bin/python tools/report_mod_memory.py
Хостовые тесты прошли. EE-компиляция и итоговый визуал GS не проверены. Ресурсы, сохранения, баланс, переключение и остальные элементы интерфейса не изменены. Frozen Baseline и MEM_END не трогать.
