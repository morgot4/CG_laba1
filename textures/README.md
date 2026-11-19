# Текстуры лабораторной №3

В приложении используются ровно три материала Minecraft Java Edition 1.21.4.
PNG 16×16 скачаны без изменений из [minecraft-assets](https://github.com/InventivetalentDev/minecraft-assets/tree/1.21.4/assets/minecraft/textures/block).
Приложение читает файлы с диска через стороннюю библиотеку `stb_image`.

| Материал | Albedo | Specular | Emissive |
| --- | --- | --- | --- |
| Minecraft: Stone | [stone.png](minecraft/stone.png) | чёрный пиксель | чёрный пиксель |
| Minecraft: Diamond block | [diamond_block.png](minecraft/diamond_block.png) | тот же PNG как линейная цветная карта силы блика | чёрный пиксель |
| Minecraft: Glowstone | [glowstone.png](minecraft/glowstone.png) | чёрный пиксель | тот же PNG как карта свечения |

Повторное использование одного PNG в разных слотах — учебная настройка материалов для этой лабораторной.
Оригинальные текстуры не содержат отдельных карт блика и свечения.
Скачанные изображения имеют размер 16×16.
Служебная чёрная текстура 1×1 создаётся в памяти функцией `graphics::createBlackTexture()`;
файл `black.png` не нужен.
Для albedo/emissive используется sRGB, для specular — линейный UNORM.
В приложении цвет освещения вычисляется в линейном пространстве.
Сэмплер: NEAREST, повторение по U/V, один mip-уровень.

Источники файлов:

- [Камень](https://raw.githubusercontent.com/InventivetalentDev/minecraft-assets/1.21.4/assets/minecraft/textures/block/stone.png).
- [Алмазный блок](https://raw.githubusercontent.com/InventivetalentDev/minecraft-assets/1.21.4/assets/minecraft/textures/block/diamond_block.png).
- [Светокамень](https://raw.githubusercontent.com/InventivetalentDev/minecraft-assets/1.21.4/assets/minecraft/textures/block/glowstone.png).

Исходные игровые изображения принадлежат Mojang/Microsoft. Скачаны для учебной демонстрации.
Для запуска нужны только три PNG в `textures/minecraft/`. Прежние процедурные изображения и генератор не используются.

Список файлов материалов задаётся в `source/materials.cpp`.
Можно заменить PNG своими картинками; после перезапуска они загрузятся без перекомпиляции.
