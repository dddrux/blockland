// test_decor_table (F3.3): src/world/decor_table.inc (gerado de referencia/.../biome/*.java) bate com os valores conhecidos do BiomeDecorator da 1.12.2.
// Standalone (nao inclui o jogo): compila em ~1 s. Rodar: tools/t.sh decor_table
#include <cstdio>
#include <cstdlib>
#include "../src/world/decor_table.inc"
static int fails = 0, checks = 0;
#define CHECK(c) do { ++checks; if (!(c)) { ++fails; printf("  FALHOU linha %d: %s\n", __LINE__, #c); } } while (0)
// id, trees, extraTree, flowers, grass, deadBush, waterlily, mushrooms, reeds, cacti, bigMush, sand, gravel, clay
static bool is(int id, int tr, float ex, int fl, int gr, int db, int wl, int mu, int re, int ca, int bm, int sa, int gv, int cl) {
    const DecorRow* r = decorRow(id); if (!r) { printf("  bioma %d ausente\n", id); return false; }
    const bool ok = r->trees == tr && r->extraTree == ex && r->flowers == fl && r->grass == gr && r->deadBush == db && r->waterlily == wl && r->mushrooms == mu && r->reeds == re && r->cacti == ca && r->bigMush == bm && r->sand == sa && r->gravel == gv && r->clay == cl;
    if (!ok) printf("  bioma %d (%s): obtido trees=%d ex=%.2f fl=%d gr=%d db=%d wl=%d mu=%d re=%d ca=%d bm=%d sa=%d gv=%d cl=%d\n", id, r->name, r->trees, r->extraTree, r->flowers, r->grass, r->deadBush, r->waterlily, r->mushrooms, r->reeds, r->cacti, r->bigMush, r->sand, r->gravel, r->clay);
    return ok;
}
int main() {
    CHECK(DECOR_N == 62);   // 40 base (0-39) + void + 21 mutados
    CHECK(decorRow(128) == nullptr && decorRow(999) == nullptr);
    //                 tr  ex    fl gr  db wl mu  re ca bm sa gv cl
    CHECK(is(1,   0, .05f, 4, 10, 0, 0, 0,  0, 0, 0, 3, 1, 1));   // plains
    CHECK(is(129, 0, .05f, 4, 10, 0, 0, 0,  0, 0, 0, 3, 1, 1));   // sunflower plains
    CHECK(is(2,  -999, .1f, 2, 1, 2, 0, 0, 50, 10, 0, 3, 1, 1));  // desert
    CHECK(is(4,  10, .1f, 2, 2, 0, 0, 0,  0, 0, 0, 3, 1, 1));     // forest
    CHECK(is(132, 6, .1f, 100, 1, 0, 0, 0, 0, 0, 0, 3, 1, 1));    // flower forest
    CHECK(is(29, -999, .1f, 2, 2, 0, 0, 0, 0, 0, 0, 3, 1, 1));    // roofed forest (decorate() proprio)
    CHECK(is(5,  10, .1f, 2, 1, 0, 0, 1,  0, 0, 0, 3, 1, 1));     // taiga
    CHECK(is(32, 10, .1f, 2, 7, 1, 0, 3,  0, 0, 0, 3, 1, 1));     // mega taiga
    CHECK(is(6,   2, .1f, 1, 5, 1, 4, 8, 10, 0, 0, 0, 0, 1));     // swamp: sand 0, gravel 0
    CHECK(is(134, 2, .1f, 1, 5, 1, 4, 8, 10, 0, 0, 0, 0, 1));     // swamp M
    CHECK(is(21, 50, .1f, 4, 25, 0, 0, 0, 0, 0, 0, 3, 1, 1));     // jungle
    CHECK(is(23,  2, .1f, 4, 25, 0, 0, 0, 0, 0, 0, 3, 1, 1));     // jungle edge
    CHECK(is(35,  1, .1f, 4, 20, 0, 0, 0, 0, 0, 0, 3, 1, 1));     // savanna
    CHECK(is(163, 2, .1f, 2, 5, 0, 0, 0,  0, 0, 0, 3, 1, 1));     // savanna M
    CHECK(is(37, -999, .1f, 0, 1, 20, 0, 0, 3, 5, 0, 3, 1, 1));   // mesa
    CHECK(is(38,  5, .1f, 0, 1, 20, 0, 0, 3, 5, 0, 3, 1, 1));     // mesa plateau F (arvores)
    CHECK(is(34,  3, .1f, 2, 1, 0, 0, 0,  0, 0, 0, 3, 1, 1));     // extreme hills+ (trees 3)
    CHECK(is(3,   0, .1f, 2, 1, 0, 0, 0,  0, 0, 0, 3, 1, 1));     // extreme hills
    CHECK(is(14, -100, .1f, -100, -100, 0, 0, 1, 0, 0, 1, 3, 1, 1)); // mushroom island
    CHECK(is(16, -999, .1f, 2, 1, 0, 0, 0,  0, 0, 0, 3, 1, 1));   // beach
    CHECK(is(12,  0, .1f, 2, 1, 0, 0, 0,  0, 0, 0, 3, 1, 1));     // ice plains
    CHECK(decorRow(8)->kind == 1 && decorRow(9)->kind == 2 && decorRow(127)->kind == 3 && decorRow(1)->kind == 0);
    int overworldSand0 = 0; for (int i = 0; i < DECOR_N; i++) overworldSand0 += (DECOR_TABLE[i].sand == 0);
    CHECK(overworldSand0 == 2);   // so o pantano (6) e o pantano M (134) zeram areia: bate com o patchDecor.1
    printf("decor_table: %d verificacoes, %d falhas\n", checks, fails); return fails ? 1 : 0;
}
