// test_swamp (patchTerrain.12, F3.1): BiomeSwamp.genTerrainBlocks do 1.12.2: com GRASS_COLOR_NOISE(x*.25, z*.25) > 0 o topo em y=62 vira agua. Rodar: tools/t.sh swamp
#include <unistd.h>
#define main game_main
#include "../src/main.cpp"
#undef main
void* SDL_GL_GetProcAddress(const char*) { return nullptr; }
Uint32 SDL_GetTicks() { static Uint32 t = 0; return t += 7; }
static int fails = 0, checks = 0;
#define CHECK(c) do { ++checks; if (!(c)) { ++fails; printf("  FALHOU linha %d: %s\n", __LINE__, #c); } } while (0)
int main() {
    printf("[ruido]\n");
    const SimplexImp& gn = mcBiomeNoise(0); const SimplexImp& tn = mcBiomeNoise(1);
    CHECK(gn.value(3.25, -7.5) == gn.value(3.25, -7.5) && gn.value(3.25, -7.5) != tn.value(3.25, -7.5));   // dois ruidos distintos (sementes 2345 e 1234), deterministicos
    double mn = 9, mx = -9; int pos = 0, tot = 0; for (int x = -200; x < 200; x += 3) for (int z = -200; z < 200; z += 3) { const double v = gn.value(x * 0.25, z * 0.25); mn = std::min(mn, v); mx = std::max(mx, v); pos += v > 0; tot++; }
    CHECK(mn >= -1.05 && mx <= 1.05 && mn < -0.5 && mx > 0.5); CHECK(pos > tot / 4 && pos < tot * 3 / 4);   // faixa do simplex e cerca de metade positivo
    printf("[pantano]\n");
    int foundSeed = -1, fcx = 0, fcz = 0;
    for (int seed = 1; seed <= 40 && foundSeed < 0; seed++) {
        WORLD_SEED = (uint32_t)seed; g112.ready = false; gGLEnsure();
        for (int cz = -60; cz <= 60 && foundSeed < 0; cz += 2) for (int cx = -60; cx <= 60; cx += 2) {
            const std::vector<int> v = gGL.get(gGL.vor, cx * 16, cz * 16, 16, 16); int n = 0; for (int id : v) n += (id % 128) == 6;
            if (n >= 200) { foundSeed = seed; fcx = cx; fcz = cz; break; }
        }
    }
    CHECK(foundSeed > 0); printf("  chunk de pantano: seed %d chunk (%d,%d)\n", foundSeed, fcx, fcz);
    if (foundSeed > 0) {
        WORLD_SEED = (uint32_t)foundSeed; g112.ready = false;
        std::vector<BT> B((size_t)CW * CH * CW); uint8_t bio[256]; int top[256]; Terr112State S; terrain112A(fcx, fcz, S); terrain112B(fcx, fcz, B.data(), bio, top, S);
        int patched = 0, unpatchedLand = 0, bad = 0;
        for (int i = 0; i < 16; i++) for (int j = 0; j < 16; j++) {   // i = x do mundo, j = z do mundo; no primer: px = j, pz = i (quirk do Java)
            if ((S.vox[j + i * 16] % 128) != 6) continue;
            const double d0 = gn.value((double)(fcx * 16 + i) * 0.25, (double)(fcz * 16 + j) * 0.25);
            const int tp = top[i * 16 + j];   // topOut[pz*16+px]
            const BT b62 = B[(62 * CW + i) * CW + j];
            if (d0 > 0.0 && tp <= 62) { patched++; if (b62 != WATER) bad++; }
            if (d0 <= 0.0 && tp == 62) unpatchedLand++;
        }
        printf("  colunas com poça: %d | terra firme em y=62 sem poça: %d | falhas: %d\n", patched, unpatchedLand, bad);
        CHECK(patched > 0); CHECK(bad == 0);
    }
    printf("\n%d verificacoes, %d falhas\n", checks, fails); return fails ? 1 : 0;
}
