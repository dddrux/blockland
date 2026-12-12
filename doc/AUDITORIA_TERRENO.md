# Auditoria F3.1: terrain112.inc x ChunkGeneratorOverworld (1.12.2) — 2026-12-01
Comparação linha a linha com referencia/source/net/minecraft/world/gen/ChunkGeneratorOverworld.java e world/biome/*.java.
## Idêntico (conferido, NÃO mexer)
- JRng = java.util.Random; PerlinImp/OctNoise/SimplexImp/SurfNoise = NoiseGenerator*; sementes por chunk (341873128712 / 132897987541) iguais em Overworld/Nether/End.
- generateHeightmap: ruídos depth(200)/main(684.412/80,/160)/min/max, pesos 5x5 (10/sqrt(i²+j²+0.2)), f/f1, d7, d0, d1 (x4 abaixo), clampedLerp, decaimento acima de l1=29 — tudo igual (float/double como no Java).
- setBlocksInChunk: interpolação trilinear 4x8x4, pedra se > 0, água abaixo do nível do mar (63) — igual, inclusive orientação x/z.
- Biome.generateBiomeTerrain: bedrock rugoso (rand.nextInt(5)), run/k, topo/enchimento, cascalho abaixo de SEA-7-k, areia->arenito (rand.nextInt(4)+max(0,y-63)), e o "quirk" do Java de trocar x/z no primer (px=j, pz=i) — igual.
- Biomas com superfície própria já tratados: deserto/praia/stone beach, cogumelo, taiga (podzol/coarse), savana M, montanhas (cascalho/pedra), mesa (aproximado).
## Corrigido (patchTerrain.12)
- BiomeSwamp (6 e 134): poças de água em y=62 com GRASS_COLOR_NOISE(x*.25,z*.25) > 0 (antes: pântano sem poças). Novo mcBiomeNoise() = Biome.GRASS_COLOR_NOISE (Random 2345) e TEMPERATURE_NOISE (1234). test_swamp.
## Corrigido (patchDecor.1)
- populate: ordem e contagens de minério/areia/argila/cascalho conferidas com BiomeDecorator.genDecorations (areia 3, argila 1, cascalho 1, minérios na ordem do generateOres). Único bioma que muda isso é o Pântano (areia 0, cascalho 0): corrigido (antes tinha discos de areia/cascalho; teste: 8990 -> 5900 blocos na região, controle sem pântano idêntico).
## Lacunas conhecidas (próximos patches F3)
1. BiomeMesa.genTerrainBlocks e generateBands estão SIMPLIFICADOS (6 cores, sem o ruído de pilar/"hoodoo", sem camada de argila/terracota exata) -> F3.2.
2. populate() só está portado até minérios/discos/lagos/masmorras/nascentes. O resto NÃO é o do Java: árvores/flores/grama/cogumelos/cana/abóbora etc. usam hash2/vnoise em world.inc (patchTerrain.1, xbVeg) em vez de BiomeDecorator + WorldGen* com Random por chunk -> F3.3 (maior diferença visual com a 1.12.2).
3. Lírio d0<0.12 do pântano ainda vem do patchTerrain.1 (aproximado) — o terrain112B só devolve ids, sem meta.
4. Biomas: o jogo mapeia ids MC -> biomas do jogo (vbGame); vegetação/mobs por bioma usam o bioma do jogo, não o id exato do MC -> F3.2.
5. Cavernas/ravinas (MapGenCaves/Ravine), minérios, lagos, dungeons: auditar contra MapGen*/WorldGenMinable/WorldGenLakes/WorldGenDungeons.
6. Tabela por bioma do BiomeDecorator (trees/flowers/grass/deadBush/mushrooms/reeds/cacti/waterlily/bigMushrooms; ex.: deserto reeds 50 cacti 10, mesa deadBush 20, pântano reeds 10 mushrooms 8) ainda não existe no código. Plano F3.3: tools/gen_decor_table.py extrai os `this.decorator.X = V` de referencia/.../biome/*.java (com o contexto das condições), eu confiro à mão os casos condicionais (Forest/Taiga/Jungle/Hills/Mesa) e gero src/world/decor_table.inc.
