KFIV Enhanced — Controls UI v1
==============================
База: Analog Settings v1 (проверенная версия, после коммита a77f418
или его rebased эквивалента). Не меняет игровую математику, назначения,
формат сохранений, системную память или Address Audit.

Переименование заголовка в CONTROLS; в игровом System Config — заменяет
два штатных word-спрайта KEY/ASSIGN (122/123), если структура совпадает.
На титульном экране кнопка — отдельная текстура, её название не меняется.
Использует статические текстурные части Settings, найденные по типу,
обработчику и геометрии. Точные текстуры и компоновка не проверены без
оригинального KF4.DAT. Тёмный ступенчатый градиент и простая рамка
остаются запасным вариантом; молнии возможны только если их спрайты
найдены. Полоски используют копию реального SE Volume (handler 22, slot 1),
при отсутствии — плоскую полоску. Значения по умолчанию отмечены чертой.
Курсор — оригинальный GS rectangle, жёлтый, пульсация 16..32 с fade.
Красные конфликты, звук отказа, подсказки, вкладки и независимый staging
сохранены. Invert Y — ON/OFF. Аналоги пока session only.

Deploy:
cd ~/ps2dev/kfiv-decomp-main
unzip -o /mnt/f/KF4/kfiv_controls_ui_v1.zip
.venv/bin/python tools/install_controls_ui_v1.py apply
.venv/bin/python tools/test_controls_ui_v1.py
set -o pipefail
./build_mod.sh build --extended 2>&1 | tee mod-controls-ui-v1.log

Только после MOD BUILD OK. Остановить игру перед записью.
mkdir -p ~/ps2dev/iso_backups
.venv/bin/python tools/iso_slot.py patch /mnt/f/KF4/aKF4test.iso build/mod/kfiv.elf --apply --backup "$(mktemp -d "$HOME/ps2dev/iso_backups/local-XXXXXXXX")/previous.elf"

Сетевая копия отдельно, по решению пользователя:
.venv/bin/python tools/iso_slot.py patch /mnt/opl/DVD/aKF4test.iso build/mod/kfiv.elf --apply --backup "$(mktemp -d "$HOME/ps2dev/iso_backups/opl-XXXXXXXX")/previous.elf"

Если фон/рамка или надпись System Config не совпали с ожиданием:
.venv/bin/python tools/inspect_controls_parts.py /mnt/f/KF4/original/data/kf4.dat > controls-parts.log
Пришлите лог и скриншот Controls / Settings. Лог содержит только метаданные.

Откат исходников (до новых изменений):
.venv/bin/python tools/install_controls_ui_v1.py clear
Повторить сборку и отдельно обновить нужный ISO.

После проверки:
git add src/mod/keyconfig.c src/game/ui/menu_screens.c tools/controls_ui_v1 tools/install_controls_ui_v1.py tools/test_controls_ui_v1.py tools/inspect_controls_parts.py README_CONTROLS_UI_V1_RU.txt
git commit -m "Redesign Controls with native menu sprites and sliders"
git push

Хост-тесты проверяют логику, но не EE GCC, DMA/GS и реальный внешний вид.
Не отключать Address Audit, не запускать build_mod.sh init заново.
