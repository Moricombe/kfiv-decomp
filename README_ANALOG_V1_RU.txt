KFIV Enhanced PS2 — Analog v1 (native source test)
================================================
Требуется текущая matching baseline и ModBuild v2. Не запускайте init повторно.
Из корня ~/ps2dev/kfiv-decomp-main:
  .venv/bin/python tools/mod_probe.py clear
  unzip -o /mnt/f/KF4/kfiv_analog_v1.zip
  .venv/bin/python tools/install_analog_v1.py apply
  set -o pipefail
  ./build_mod.sh build --extended 2>&1 | tee mod-analog-v1.log
Если сборка успешна:
  cp build/mod/kfiv.elf /mnt/f/KF4/original/SLUS_203.18
  cd /mnt/f/KF4
  rm -f KFIV_TEST.iso
  mkps2iso compact.xml
Не подставляйте pending/linked ELF. Не отключайте валидатор или address-audit.

Цель: изолированный перенос Holyland twin-stick. LS ходьба/стрейф, RS поворот/взгляд.
Радиальные DZ 15% на оба стика; движение linear, камера pow 1.35 (LUT 257 Q15 samples).
Штатные ограничения скорости, интеграция поворота, коллизии, ladder guards.
Как в Holyland: цифровые кнопки ещё работают, меню и назначения оригинальные.
LS отпускание: штатное замедление. RS отпускание: без инерции от стика.
Без Dash, нового меню, сохранения настроек, шорткатов, переписывания рендера.
Не использует код старого KF4MOD. Новый модуль C с обычными вызовами и линковкой.

Отдельный host-тест, если нужен:
  gcc -std=c99 -O2 tools/analog_v1/test_math.c -lm -o /tmp/kfanalog_test
  /tmp/kfanalog_test
Проверяет все 65536 пары входов, аппроксимацию кривой, обратную диагональную
компенсацию, сброс скорости камеры. Не заменяет проверку EE и игры.

Откат (до редактирования этих двух файлов вручную):
  .venv/bin/python tools/install_analog_v1.py clear
  ./build_mod.sh build
Установщик откажется перезаписывать отличающийся код. Он не меняет baseline.

Блокеры: реальный EE toolchain/ELF не проверены здесь. Большой player_update.c
может выявить новое ограничение .lit4/других данных, перемещения text либо raw
references. В этом случае отправьте mod-analog-v1.log и, если создан,
build/mod/address-audit.txt. Не обходите проверку вслепую.

Референс: https://github.com/Voicedrew11/holyland/blob/main/port/sdk/twin_stick.c
           https://github.com/Voicedrew11/holyland/blob/main/patches/game/player.patch
Лицензия сохранена в tools/analog_v1/LICENSE_HOLYLAND.txt.
