KF IV Enhanced — Quick Slots Assignment UI v2 (native style)
Requires Quick Slots UI v1. USA SLUS-20318.

Изменения в C:
  src/mod/quick_menu.c — исходные игровые спрайты фона, молний, шкалы, подсветки и кнопок.
  src/mod/quick_items.c — D-pad Left переключает магию, Right оружие; Down без изменений.
  Старые временные комбинации в штатных списках не меняются. Новый экран — основной способ назначения.
  В главном меню Square + Quick Slots: пиктограмма и белый штатный текст.
  Внутри Quick Slots: штатные Cross/Circle/Square/Triangle/L1/R1, белый текст с пропорциями 20x10 (полная ячейка),
  заголовок 24x12, расширенный градиентный фон, оригинальные молнии, мягкая подсветка.
  6 видимых назначений слева и 9 доступных записей справа; независимая прокрутка, включая все 8 слотов Items.
  Нижняя панель Item Slot Weight: Demo 12.4 / 20.0, 62% шкалы — только демонстрация, не вес и не ограничение.
  Динамический шрифт игры, не новая текстура. Оформление основано на существующем арте, а не на изображении-макете.
  Используются уже загруженные main_para (43), option_para (35), keyconf_para (53), bright_para (12) — без новых ресурсов.
  Ни один оригинальный SpritePacket не модифицируется, рисуются копии.
  В случае отсутствия ожидаемого набора спрайтов используется простой fallback; никаких загрузок ресурсов.
  Frozen Baseline, MEM_END, menu_screens.c, quick_slots.h, формат сохранения, вес и ограничения загрузчиков не изменены.

Установка (из корня репозитория):
  unzip -o /mnt/f/KF4/kfiv_quick_slots_ui_v2.zip
  .venv/bin/python tools/install_quick_slots_ui_v2.py apply
  .venv/bin/python tools/test_quick_slots_ui_v1.py
  .venv/bin/python tools/test_quick_items_v1.py
  .venv/bin/python tools/test_mod_memory_v1.py
  .venv/bin/python tools/test_save_persistence_v2.py
  .venv/bin/python tools/test_retail_slots_v2.py --helpers-only
  set -o pipefail
  ./build_mod.sh build --extended 2>&1 | tee mod-quick-slots-ui-v2.log
  .venv/bin/python tools/report_mod_memory.py | tee mod-quick-slots-ui-v2-memory.log

Откат исходников и тестов: .venv/bin/python tools/install_quick_slots_ui_v2.py clear
После отката необходимы новая сборка и обновление ISO. Не запускать init.
Хостовые тесты Quick Items и Quick Slots пройдены. EE-компилятор и GS в данной среде недоступны.
Проверить в игре внешний вид всех трех вкладок, пиктограммы, прокрутку 8 назначений, переключение Left/Right.
Цель — 224/224 Retail Slots. Точные размеры ELF и памяти подтверждаются только EE-сборкой.
