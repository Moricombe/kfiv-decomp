KF IV Enhanced — Dash Sound v1
Предпосылка: Dash Tuning v1. Штатный сухой landing: Sound_PlayCommon(0x22),
src/game/player/player_update.c. Вызов в KF4Analog_Apply после принятия
движения, только при dash_ticks == DASH_TICKS. Не меняет физику, ресурс,
таймер, формат сейва, Retail Slots, MEM_END, ресурсы или Frozen Baseline.
Не добавляет переменных состояния. Звук обычной громкости SFX, без
искусственного изменения pitch. Отмена до первого такта не звучит.
Вызов оригинального проигрывателя, без гарантии выделения звукового голоса.

Установка: .venv/bin/python tools/install_dash_sound_v1.py apply
Тест: .venv/bin/python tools/test_mod_memory_v1.py
      .venv/bin/python tools/test_save_persistence_v1.py
      .venv/bin/python tools/test_retail_slots_v2.py --helpers-only
Сборка: set -o pipefail
        ./build_mod.sh build --extended 2>&1 | tee mod-dash-sound-v1.log
Отчет: .venv/bin/python tools/report_mod_memory.py | tee mod-dash-sound-memory.log
Откат: .venv/bin/python tools/install_dash_sound_v1.py clear
       ./build_mod.sh build --extended

Проверка в игре: звук один раз за Dash, нет звука при запрете, удержании
или повторном нажатии во время активного рывка. Проверить громкость SFX,
штатное приземление и шаги, PCSX2/PS2. Реальный звук и EE GCC не проверены
на хосте. Стоимость и I-frames пока не реализованы.
