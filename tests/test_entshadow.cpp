// teste headless da sombra projetada (entshadow_math.inc): comprimento, direcao, penumbra, mascara fechada
#include <cstdio>
#include <cstdlib>
#include <vector>
#include "../src/render/entshadow_math.inc"
static int fails = 0;
#define CHECK(c, ...) do { if (!(c)) { printf("FALHOU: " __VA_ARGS__); printf("\n"); fails++; } } while (0)
struct Res { float minx, maxx, minz, maxz; int cnt; };
static Res run(float s, float yaw, float limb, float amp, bool print, float baseH = 0.f) {
    EsBoxP b[8]; const int n = esBiped(b, limb, amp, 0.f, 0.f, false);
    EsXf f{.9375f / 16.f, yaw, 0.f, 0.f, 0.f, baseH, s}; EsHull hs[8]; int nh = 0;
    for (int i = 0; i < n; i++) if (esProjectBox(b[i], f, hs[nh])) nh++;
    float mnx = 1e9f, mxx = -1e9f, mnz = 1e9f, mxz = -1e9f;
    for (int i = 0; i < nh; i++) for (int k = 0; k < hs[i].n; k++) { mnx = std::min(mnx, hs[i].x[k]); mxx = std::max(mxx, hs[i].x[k]); mnz = std::min(mnz, hs[i].z[k]); mxz = std::max(mxz, hs[i].z[k]); }
    const float pad = .3f, x0 = mnx - pad, z0 = mnz - pad, wx = (mxx - mnx + 2 * pad) / ES_T, wz = (mxz - mnz + 2 * pad) / ES_T;
    std::vector<uint8_t> t(ES_T * ES_T, 0); for (int i = 0; i < nh; i++) esRasterHull(hs[i], t.data(), x0, z0, wx, wz);
    Res r{1e9f, -1e9f, 1e9f, -1e9f, 0};
    for (int j = 0; j < ES_T; j++) for (int i = 0; i < ES_T; i++) if (t[j * ES_T + i] > 127) { r.cnt++; const float x = x0 + (i + .5f) * wx, z = z0 + (j + .5f) * wz; r.minx = std::min(r.minx, x); r.maxx = std::max(r.maxx, x); r.minz = std::min(r.minz, z); r.maxz = std::max(r.maxz, z); }
    for (int j = 0; j < ES_T; j++) for (int i = 0; i < 2; i++) { CHECK(t[j * ES_T + i] == 0 && t[i * ES_T + j] == 0 && t[j * ES_T + ES_T - 1 - i] == 0 && t[(ES_T - 1 - i) * ES_T + j] == 0, "borda da mascara suja"); }
    if (print) { for (int j = 0; j < ES_T; j += 2) { for (int i = 0; i < ES_T; i++) putchar(t[j * ES_T + i] > 200 ? '#' : t[j * ES_T + i] > 60 ? '+' : t[j * ES_T + i] > 0 ? '.' : ' '); putchar('\n'); } }
    return r;
}
int main() {
    // 1) sol a 90 graus (s = 0): sombra embaixo do corpo, largura ~ 0,9 (ombros+bracos 16 unid. * .9375/16)
    Res a = run(0.f, 0.f, 0.f, 0.f, false);
    CHECK(fabsf(a.maxx - a.minx) > .75f && fabsf(a.maxx - a.minx) < 1.0f, "largura s=0: %.3f", a.maxx - a.minx);
    CHECK(fabsf(a.maxz - a.minz) < .55f, "profundidade s=0: %.3f", a.maxz - a.minz);
    // 2) sol a 45 graus (s = 1): a sombra cai para -x com ~ a altura do corpo (1,875)
    Res b = run(1.f, 0.f, 0.f, 0.f, true);
    CHECK(b.minx < -1.55f && b.minx > -2.1f, "alcance s=1: %.3f (esperado ~ -1.9)", b.minx);
    CHECK(b.maxx < .3f && b.maxx > .1f, "borda traseira s=1: %.3f", b.maxx);
    // 3) sol do outro lado: espelha
    Res c = run(-1.f, 0.f, 0.f, 0.f, false);
    CHECK(c.maxx > 1.55f && c.maxx < 2.1f, "alcance s=-1: %.3f", c.maxx);
    CHECK(fabsf(c.maxx + b.minx) < .12f, "simetria: %.3f %.3f", c.maxx, b.minx);
    // 4) girar o corpo 90 graus: a largura (ombros) passa para Z, o comprimento continua so em X
    Res d = run(1.f, 90.f, 0.f, 0.f, false);
    CHECK(fabsf(d.maxz - d.minz) > .7f, "yaw 90: largura em z %.3f", d.maxz - d.minz);
    // 5) andando (amp 1, fase 0): as pernas se abrem na sombra (mais comprida em z do que parado quando o corpo olha para o lado)
    Res e0 = run(0.f, 90.f, 0.f, 0.f, false), e1 = run(0.f, 90.f, 1.2f, 1.f, false);
    CHECK(e1.cnt != e0.cnt, "balanco das pernas nao muda a sombra");
    // 6) pulando (pes 2 blocos acima do chao): a sombra se afasta do corpo na direcao -x
    Res g = run(1.f, 0.f, 0.f, 0.f, false, 2.f);
    CHECK(g.minx < b.minx - 1.5f, "salto: %.3f vs %.3f", g.minx, b.minx);
    printf(fails ? "test_entshadow: %d falha(s)\n" : "test_entshadow: OK\n", fails); return fails ? 1 : 0;
}
