KF IV Enhanced PS2 — Controls UI v4 + Persistence v2
Основа: проверенная сборка Dash I-frames v1. Применять только поверх неё.

Установка из корня репозитория:
  unzip -o /mnt/f/KF4/kfiv_controls_persistence_v2.zip
  .venv/bin/python tools/install_controls_persistence_v2.py apply
Статус: тот же инструмент с status. Откат: clear (только этот патч).
Установщик проверяет SHA256 пяти исходных файлов и не перезаписывает другие ревизии.

Семь действий по умолчанию: Attack R1, Magic R2, Dash L1, Run Mode L3,
Interact Cross, Item use Square, Inventory Circle. START и D-pad зарезервированы.
Все семь назначений должны быть уникальными, все 11 допустимых кнопок доступны.
Apply/Cancel/Restore defaults и Analog работают по старым правилам.
Run Mode остаётся переключателем; физическое назначение отделено от внутреннего PAD_L3.
Режим бега и таймеры Dash не сериализуются. Скорость, ресурсы, звук и I-frames не изменены.

Сохранение: decoded payload 0x15400, state 0x14080, блок KF4E 0x14304, 64 байта.
  0..3 signature KF4E; 4..5 version=2; 6..7 length=64; 8..11 CRC32 IEEE
  12..23 шесть прежних u16 LE (поле Run v1 теперь Dash, как в текущем патче)
  24..39 восемь analog u16 LE; 40 FOV; 41 reserved zero
  42..43 Run Mode u16 LE; 44..63 reserved zero
v1 читается с проверкой CRC, допустимых значений и нулевого reserved tail.
Сохраняются все шесть прежних кнопок и Analog/FOV. Run Mode выбирается в порядке
L3, R3, Select, L2, R2, L1, R1, Triangle, Circle, Cross, Square (первая свободная).
При следующей записи формат v2. Невалидная/неизвестная запись: настройки по умолчанию.
Поля Vanilla остаются штатными. Откат на v1: игровой прогресс ожидаемо совместим,
но старый загрузчик не знает v2 и сбрасывает Enhanced-настройки (проверено на host C).
Обратную совместимость загрузки/перезаписи на настоящей игре надо подтвердить.

Тесты:
  .venv/bin/python tools/test_mod_memory_v1.py
  .venv/bin/python tools/test_save_persistence_v2.py
  .venv/bin/python tools/test_retail_slots_v2.py --helpers-only
Старый test_save_persistence_v1.py остаётся историческим тестом v1; для новой версии
использовать v2, который также проверяет реальный старый C-загрузчик и миграцию.
Опционально: --save /path/BASLUS-20318Gxx (старый сейв без KF4E),
--inspect /path/BASLUS-20318Gxx (проверка v1/v2, без записи).

  set -o pipefail
  ./build_mod.sh build --extended 2>&1 | tee mod-controls-persistence-v2.log
  .venv/bin/python tools/report_mod_memory.py | tee mod-controls-persistence-memory.log
Не выполнять init; не менять Frozen Baseline, MEM_END, TMX или DAT.
Проверить 224 Retail Slots, затем обновить локальный ISO с backup по обычной процедуре.
EE-компиляция, визуальная компоновка меню и реальная загрузка Vanilla ещё не проверены.
