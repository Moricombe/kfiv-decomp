Quick Magic Cycle v1
Требуется Quick Weapon Map Fix v1.
Equip → Magic: L2+Right назначить, R2+Right удалить выделенное запасное заклинание. В игре Right переключает до трёх заклинаний, с учётом уже экипированного. Если магия не экипирована, первый слот назначается без экипировки, Right активирует его. Хранятся семейства, уровни разрешаются по spell_levels. Только изученные equip-спеллы, не menu-only. При переключении magic_gauge=0, задержка и MP сохраняются, Sound_LoadMgBank загружает банк. Защиты загрузчиков включая состояние карты 5 сохранены. Диагностика QW удалена.
Установка: python tools/install_quick_magic_cycle_v1.py apply
Откат: python tools/install_quick_magic_cycle_v1.py clear
Тест: python tools/test_quick_items_v1.py
EE и PCSX2 требуют проверки. Вес, HUD, сохранения и камера не изменены.
