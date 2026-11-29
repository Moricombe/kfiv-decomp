KF IV Enhanced — Quick Items v1 (RAM-only prototype)
Prerequisite: Controls UI v4 + Persistence v2, Dash I-frames v1.

В оригинальном меню Use Item выберите предмет. Удерживая L2, нажмите
одно физическое направление D-pad: назначение слота. Удерживая R2,
нажмите направление: очистка. Обычное перемещение по меню без модификатора
и Cross для использования не изменены. При пустом списке очистка недоступна.
Звук 0 — подтверждение, звук 3 — отказ. В игре направление применяет предмет.
Одновременные направления, удержание без нового нажатия, другие нажатия
в тот же такт, пауза, блокировка управления, лестница, активный Dash,
переход карты и занятый запрос предмета не инициируют быстрый предмет.
Исчерпанный предмет сохраняет назначение, но не применяется; после получения
нового экземпляра снова работает. Пустой слот ничего не делает.
Стрелы, предмет 0, скрытые/неактивные предметы и экипировка не назначаются.
Штатная кнопка Item use и её Shortcut item/magic не изменены.
4 слота занимают 4 байта статического состояния до выравнивания.
Слоты не записываются в сейв, сбрасываются при новой игре/загрузке.
HUD, подсказки меню и сохранение — отдельные будущие этапы.

Установка:
  cd ~/ps2dev/kfiv-decomp-main
  unzip -o /mnt/f/KF4/kfiv_quick_items_v1_install_fix.zip
  .venv/bin/python tools/install_quick_items_v1.py apply
  .venv/bin/python tools/test_quick_items_v1.py
  .venv/bin/python tools/test_mod_memory_v1.py
  .venv/bin/python tools/test_save_persistence_v2.py
  .venv/bin/python tools/test_retail_slots_v2.py --helpers-only
  ./build_mod.sh build --extended
  .venv/bin/python tools/report_mod_memory.py

Откат: .venv/bin/python tools/install_quick_items_v1.py clear
Затем повторная сборка и обновление ISO.
EE сборка и игровые тесты ещё не подтверждены. Host test использует
оригинальные заголовки и mock состояния, не полный игровой цикл.

Install fix: menu_screens.c now matches Controls UI v1 + FOV v1 + Retail Slots v1.
Only the menu hashes and hunk offsets were corrected; gameplay is unchanged.
