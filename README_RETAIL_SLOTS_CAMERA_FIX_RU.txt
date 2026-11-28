Retail Slots v2 — Camera Slot Fix

База: установленный и проверенный Retail Slots v2. В последней EE-сборке
GameLoop_SetCameraMatrices = 836 байт при слоте 832 байта.
Извлекаем четыре присваивания вектора translation в существующую
KF4Slots_CameraTranslate; параметры, адрес буфера, порядок подготовки
вектора, применения FOV и sceVu0TransMatrix не меняются относительно v2.
Ни один алгоритм расчёта матрицы, режим проекции и формат данных не изменён.

cd ~/ps2dev/kfiv-decomp-main
python tools/install_retail_slots_camera_fix.py apply
python tools/test_retail_slots_v2.py --helpers-only
./build_mod.sh build --extended
python tools/report_mod_memory.py

Ожидаем RETAIL SLOTS: verified 14 functions для game_loop.c.
Это прогноз: EE GCC и EE as здесь недоступны. Если останется OVERFLOW,
обычный автоматический fallback сохранится; не отключайте проверки.
После сборки проверить Address Audit и MOD BUILD OK. Обновлять только ELF,
не ресурсы, при остановленных PCSX2/OPL. Бэкапы локально.

Тесты на хосте: 5120 векторов, включая signed zero и пять значений mode;
2097152 сравнений движения, тест копирования pad; старые 9 объектов из
relocation_probe_v2.zip проверены существующим валидатором. Это не тест
новых EE объектов. GNU89 syntax-only для slot_helpers.c прошёл с родными
заголовками. Установка, повторная установка, clear, повторная установка OK.

Откат: python tools/install_retail_slots_camera_fix.py clear
Затем обычная сборка и патч ELF. Если необходимо откатить сам Retail Slots
v2, сначала откатить этот патч. Frozen Baseline не изменяется.
