FOV v1: исправление ложного срабатывания Address Audit.

.sdata 0x00446B18: 0x00101010 = backdrop_shade_color[0].
Доказательство: config/symbol_addrs.txt; ColorBytes в src/game/gfx/gs.h;
Menu_DrawBackdropPlain в src/game/ui/menu_screens.c использует RGB 0x10.
Добавлена одна запись в AUDIT_DATA_EXCEPTIONS. Существующая проверка
совпадения секции, адреса, значения и неизменности retail-слова сохранена.

Из корня репозитория после распаковки:
.venv/bin/python tools/install_fov_audit_fix.py
.venv/bin/python tools/test_fov_audit_fix.py
./build_mod.sh build --extended 2>&1 | tee mod-fov-v1-fix.log

Поддерживается точная версия modbuild.py из Key Config v2 Audit Fix.
Повторная установка безопасна. Не запускать init повторно.
Игровые исходники, формат сохранений, лимит RAM и ресурсы не меняются.
Хостовые тесты не заменяют сборку EE GCC и проверку FOV в игре.
