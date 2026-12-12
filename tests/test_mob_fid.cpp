// test_mob_fid (F4.0): tamanho/velocidade dos mobs de terra = 1.12.2 (valores de tools/mob_audit.py, lidos de referencia/.../entity/**). Rodar: tools/t.sh mob_fid
#include <unistd.h>
#define main game_main
#include "../src/main.cpp"
#undef main
void* SDL_GL_GetProcAddress(const char*) { return nullptr; }
Uint32 SDL_GetTicks() { static Uint32 t = 0; return t += 7; }
static int fails = 0, checks = 0;
#define CHECK(c) do { ++checks; if (!(c)) { ++fails; printf("  FALHOU linha %d: %s\n", __LINE__, #c); } } while (0)
static int idx(const char* n) { for (int i = 0; i < M_N; i++) if (!strcmp(MD[i].nome, n)) return i; return -1; }
static bool eq(float a, float b) { return fabsf(a - b) < 0.005f; }
int main() {
    for (const char* n : {"vaca", "vaca-cogumelo"}) { const int i = idx(n); CHECK(i >= 0 && eq(MD[i].w, .9f) && eq(MD[i].h, 1.4f)); }
    for (const char* n : {"aldeao", "fazendeiro", "bibliotecario", "clerigo", "ferreiro", "acougueiro"}) { const int i = idx(n); CHECK(i >= 0 && eq(MD[i].w, .6f) && eq(MD[i].h, 1.95f)); }
    { const int i = idx("lula"); CHECK(i >= 0 && eq(MD[i].w, .8f) && eq(MD[i].h, .8f)); }
    CHECK(eq(MD[idx("vindicador")].spd, .35f) && eq(MD[idx("evocador")].spd, .5f) && eq(MD[idx("ilusionista")].spd, .5f));
    CHECK(eq(MD[idx("urso-polar")].spd, .25f) && eq(MD[idx("cavalo-zumbi")].spd, .2f) && eq(MD[idx("cavalo-esqueleto")].spd, .2f));
    CHECK(eq(MD[idx("porco")].w, .9f) && eq(MD[idx("porco")].h, .9f) && MD[idx("porco")].hp == 10 && eq(MD[idx("porco")].spd, .25f));   // controle: ja estavam certos
    CHECK(eq(MD[idx("zumbi")].h, 1.95f) && eq(MD[idx("creeper")].h, 1.7f) && MD[idx("enderman")].hp == 40);
    printf("\n%d verificacoes, %d falhas\n", checks, fails); return fails ? 1 : 0;
}
