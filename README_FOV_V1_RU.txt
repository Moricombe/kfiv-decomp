KFIV Enhanced — Adjustable FOV v1 (USA SLUS_203.18)

Независимый патч для Controls UI v3, совместим с Movement v1.
Меняет game_loop.c, menu_screens.c, добавляет src/mod/fov.c.
Ни графические ресурсы, ни сохранения, ни analog.c/keyconfig.c не меняет.

Settings: восьмая строка Field of View. Left/Right меняет на 1 градус,
60..90, 64 = точная штатная матрица (около 64.01 градуса при 640px).
Штатный курсор (option part 30), полоса SE Volume (part 27), шрифт
из оригинальной font.tmr. Остальные строки сдвинуты вверх на 5 px.
Настройки только на текущую сессию. Circle — штатный Back.
При изменении матрицы масштабируются только элементы [0] и [5],
до умножения на world_view_matrix. Mirror/offscreen сохраняют относительный
масштаб, view-space оружие не меняется. Не меняются z, near/far, аспекты.

Установка из корня репозитория:
  .venv/bin/python tools/install_fov_v1.py apply
  .venv/bin/python tools/test_fov_v1.py
  set -o pipefail
  ./build_mod.sh build --extended 2>&1 | tee mod-fov-v1.log

После MOD BUILD OK патчить ELF локального ISO; сетевой отдельно по желанию.
  mkdir -p ~/ps2dev/iso_backups
  .venv/bin/python tools/iso_slot.py patch /mnt/f/KF4/aKF4test.iso build/mod/kfiv.elf --apply --backup "$(mktemp -d "$HOME/ps2dev/iso_backups/local-XXXXXXXX")/previous.elf"
  .venv/bin/python tools/iso_slot.py patch /mnt/opl/DVD/aKF4test.iso build/mod/kfiv.elf --apply --backup "$(mktemp -d "$HOME/ps2dev/iso_backups/opl-XXXXXXXX")/previous.elf"

Откат исходников (до других изменений в этих файлах):
  .venv/bin/python tools/install_fov_v1.py clear
  затем сборка и патч ELF.

Проверено на хосте: 31 значение, нормальная/зеркальная/оружейная матрицы,
обе проекции, точный default, границы и звук, спрайты и глифы, C89 syntax,
apply/reapply/clear. Реальный option_para.dat проверен отдельно.
Не проверено: компиляция EE GCC, Address Audit и RAM layout новой сборки,
реальная GS-отрисовка, видимость объектов/вода/отражения на широком FOV.
Не повышать MEM_END и не отключать аудит автоматически при ошибке сборки.
Проверить также штатные Sound/BGM/SE/Walk Effect/Vibration/Gauge/Background.
