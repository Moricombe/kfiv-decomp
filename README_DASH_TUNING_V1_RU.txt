KF IV Enhanced — Dash Tuning v1
Предпосылка: Dash Movement v1, прошедший тесты в игре, без локальных
изменений трех затронутых файлов.

Скорость рывка: 3.25x локальной штатной скорости ходьбы вместо 2.5x
(+30% максимальная скорость). Шесть полных тактов + один такт с 1.5x.
При cap=12: 6*39+18=252 вместо 12*30=360 (-30% номинальная дальность).
Общая продолжительность 7 вместо 12 тактов; средняя скорость +20%.
Коллизии и поверхность могут уменьшать фактическую дистанцию.
Порог Run 99%, направления, ввод, очистка скорости, меню, сохранения
и все предыдущие ограничения остаются без изменений.

Добавлены запреты PLAYER_IS_IN_WATER и PLAYER_IS_UNDERWATER.
Оба флага проверяются перед сбросом в Player_Update при KF4Analog_Held;
если игрок вошел в воду во время рывка, он прерывается на следующем
такте по результату предыдущего collision pass. Вход в воду не блокируем
геометрически, штатный collision path не меняется. Удержание кнопки не
вызывает отложенный рывок. Ступени, лестницы, обрывы — штатная физика.

Стоимость, зависимость дистанции от статов, cooldown и I-frames еще
не добавлены. Dash временно бесплатный для изолированного теста движения.
У луков retail обнуляет power_gauge при отсутствии прицеливания, поэтому
необходимо отдельно решить совместимость ресурса со всеми типами оружия.

Изменения: src/mod/analog.c, tools/movement_v1/test_input.c,
tools/test_movement_v1.py. Новых состояний, выделений Heap, изменений
Retail Slots, MEM_END, Frozen Baseline, ресурсов или формата сейвов нет.
Установщик сверяет SHA-256 до/после, apply/clear/status.

Установка:
  .venv/bin/python tools/install_dash_tuning_v1.py apply
  .venv/bin/python tools/test_mod_memory_v1.py
  .venv/bin/python tools/test_save_persistence_v1.py
  .venv/bin/python tools/test_retail_slots_v2.py --helpers-only
  set -o pipefail
  ./build_mod.sh build --extended 2>&1 | tee mod-dash-tuning-v1.log
  .venv/bin/python tools/report_mod_memory.py | tee mod-dash-tuning-memory.log
Откат:
  .venv/bin/python tools/install_dash_tuning_v1.py clear
  ./build_mod.sh build --extended

Хост-тесты: 9 направлений x 7 тактов, суммарная скорость по пути 252,
вектор мирового перемещения, 21 запрет, 18 отмен при входе в воду,
отсутствие отложенного рывка, прошлые тесты Run, Q15, ввода, UI, save
(включая реальный G02), ramp и FOV. GNU89 syntax с оригинальными
заголовками PASS. EE GCC и реальные коллизии требуют проверки.
