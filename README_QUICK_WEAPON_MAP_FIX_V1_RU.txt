Quick Weapon Map Fix v1
Требуется установленный Quick Weapon Serial v2.
Разрешена смена оружия на MAP_LOAD_STEP_WAIT_FOR_SET_UP (5), только при закрытом файле карты, отсутствии committed entry и всех прежних блокировок. Состояния чтения/активации не разрешаются. Диагностика QW сохранена.
Установка: python tools/install_quick_weapon_map_fix_v1.py apply
Откат: python tools/install_quick_weapon_map_fix_v1.py clear
Тест: python tools/test_quick_items_v1.py
EE и PCSX2 требуют проверки пользователем.
