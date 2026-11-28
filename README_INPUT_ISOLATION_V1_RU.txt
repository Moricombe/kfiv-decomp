KFIV Enhanced PS2 — Physical Input Isolation v1

Требования: ModBuild v2, установленный и проверенный Analog v1.
Никаких изменений ISO XML, старого runtime, меню, профилей или настроек.

Из корня ~/ps2dev/kfiv-decomp-main:
  unzip -o /mnt/f/KF4/kfiv_input_isolation_v1.zip
  .venv/bin/python tools/install_input_isolation_v1.py apply
  .venv/bin/python tools/test_input_isolation_v1.py
  ./build_mod.sh build --extended

Установщик проверяет точные SHA-256 обоих файлов и допускает повторный запуск.
  .venv/bin/python tools/install_input_isolation_v1.py status
  .venv/bin/python tools/install_input_isolation_v1.py clear
clear возвращает оба файла к Analog v1; при сторонних изменениях отказывается
перезаписывать их. Не запускайте init и не используйте обычный build.sh.

Изменения только в src/mod/analog.c и src/game/player/player_update.c.
Перед игровой логикой сохраняем физические held/pressed с исключением всех
восьми текущих movement mapping masks; затем добавляем прежние stick_bits к held.
Никаких синтетических pressed от стиков. pad_state и PadReport не меняем.
Сохраняется обработка лестниц, штатные проверки разрешённости действий,
математика стиков, скорость, ускорение и кривая камеры.
При цифровом режиме доступно только физическое действие, не движение.
Это намеренный промежуточный шаг. Старое меню переназначения пока не адаптировано:
не переназначайте физические кнопки на движение или действия для этого теста.
Следующий этап отделит виртуальные движения от физических кнопок в самой
системе логических действий; иначе совпадение битов приводит к конфликтам.

Проверено на хосте: установка/откат, 65536 комбинаций кнопок при центре,
противоположное физическое направление и стик, raw edges, лестница,
недействительный report, digital mode, чтение runtime mapping. Старый тест
математики аналогов проходит без изменений. EE-сборка и тест на PS2/PCSX2
в этом окружении не выполнялись.
