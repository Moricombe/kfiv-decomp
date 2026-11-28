KFIV Enhanced — FOV v1 native word font fix

Применять после FOV v1 и Audit Fix. Изменяет только src/mod/fov.c.
Вместо MenuText_DrawLine рисует символы через оригинальный MenuDraw_Sprite,
повторяя UV MenuDraw_Word: cell=5/128, inset=cell/4 по обеим сторонам.
Сохраняет координаты, цвет, глубину, ширину шага 10 пикселей и font TEX0.
Пробелы сохраняют шаг без отдельного спрайта. Глобальные таблицы слов и
текстовое состояние не изменяются. Файлы ресурсов не нужны.

  .venv/bin/python tools/install_fov_font_fix.py apply
  .venv/bin/python tools/test_fov_font_fix.py
  set -o pipefail
  ./build_mod.sh build --extended 2>&1 | tee mod-fov-font-fix.log

Обновить ELF в локальном ISO после MOD BUILD OK. Сетевой отдельно по желанию.
Откат: tools/install_fov_font_fix.py clear (через .venv/bin/python).
Для отката всего FOV сначала очистить этот fix, потом исходный FOV v1.
Тест test_fov_font_fix.py заменяет старую проверку test_fov_v1.py для этой ревизии.
Хостовые тесты и синтаксис C89 пройдены; EE GCC и визуальный результат не проверены.
