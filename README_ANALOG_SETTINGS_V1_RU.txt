KFIV Enhanced — Analog Settings v1
=================================
База: Key Config v3, проверенный на PCSX2 и PS2 (d5353ec).
Изменяются только src/mod/analog.c и src/mod/keyconfig.c.
Установщик проверяет точные версии обоих файлов и позволяет откатить их.

Key Config: L1 — Buttons, R1 — Analog. При входе открывается Buttons.
Up/Down — выбор, Left/Right — изменение; значения ограничены диапазоном.
Circle — Apply обеих вкладок, Triangle — Cancel, Cross на Restore defaults
сбрасывает только текущую вкладку. Конфликт назначений блокирует Apply
даже из Analog. Каждая вкладка помнит выбранную строку до выхода.

Camera X/Y Speed: x0.50..x5.00, шаг 0.25, default x2.00.
Left/Right Stick Deadzone: 0..30%, шаг 1%, default 15%.
Camera Response Curve: 0.50..3.00, шаг 0.05, default 1.35.
Invert Y Axis: Off/On, default Off.
Скорость x1.00 соответствует Analog v1; относительные игровые ограничения
и вертикальный предел ±58 градусов сохранены. Invert Y применяется только
к правому стику и до генерации виртуальных направлений.

Сохранение аналоговых настроек только в RAM до завершения/перезапуска ELF.
Сохранения Memory Card и игровой код ходьбы/бега не менялись. Ускорение,
торможение и постоянное хранение настроек будут отдельными этапами.
51 таблица Q15 (257 точек), таблица 1.35 совпадает с Analog v1. Дополнительный
объем таблиц 25 700 байт. Лимит MEM_END и Address Audit не изменены.

DEPLOY:
cd ~/ps2dev/kfiv-decomp-main
unzip -o /mnt/f/KF4/kfiv_analog_settings_v1.zip
.venv/bin/python tools/install_analog_settings_v1.py apply
.venv/bin/python tools/test_analog_settings_v1.py
set -o pipefail
./build_mod.sh build --extended 2>&1 | tee mod-analog-settings-v1.log

Только после MOD BUILD OK, при закрытой игре:
mkdir -p "$HOME/ps2dev/iso_backups"
.venv/bin/python tools/iso_slot.py patch /mnt/f/KF4/aKF4test.iso build/mod/kfiv.elf --apply --backup "$(mktemp -d "$HOME/ps2dev/iso_backups/local-XXXXXXXX")/previous.elf"

Отдельно, когда нужно проверить PS2:
.venv/bin/python tools/iso_slot.py patch /mnt/opl/DVD/aKF4test.iso build/mod/kfiv.elf --apply --backup "$(mktemp -d "$HOME/ps2dev/iso_backups/opl-XXXXXXXX")/previous.elf"

После проверки:
git add src/mod/analog.c src/mod/keyconfig.c tools/analog_settings_v1 tools/install_analog_settings_v1.py tools/test_analog_settings_v1.py README_ANALOG_SETTINGS_V1_RU.txt
git commit -m "Add native analog settings and Key Config tabs"
git push

Откат исходников (без удаления архива и тестов):
.venv/bin/python tools/install_analog_settings_v1.py clear
После этого пересобрать ELF и обновить нужные ISO, как выше.
Не запускать build_mod.sh init повторно.

Проверено на хосте: C89 syntax с оригинальными заголовками, 65536 масок,
65536 пар стика, 51 кривая, все deadzone, диапазоны, масштаб и инверсия,
переключение вкладок, Apply/Cancel/reset, конфликты, повторная установка.
EE toolchain, адреса итоговой сборки и реальная отрисовка не проверены.
