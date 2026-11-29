KF IV Enhanced — Quick Slots Assignment UI v1
Требуется установленный Quick Magic Cycle v1.

Из главного игрового меню нажать Square (подсказка справа внизу).
L1/R1 — вкладки Weapons / Magic / Items; Up/Down — строка;
Left/Right — левый/правый список; Cross — выбрать/назначить/заменить;
Square в левом списке — удалить; Triangle — режим перемещения (Up/Down,
Cross — подтвердить, Circle — отменить); Circle — назад.
Изменения назначений применяются сразу и пока живут только в RAM.
Слоты компактны. + Add — добавить в конец. Активное оружие/магия
помечены >, их нельзя заменить/удалить в Quick Slots, но можно перемещать.
* справа — уже назначено. Расходники показывают остаток; исчерпанные
назначения не исчезают. В игре удержание Down возвращает к слоту 1.
Не затрагиваются L2, Up, R3 и существующие ремапы в игре.

Используется штатный шрифт (глифы), родные имена предметов/магии,
MenuDraw_Bar. Без генерации текстур и изменений DAT/TMX. Временное
назначение магии в Equip убрано: Menu_UpdateEquip восстановлен в точности.
Старые комбинации для оружия/предметов пока сохранены для миграции.
Только новый вызов в Menu_RunHandler, остальной menu_screens.c совпадает
с ревизией до Quick Magic. Цель: вернуть 224 Retail Slots; EE ещё не проверен.
Tactical Capacity, вес, HUD, формат сохранений и Head Bob без изменений.

Установка из корня репозитория:
  python tools/install_quick_slots_ui_v1.py apply
  python tools/test_quick_slots_ui_v1.py
  python tools/test_mod_memory_v1.py
  python tools/test_save_persistence_v2.py
  python tools/test_retail_slots_v2.py --helpers-only
  ./build_mod.sh build --extended
  python tools/report_mod_memory.py
Откат: python tools/install_quick_slots_ui_v1.py clear
Точный контроль хешей всех четырёх исходников. Если Menu_RunHandler
не помещается в retail slot, не увеличивать MEM_END; прислать build log.
Проверки на хосте: старые Quick тесты, прямой API, назначения всех
трёх вкладок, реальные функции MenuPad_Update, сортировка и отмена,
переключение вкладок без повторов, границы отрисовки. GS и EE — не проверены.
