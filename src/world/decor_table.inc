// decor_table.inc - GERADO por tools/gen_decor_table.py a partir de referencia/.../world/biome/*.java (1.12.2). NAO EDITAR A MAO.
// Uma linha por bioma registrado (id do Minecraft). Campos = BiomeDecorator.*PerChunk apos os construtores (inclui super e if/else por tipo).
// kind: 0 = BiomeDecorator padrao, 1 = Hell, 2 = End, 3 = Void (decorador proprio: ignorar os numeros).
// Classes com decorate() proprio (features extras alem destes numeros): BiomeDesert, BiomeForest, BiomeHills, BiomeJungle, BiomePlains, BiomeSavanna, BiomeSavannaMutated, BiomeSnow, BiomeSwamp, BiomeTaiga.
#ifndef BL_DECOR_TABLE_INC
#define BL_DECOR_TABLE_INC
struct DecorRow { int id; const char* name; int kind; int trees; float extraTree; int flowers, grass, deadBush, waterlily, mushrooms, reeds, cacti, bigMush, sand, gravel, clay; };
static const DecorRow DECOR_TABLE[] = {
    {0, "ocean", 0, 0, 0.10f, 2, 1, 0, 0, 0, 0, 0, 0, 3, 1, 1},   // BiomeOcean
    {1, "plains", 0, 0, 0.05f, 4, 10, 0, 0, 0, 0, 0, 0, 3, 1, 1},   // BiomePlains
    {2, "desert", 0, -999, 0.10f, 2, 1, 2, 0, 0, 50, 10, 0, 3, 1, 1},   // BiomeDesert
    {3, "extreme_hills", 0, 0, 0.10f, 2, 1, 0, 0, 0, 0, 0, 0, 3, 1, 1},   // BiomeHills
    {4, "forest", 0, 10, 0.10f, 2, 2, 0, 0, 0, 0, 0, 0, 3, 1, 1},   // BiomeForest
    {5, "taiga", 0, 10, 0.10f, 2, 1, 0, 0, 1, 0, 0, 0, 3, 1, 1},   // BiomeTaiga
    {6, "swampland", 0, 2, 0.10f, 1, 5, 1, 4, 8, 10, 0, 0, 0, 0, 1},   // BiomeSwamp
    {7, "river", 0, 0, 0.10f, 2, 1, 0, 0, 0, 0, 0, 0, 3, 1, 1},   // BiomeRiver
    {8, "hell", 1, 0, 0.10f, 2, 1, 0, 0, 0, 0, 0, 0, 3, 1, 1},   // BiomeHell
    {9, "sky", 2, 0, 0.10f, 2, 1, 0, 0, 0, 0, 0, 0, 3, 1, 1},   // BiomeEnd
    {10, "frozen_ocean", 0, 0, 0.10f, 2, 1, 0, 0, 0, 0, 0, 0, 3, 1, 1},   // BiomeOcean
    {11, "frozen_river", 0, 0, 0.10f, 2, 1, 0, 0, 0, 0, 0, 0, 3, 1, 1},   // BiomeRiver
    {12, "ice_flats", 0, 0, 0.10f, 2, 1, 0, 0, 0, 0, 0, 0, 3, 1, 1},   // BiomeSnow
    {13, "ice_mountains", 0, 0, 0.10f, 2, 1, 0, 0, 0, 0, 0, 0, 3, 1, 1},   // BiomeSnow
    {14, "mushroom_island", 0, -100, 0.10f, -100, -100, 0, 0, 1, 0, 0, 1, 3, 1, 1},   // BiomeMushroomIsland
    {15, "mushroom_island_shore", 0, -100, 0.10f, -100, -100, 0, 0, 1, 0, 0, 1, 3, 1, 1},   // BiomeMushroomIsland
    {16, "beaches", 0, -999, 0.10f, 2, 1, 0, 0, 0, 0, 0, 0, 3, 1, 1},   // BiomeBeach
    {17, "desert_hills", 0, -999, 0.10f, 2, 1, 2, 0, 0, 50, 10, 0, 3, 1, 1},   // BiomeDesert
    {18, "forest_hills", 0, 10, 0.10f, 2, 2, 0, 0, 0, 0, 0, 0, 3, 1, 1},   // BiomeForest
    {19, "taiga_hills", 0, 10, 0.10f, 2, 1, 0, 0, 1, 0, 0, 0, 3, 1, 1},   // BiomeTaiga
    {20, "smaller_extreme_hills", 0, 3, 0.10f, 2, 1, 0, 0, 0, 0, 0, 0, 3, 1, 1},   // BiomeHills
    {21, "jungle", 0, 50, 0.10f, 4, 25, 0, 0, 0, 0, 0, 0, 3, 1, 1},   // BiomeJungle
    {22, "jungle_hills", 0, 50, 0.10f, 4, 25, 0, 0, 0, 0, 0, 0, 3, 1, 1},   // BiomeJungle
    {23, "jungle_edge", 0, 2, 0.10f, 4, 25, 0, 0, 0, 0, 0, 0, 3, 1, 1},   // BiomeJungle
    {24, "deep_ocean", 0, 0, 0.10f, 2, 1, 0, 0, 0, 0, 0, 0, 3, 1, 1},   // BiomeOcean
    {25, "stone_beach", 0, -999, 0.10f, 2, 1, 0, 0, 0, 0, 0, 0, 3, 1, 1},   // BiomeStoneBeach
    {26, "cold_beach", 0, -999, 0.10f, 2, 1, 0, 0, 0, 0, 0, 0, 3, 1, 1},   // BiomeBeach
    {27, "birch_forest", 0, 10, 0.10f, 2, 2, 0, 0, 0, 0, 0, 0, 3, 1, 1},   // BiomeForest
    {28, "birch_forest_hills", 0, 10, 0.10f, 2, 2, 0, 0, 0, 0, 0, 0, 3, 1, 1},   // BiomeForest
    {29, "roofed_forest", 0, -999, 0.10f, 2, 2, 0, 0, 0, 0, 0, 0, 3, 1, 1},   // BiomeForest
    {30, "taiga_cold", 0, 10, 0.10f, 2, 1, 0, 0, 1, 0, 0, 0, 3, 1, 1},   // BiomeTaiga
    {31, "taiga_cold_hills", 0, 10, 0.10f, 2, 1, 0, 0, 1, 0, 0, 0, 3, 1, 1},   // BiomeTaiga
    {32, "redwood_taiga", 0, 10, 0.10f, 2, 7, 1, 0, 3, 0, 0, 0, 3, 1, 1},   // BiomeTaiga
    {33, "redwood_taiga_hills", 0, 10, 0.10f, 2, 7, 1, 0, 3, 0, 0, 0, 3, 1, 1},   // BiomeTaiga
    {34, "extreme_hills_with_trees", 0, 3, 0.10f, 2, 1, 0, 0, 0, 0, 0, 0, 3, 1, 1},   // BiomeHills
    {35, "savanna", 0, 1, 0.10f, 4, 20, 0, 0, 0, 0, 0, 0, 3, 1, 1},   // BiomeSavanna
    {36, "savanna_rock", 0, 1, 0.10f, 4, 20, 0, 0, 0, 0, 0, 0, 3, 1, 1},   // BiomeSavanna
    {37, "mesa", 0, -999, 0.10f, 0, 1, 20, 0, 0, 3, 5, 0, 3, 1, 1},   // BiomeMesa
    {38, "mesa_rock", 0, 5, 0.10f, 0, 1, 20, 0, 0, 3, 5, 0, 3, 1, 1},   // BiomeMesa
    {39, "mesa_clear_rock", 0, -999, 0.10f, 0, 1, 20, 0, 0, 3, 5, 0, 3, 1, 1},   // BiomeMesa
    {127, "void", 3, 0, 0.10f, 2, 1, 0, 0, 0, 0, 0, 0, 3, 1, 1},   // BiomeVoid
    {129, "mutated_plains", 0, 0, 0.05f, 4, 10, 0, 0, 0, 0, 0, 0, 3, 1, 1},   // BiomePlains
    {130, "mutated_desert", 0, -999, 0.10f, 2, 1, 2, 0, 0, 50, 10, 0, 3, 1, 1},   // BiomeDesert
    {131, "mutated_extreme_hills", 0, 0, 0.10f, 2, 1, 0, 0, 0, 0, 0, 0, 3, 1, 1},   // BiomeHills
    {132, "mutated_forest", 0, 6, 0.10f, 100, 1, 0, 0, 0, 0, 0, 0, 3, 1, 1},   // BiomeForest
    {133, "mutated_taiga", 0, 10, 0.10f, 2, 1, 0, 0, 1, 0, 0, 0, 3, 1, 1},   // BiomeTaiga
    {134, "mutated_swampland", 0, 2, 0.10f, 1, 5, 1, 4, 8, 10, 0, 0, 0, 0, 1},   // BiomeSwamp
    {140, "mutated_ice_flats", 0, 0, 0.10f, 2, 1, 0, 0, 0, 0, 0, 0, 3, 1, 1},   // BiomeSnow
    {149, "mutated_jungle", 0, 50, 0.10f, 4, 25, 0, 0, 0, 0, 0, 0, 3, 1, 1},   // BiomeJungle
    {151, "mutated_jungle_edge", 0, 2, 0.10f, 4, 25, 0, 0, 0, 0, 0, 0, 3, 1, 1},   // BiomeJungle
    {155, "mutated_birch_forest", 0, 10, 0.10f, 2, 2, 0, 0, 0, 0, 0, 0, 3, 1, 1},   // BiomeForestMutated
    {156, "mutated_birch_forest_hills", 0, 10, 0.10f, 2, 2, 0, 0, 0, 0, 0, 0, 3, 1, 1},   // BiomeForestMutated
    {157, "mutated_roofed_forest", 0, -999, 0.10f, 2, 2, 0, 0, 0, 0, 0, 0, 3, 1, 1},   // BiomeForest
    {158, "mutated_taiga_cold", 0, 10, 0.10f, 2, 1, 0, 0, 1, 0, 0, 0, 3, 1, 1},   // BiomeTaiga
    {160, "mutated_redwood_taiga", 0, 10, 0.10f, 2, 7, 1, 0, 3, 0, 0, 0, 3, 1, 1},   // BiomeTaiga
    {161, "mutated_redwood_taiga_hills", 0, 10, 0.10f, 2, 7, 1, 0, 3, 0, 0, 0, 3, 1, 1},   // BiomeTaiga
    {162, "mutated_extreme_hills_with_trees", 0, 0, 0.10f, 2, 1, 0, 0, 0, 0, 0, 0, 3, 1, 1},   // BiomeHills
    {163, "mutated_savanna", 0, 2, 0.10f, 2, 5, 0, 0, 0, 0, 0, 0, 3, 1, 1},   // BiomeSavannaMutated
    {164, "mutated_savanna_rock", 0, 2, 0.10f, 2, 5, 0, 0, 0, 0, 0, 0, 3, 1, 1},   // BiomeSavannaMutated
    {165, "mutated_mesa", 0, -999, 0.10f, 0, 1, 20, 0, 0, 3, 5, 0, 3, 1, 1},   // BiomeMesa
    {166, "mutated_mesa_rock", 0, 5, 0.10f, 0, 1, 20, 0, 0, 3, 5, 0, 3, 1, 1},   // BiomeMesa
    {167, "mutated_mesa_clear_rock", 0, -999, 0.10f, 0, 1, 20, 0, 0, 3, 5, 0, 3, 1, 1},   // BiomeMesa
};
static const int DECOR_N = (int)(sizeof(DECOR_TABLE) / sizeof(DECOR_TABLE[0]));
static const DecorRow* decorRow(int mcId) { for (int i = 0; i < DECOR_N; i++) if (DECOR_TABLE[i].id == mcId) return &DECOR_TABLE[i]; return nullptr; }
#endif
