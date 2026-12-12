// test_sugarcane: cana-de-acucar (gReedId) cresce ate 3 blocos no random tick, topo livre (patchSugarCane.1).
#include <unistd.h>
#define main game_main
#include "../src/main.cpp"
#undef main
void* SDL_GL_GetProcAddress(const char*) { return nullptr; }
static int fails = 0, checks = 0;
#define CHECK(c) do { ++checks; if (!(c)) { ++fails; printf("  FALHOU linha %d: %s\n", __LINE__, #c); } } while (0)
int main() {
    gReedId = PK0 + 7;   // stub: simula pack com reeds no slot 7 (como test_cactusgrow faz para o cacto)
    const int AY = 200; const int RD = gReedId;
    for (int cz = -1; cz <= 1; cz++) for (int cx = -1; cx <= 1; cx++) if (!getC(cx, cz)) gen(cx, cz);
    Phys P; memset(&P, 0, sizeof P); P.x = 2.5; P.y = AY + 1; P.z = 2.5; gPvpP = &P;
    for (int z = -34; z < 40; z++) for (int x = -34; x < 40; x++) for (int y = AY - 1; y < AY + 6; y++) setB(x, y, z, y == AY - 1 ? DIRT : AIR);
    // base com agua adjacente nao e exigida na simplificacao; base solida (DIRT) basta
    setBM(2, AY, 2, RD, 0);
    for (int t = 0; t < 400000 && getB(2, AY + 2, 2) != RD; t++) cropRandomTick();
    CHECK(getB(2, AY + 1, 2) == RD); CHECK(getB(2, AY + 2, 2) == RD);   // cresceu ate 3 de altura
    for (int t = 0; t < 200000; t++) cropRandomTick();
    CHECK(getB(2, AY + 3, 2) == AIR);   // nunca passa de 3
    // topo bloqueado: nao cresce
    setB(2, AY + 1, 2, AIR); setB(2, AY + 2, 2, AIR); setBM(2, AY, 2, RD, 0); setB(2, AY + 1, 2, STONE);
    for (int t = 0; t < 100000; t++) cropRandomTick();
    CHECK(getB(2, AY + 1, 2) == STONE);
    printf("test_sugarcane: %d verificacoes, %d falhas\n", checks, fails); return fails ? 1 : 0;
}