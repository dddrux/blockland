// test_probe (patchPerf.11): sondas finas do quadro: capacidade (48) e relatorio dos 3 trechos mais lentos (probeReport). Rodar: tools/t.sh probe
#include <unistd.h>
#define main game_main
#include "../src/main.cpp"
#undef main
void* SDL_GL_GetProcAddress(const char*) { return nullptr; }
Uint32 SDL_GetTicks(void) { return 0; }
static int fails = 0, checks = 0;
#define CHECK(c) do { ++checks; if (!(c)) { ++fails; printf("  FALHOU linha %d: %s\n", __LINE__, #c); } } while (0)
static std::string lastLog() { return gLogRingN ? std::string(gLogRing[(gLogRingN - 1) % 48]) : std::string(); }
static void setProbes(std::initializer_list<std::pair<const char*, double>> v) { gProbeN = 0; double t = 1000; for (auto& p : v) { t += p.second; gPrN[gProbeN] = p.first; gPrT[gProbeN++] = t; } }
int main() {
    printf("[capacidade]\n");
    gProbeN = 0; for (int i = 0; i < 60; i++) PROBE("x"); CHECK(gProbeN == 48);
    printf("[relatorio]\n");
    const unsigned n0 = gLogRingN;
    setProbes({{"inicio", 0}, {"a", 1}, {"b", 200}, {"c", 30}, {"d", 5}}); probeReport();
    std::string l = lastLog(); CHECK(gLogRingN == n0 + 1);
    CHECK(l.find("trecho mais lento: a -> b = 200 ms") != std::string::npos);
    CHECK(l.find("b -> c = 30 ms") != std::string::npos && l.find("c -> d = 5 ms") != std::string::npos);
    setProbes({{"inicio", 0}, {"a", 10}, {"b", 20}}); const unsigned n1 = gLogRingN; probeReport(); CHECK(gLogRingN == n1);   // quadro < 40 ms: sem log
    setProbes({{"inicio", 0}}); probeReport(); CHECK(gLogRingN == n1);                                                          // 1 sonda: nada
    setProbes({{"inicio", 0}, {"a", 90}, {"b", 1}}); probeReport(); l = lastLog();
    CHECK(l.find("inicio -> a = 90 ms") != std::string::npos && l.find("a -> b") == std::string::npos);                          // trechos < 2 ms nao entram no extra
    printf("\n%d verificacoes, %d falhas\n", checks, fails); return fails ? 1 : 0;
}
