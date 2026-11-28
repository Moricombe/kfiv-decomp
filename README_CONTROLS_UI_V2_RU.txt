KFIV Enhanced — Controls UI v2
==============================
База: Controls UI v1. Меняется только src/mod/keyconfig.c.
menu_screens.c проверяется по SHA-256 и не изменяется.

Изменения интерфейса по трём скриншотам PCSX2:
- Оригинальная геометрия Settings: окно 640x224, декор внутри y=26..194,
  исключены полный экран и верхний заголовок, включая старый Settings.
  Развёрнутые (flipped) координаты спрайтов допускаются.
- Нет дополнительного непрозрачного прямоугольника с серой рамкой.
- Controls выводится отдельным заголовком, шрифтом игры; свечение из
  наружной части подходящей широкой текстуры либо рисованный fallback.
- Пункт System заменяется по позиции третьей строки и handler/slot,
  без предположения о word_index KEY/ASSIGN. Остальные строки не меняются.
- Курсор и пиктограммы Select / Circle / Cross: геометрический поиск
  подходящих штатных спрайтов. Triangle рисуется примитивами, так как
  точный индекс оригинальной текстуры пока неизвестен.
- Подсказки вне рамки внизу, 7 строк внутри рамки, без полосы выделения.
  Оригинальные цветные полоски громкости и отметки defaults сохранены.
- Исправлены приведения указателей в MenuSprite_Draw: int на EE,
  long только в существующем 64-битном Linux host mock.
- Игровые настройки, кнопки, Apply/Cancel/Reset, конфликт и звук отказа
  не изменены. FOV и ускорение не добавлены.

Deploy (из ~/ps2dev/kfiv-decomp-main):
  unzip -o /mnt/f/KF4/kfiv_controls_ui_v2.zip
  .venv/bin/python tools/install_controls_ui_v2.py apply
  .venv/bin/python tools/test_controls_ui_v2.py
  set -o pipefail
  ./build_mod.sh build --extended 2>&1 | tee mod-controls-ui-v2.log
  mkdir -p ~/ps2dev/iso_backups
  .venv/bin/python tools/iso_slot.py patch /mnt/f/KF4/aKF4test.iso build/mod/kfiv.elf --apply --backup "$(mktemp -d "$HOME/ps2dev/iso_backups/local-XXXXXXXX")/previous.elf"

Отдельно, только если нужно тестирование PS2 и игра закрыта:
  .venv/bin/python tools/iso_slot.py patch /mnt/opl/DVD/aKF4test.iso build/mod/kfiv.elf --apply --backup "$(mktemp -d "$HOME/ps2dev/iso_backups/opl-XXXXXXXX")/previous.elf"

Диагностика (оригинальные ресурсы не изменяются):
  .venv/bin/python tools/inspect_controls_parts.py /mnt/f/KF4/original/data/kf4.dat > /mnt/f/KF4/controls-parts.log
Прислать этот лог вместе со скриншотами System, Buttons, Analog для точной
идентификации спрайтов. Этот инструмент уже входит в Controls UI v1.

Откат к v1 (до компиляции и деплоя):
  .venv/bin/python tools/install_controls_ui_v2.py clear

Проверено на хосте: регрессии ввода и аналоговой математики, C89, синтаксис
с заголовками декомпиляции, синтетические спрайты и геометрия, обратимый
установщик. Исходные part-файлы/текстуры не доступны здесь; выбор спрайтов
по координатам пока гипотеза, не подтверждён GS. Реальную отрисовку и
компиляцию EE GCC проверяет пользователь. MEM_END и аудит не менялись.
