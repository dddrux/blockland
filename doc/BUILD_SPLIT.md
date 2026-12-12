# Dependências entre os .inc (gerado por tools/deps.py — não editar à mão)

154 arquivos .inc, 41972 linhas. Aproximação por identificadores (pode errar para nomes comuns).

## Camada 0: não dependem de nenhum outro .inc (11 arquivos, 5997 linhas) — candidatos a lib/.cpp independente

- `platform/vk_frag.inc` (3724 linhas)
- `platform/vk_vert.inc` (1665 linhas)
- `world/blockshape.inc` (189 linhas)
- `modules/monitor/web/http.inc` (107 linhas)
- `game/crafting.inc` (81 linhas)
- `core/keybinds.inc` (80 linhas)
- `core/jobpool.inc` (48 linhas)
- `core/frustum.inc` (34 linhas)
- `core/core_noise.inc` (26 linhas)
- `pack/tilecache.inc` (26 linhas)
- `modules/modules_list.inc` (17 linhas)

## Camada 1: dependem só das camadas anteriores (14 arquivos, 1431 linhas)

- `core/logger.inc` (228; usa 1)
- `pack/mcpack.inc` (197; usa 1)
- `core/vorbis.inc` (189; usa 1)
- `modules/monitor/web/jpeg.inc` (123; usa 1)
- `ui/font.inc` (112; usa 1)
- `modules/jvm/jvm_class.inc` (107; usa 1)
- `world/biome_light.inc` (93; usa 1)
- `pack/pk112.inc` (83; usa 1)
- `core/discord.inc` (75; usa 1)
- `core/gif.inc` (73; usa 1)
- `core/memstat.inc` (47; usa 1)
- `modules/monitor/web/img.inc` (42; usa 1)
- `modules/jvm/jvm_zip.inc` (36; usa 1)
- `core/keymap.inc` (26; usa 1)

## Camada 2: dependem só das camadas anteriores (6 arquivos, 1191 linhas)

- `pack/ptbr.inc` (729; usa 1)
- `world/potions.inc` (122; usa 2)
- `modules/monitor/web/html.inc` (112; usa 2)
- `platform/android.inc` (100; usa 2)
- `modules/jvm/jvm_vm.inc` (80; usa 1)
- `pack/item_data.inc` (48; usa 1)

## Camada 3: dependem só das camadas anteriores (3 arquivos, 445 linhas)

- `modules/jvm/jvm_exec.inc` (212; usa 3)
- `modules/monitor/web/css.inc` (189; usa 2)
- `modules/jvm/jvm_indy.inc` (44; usa 3)

## Camadas 4+ (3 arquivos) e ciclos (117 arquivos em ciclo): o núcleo do jogo, acoplado

## Mais usados (quem mais depende deles — o "miolo" que trava a quebra)

- `modules/monitor/web/http.inc`: usado por 108 arquivos
- `world/world.inc`: usado por 67 arquivos
- `ui/inventory_ui.inc`: usado por 59 arquivos
- `game/physics.inc`: usado por 49 arquivos
- `net/net.inc`: usado por 48 arquivos
- `world/biome_light.inc`: usado por 38 arquivos
- `game/survival.inc`: usado por 35 arquivos
- `render/renderer.inc`: usado por 33 arquivos
- `mobs/mobs.inc`: usado por 29 arquivos
- `game/drops.inc`: usado por 28 arquivos
- `world/blockshape.inc`: usado por 27 arquivos
- `render/shadows.inc`: usado por 20 arquivos
- `core/core_noise.inc`: usado por 19 arquivos
- `world/terrain112.inc`: usado por 19 arquivos
- `ui/font.inc`: usado por 18 arquivos
