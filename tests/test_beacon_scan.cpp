// test_beacon_scan (patchPerf.12): feixe do sinalizador sem varrer o mundo todo a cada quadro (causa dos ~200 ms/quadro do latest.log).
// Cobre: predicado (sinalizador x cervejaria), descoberta amortizada, edicao (dirty), remocao imediata e custo por quadro. Rodar: tools/t.sh beacon_scan
#include <unistd.h>
#define main game_main
#include "../src/main.cpp"
#undef main
void* SDL_GL_GetProcAddress(const char*) { return nullptr; }
Uint32 SDL_GetTicks() { static Uint32 t = 0; return t += 7; }
static int fails = 0, checks = 0;
#define CHECK(c) do { ++checks; if (!(c)) { ++fails; printf("  FALHOU linha %d: %s\n", __LINE__, #c); } } while (0)
static std::vector<std::array<int, 3>> frame(int n = 1) { std::vector<std::array<int, 3>> o; for (int i = 0; i < n; i++) { o.clear(); beaconCollect(8, 8, 2, o); } return o; }
int main() {
    printf("[predicado]\n");
    CHECK(beaconIsBlock(XB_DECOR, 2) && beaconIsBlock(XB_DECOR, 2 | 8));
    CHECK(!beaconIsBlock(XB_DECOR, 6) && !beaconIsBlock(XB_DECOR, 3) && !beaconIsBlock(STONE, 2));   // 6 = cervejaria
    RAD = 2; W.clear(); savedC.clear(); savedM.clear(); getCReset(); gBeaconCache.clear();
    for (int dz = -2; dz <= 2; dz++) for (int dx = -2; dx <= 2; dx++) gen(dx, dz);
    Chunk* c0 = getC(0, 0); Chunk* c1 = getC(1, 0); CHECK(c0 && c1);
    for (Chunk* c : {c0, c1}) for (int i = 0; i < CW * CH * CW; i++) if (c->b[i] == XB_DECOR) c->b[i] = AIR;   // limpa decoracao do mundo gerado
    printf("[descoberta]\n");
    c0->b[idx(3, 70, 5)] = XB_DECOR; c0->m[idx(3, 70, 5)] = 2;     // sinalizador
    c0->b[idx(4, 70, 5)] = XB_DECOR; c0->m[idx(4, 70, 5)] = 6;     // cervejaria: nao e feixe
    gBeaconCache.clear(); auto r = frame(10);
    CHECK(r.size() == 1 && r[0] == (std::array<int, 3>{3, 70, 5}));
    printf("[edicao]\n");
    c1->b[idx(2, 80, 9)] = XB_DECOR; c1->m[idx(2, 80, 9)] = 2; c1->dirty = !c1->dirty;                 // novo sinalizador + chunk marcado como alterado
    r = frame(3); CHECK(r.size() == 2);
    c0->b[idx(3, 70, 5)] = AIR; r = frame(1); CHECK(r.size() == 1 && r[0] == (std::array<int, 3>{16 + 2, 80, 9}));   // remocao: some no mesmo quadro
    c1->b[idx(2, 80, 9)] = AIR; r = frame(1); CHECK(r.empty());
    printf("[custo]\n");
    gBeaconCache.clear(); frame(30);
    const double t0 = perfNow(); for (int i = 0; i < 200; i++) frame(1); const double perFrame = (perfNow() - t0) / 200.0;
    double tOld = perfNow(); int old = 0; for (int dz = -2; dz <= 2; dz++) for (int dx = -2; dx <= 2; dx++) { if (!getC(dx, dz)) continue;
        for (int z = 0; z < 16; z++) for (int x = 0; x < 16; x++) for (int y = 1; y < CH - 1; y++) { const int wx = dx * 16 + x, wz = dz * 16 + z; if (getB(wx, y, wz) == XB_DECOR && (getM(wx, y, wz) & 7) == 6) old++; } }
    tOld = perfNow() - tOld;
    printf("  custo por quadro: novo %.3f ms | varredura antiga (so 25 chunks) %.1f ms\n", perFrame, tOld);
    CHECK(perFrame < 2.0); CHECK(perFrame * 10.0 < tOld);
    printf("\n%d verificacoes, %d falhas\n", checks, fails); return fails ? 1 : 0;
}
