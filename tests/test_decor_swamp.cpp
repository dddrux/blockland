// test_decor_swamp (patchDecor.1): BiomeSwamp zera sandPatchesPerChunk/gravelPatchesPerChunk: sem discos de areia/cascalho no pantano; outros biomes inalterados. Rodar: tools/t.sh decor_swamp
#include <unistd.h>
#define main game_main
#include "../src/main.cpp"
#undef main
void* SDL_GL_GetProcAddress(const char*) { return nullptr; }
Uint32 SDL_GetTicks() { static Uint32 t = 0; return t += 7; }
static int fails = 0, checks = 0;
#define CHECK(c) do { ++checks; if (!(c)) { ++fails; printf("  FALHOU linha %d: %s\n", __LINE__, #c); } } while (0)
static int regionCount(int cx, int cz, bool oldDisks, int seed) {
    resetWorldData(); WORLD_SEED = (uint32_t)seed; g112.ready = false; gDbgOldDisks = oldDisks;
    for (int dz = -3; dz <= 3; dz++) for (int dx = -3; dx <= 3; dx++) gen(cx + dx, cz + dz);
    int n = 0;
    for (int dz = -2; dz <= 2; dz++) for (int dx = -2; dx <= 2; dx++) if (Chunk* c = getC(cx + dx, cz + dz)) for (int i = 0; i < CW * CH * CW; i++) n += (c->b[i] == SAND || c->b[i] == GRAVEL);
    return n;
}
static bool anySwamp(int cx, int cz) { for (int dz = -4; dz <= 4; dz++) for (int dx = -4; dx <= 4; dx++) if (biomeAt((float)((cx + dx) * 16 + 16), (float)((cz + dz) * 16 + 16)) == B_SWAMP) return true; return false; }
int main() {
    const int seed = 1;
    WORLD_SEED = (uint32_t)seed; g112.ready = false; gGLEnsure();
    int scx = -22, scz = -60;   // chunk de pantano da seed 1 (achado por test_swamp)
    int ctrlx = 0, ctrlz = 0; for (; ctrlx < 400; ctrlx += 9) if (!anySwamp(ctrlx, ctrlz)) break;
    printf("[pantano]\n");
    const int oldS = regionCount(scx, scz, true, seed), newS = regionCount(scx, scz, false, seed);
    printf("  pantano (%d,%d): areia+cascalho antes %d | depois %d\n", scx, scz, oldS, newS);
    CHECK(newS < oldS);
    printf("[controle]\n");
    CHECK(!anySwamp(ctrlx, ctrlz));
    const int oldC = regionCount(ctrlx, ctrlz, true, seed), newC = regionCount(ctrlx, ctrlz, false, seed);
    printf("  controle (%d,%d): antes %d | depois %d\n", ctrlx, ctrlz, oldC, newC);
    CHECK(oldC == newC);
    printf("\n%d verificacoes, %d falhas\n", checks, fails); return fails ? 1 : 0;
}
