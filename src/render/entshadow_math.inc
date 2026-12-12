// ================= sombra PROJETADA de mobs/jogadores: matematica pura (sem GL, sem jogo) =================
// Ideia: cada parte do corpo e uma caixa. Os 8 cantos de cada caixa sao girados (pose), levados ate a altura certa e PROJETADOS ao longo da
// direcao da luz sobre o plano do chao; o casco convexo dos 8 pontos e a silhueta da parte. As silhuetas sao rasterizadas (cobertura suave,
// penumbra cresce com a altura) numa mascara 64x64 por entidade. O desenho (entshadow.inc) cola essa mascara nos topos de bloco.
// Custo: so CPU (alguns poligonos por mob), zero shader => igual no PC, Vulkan e Android/GLES. Testado em tests/test_entshadow.cpp.
// O sol anda so no plano X-Y: a sombra se desloca so em X. s = lx/ly = deslocamento horizontal por bloco de altura (rumo A luz; a sombra cai para -s).
#include <cmath>
#include <cstdint>
#include <cstring>
#include <algorithm>
static const int ES_T = 64;   // mascara ES_T x ES_T texels por entidade
struct EsBoxP { float lo[3], hi[3]; float q[3]; float rx, ry, rz; int grp; };   // caixa local ao pivo (unid. de modelo), pivo q, rotacao (graus; ordem do jogo: X, depois Y, depois Z); grp 1 = tronco (agachar inclina)
struct EsXf { float unit, yawDeg, grpRx, grpPy, grpDy, baseH, s; };            // unit = blocos por unid. de modelo; baseH = altura dos pes sobre o plano da sombra
struct EsHull { float x[8], z[8]; int n = 0; float h = 0.f; };
static inline void esRot(float& x, float& y, float& z, float rx, float ry, float rz) {   // matriz Rz*Ry*Rx (como glRotatef Z, Y, X no jogo): X primeiro
    const float D = 0.017453292f;
    if (rx != 0.f) { const float c = cosf(rx * D), s = sinf(rx * D); const float ny = y * c - z * s, nz = y * s + z * c; y = ny; z = nz; }
    if (ry != 0.f) { const float c = cosf(ry * D), s = sinf(ry * D); const float nx = x * c + z * s, nz = -x * s + z * c; x = nx; z = nz; }
    if (rz != 0.f) { const float c = cosf(rz * D), s = sinf(rz * D); const float nx = x * c - y * s, ny = x * s + y * c; x = nx; y = ny; }
}
// casco convexo (cadeia monotona), saida anti-horaria em (x, z)
static int esHull2D(const float* px, const float* pz, int n, float* ox, float* oz) {
    int idx[8]; for (int i = 0; i < n; i++) idx[i] = i;
    std::sort(idx, idx + n, [&](int a, int b) { return px[a] < px[b] || (px[a] == px[b] && pz[a] < pz[b]); });
    int h[17], k = 0;
    auto cr = [&](int o, int a, int b) { return (px[a] - px[o]) * (pz[b] - pz[o]) - (pz[a] - pz[o]) * (px[b] - px[o]); };
    for (int i = 0; i < n; i++) { while (k >= 2 && cr(h[k - 2], h[k - 1], idx[i]) <= 1e-9f) k--; h[k++] = idx[i]; }
    for (int i = n - 2, t = k + 1; i >= 0; i--) { while (k >= t && cr(h[k - 2], h[k - 1], idx[i]) <= 1e-9f) k--; h[k++] = idx[i]; }
    k--; for (int i = 0; i < k; i++) { ox[i] = px[h[i]]; oz[i] = pz[h[i]]; }
    return k;
}
// projeta uma caixa; out.x/z em blocos relativos ao pe da entidade (plano da sombra), out.h = altura media dos cantos sobre o plano
static bool esProjectBox(const EsBoxP& b, const EsXf& f, EsHull& out) {
    float X[8], Z[8], hs = 0.f; const float ya = f.yawDeg * 0.017453292f, cy = cosf(ya), sy = sinf(ya);
    for (int i = 0; i < 8; i++) {
        float x = (i & 1) ? b.hi[0] : b.lo[0], y = (i & 2) ? b.hi[1] : b.lo[1], z = (i & 4) ? b.hi[2] : b.lo[2];
        esRot(x, y, z, b.rx, b.ry, b.rz); x += b.q[0]; y += b.q[1]; z += b.q[2]; x *= f.unit; y *= f.unit; z *= f.unit;
        if (b.grp == 1 && f.grpRx != 0.f) { y -= f.grpPy; esRot(x, y, z, f.grpRx, 0.f, 0.f); y += f.grpPy + f.grpDy; }   // tronco inclinado em torno do quadril
        const float wx = x * cy + z * sy, wz = -x * sy + z * cy, h = std::max(0.f, y + f.baseH);   // yaw como glRotatef(yaw, 0,1,0)
        X[i] = wx - h * f.s; Z[i] = wz; hs += h;
    }
    out.n = esHull2D(X, Z, 8, out.x, out.z); out.h = hs * .125f; return out.n >= 3;
}
// rasteriza o casco na mascara: cobertura = 0,5 + d/soft (d = distancia assinada ate a borda, em blocos); une com max. Mantem 2 texels de borda zerados (filtro bilinear nao vaza)
static void esRasterHull(const EsHull& H, uint8_t* tile, float x0, float z0, float wx, float wz) {   // wx/wz = blocos por texel
    const float soft = 0.035f + 0.05f * H.h;   // penumbra: nitida junto do pe, macia lá em cima
    float ex[8], ez[8], inv[8];
    for (int i = 0; i < H.n; i++) { const int j = (i + 1) % H.n; ex[i] = H.x[j] - H.x[i]; ez[i] = H.z[j] - H.z[i]; const float l = sqrtf(ex[i] * ex[i] + ez[i] * ez[i]); inv[i] = l > 1e-9f ? 1.f / l : 0.f; }
    float mnx = 1e9f, mxx = -1e9f, mnz = 1e9f, mxz = -1e9f;
    for (int i = 0; i < H.n; i++) { mnx = std::min(mnx, H.x[i]); mxx = std::max(mxx, H.x[i]); mnz = std::min(mnz, H.z[i]); mxz = std::max(mxz, H.z[i]); }
    const int i0 = std::max(2, (int)floorf((mnx - soft - x0) / wx)), i1 = std::min(ES_T - 3, (int)ceilf((mxx + soft - x0) / wx));
    const int j0 = std::max(2, (int)floorf((mnz - soft - z0) / wz)), j1 = std::min(ES_T - 3, (int)ceilf((mxz + soft - z0) / wz));
    for (int j = j0; j <= j1; j++) for (int i = i0; i <= i1; i++) {
        const float px = x0 + (i + .5f) * wx, pz = z0 + (j + .5f) * wz; float d = 1e9f;
        for (int e = 0; e < H.n; e++) d = std::min(d, (ex[e] * (pz - H.z[e]) - ez[e] * (px - H.x[e])) * inv[e]);
        if (d <= -soft) continue;
        const float cv = std::min(1.f, 0.5f + d / (2.f * soft)); const uint8_t v = (uint8_t)(cv * 255.f + .5f);
        uint8_t& t = tile[j * ES_T + i]; if (v > t) t = v;
    }
}
// monta as caixas de um bipede (jogador): origem nos pes, y para cima, frente = -Z; unid. = 1/16 de bloco do modelo (escala .9375 do RenderPlayer aplicada em unit)
// limb/amp = balanco (ModelBiped.setRotationAngles); headYaw relativo ao corpo, headPitch > 0 = olhando para baixo
static int esBiped(EsBoxP* o, float limb, float amp, float headYaw, float headPitch, bool sneak) {
    const float ph = limb * .6662f, R = 57.29578f; int n = 0;
    auto add = [&](float lx0, float ly0, float lz0, float lx1, float ly1, float lz1, float qx, float qy, float qz, float rx, float ry, int grp) {
        o[n++] = {{lx0, ly0, lz0}, {lx1, ly1, lz1}, {qx, qy, qz}, rx, ry, 0.f, grp}; };
    add(-4, 0, -4, 4, 8, 4, 0, 24, 0, -headPitch, headYaw, 1);                                 // cabeca
    add(-4, -12, -2, 4, 0, 2, 0, 24, 0, 0, 0, 1);                                              // tronco (do ombro ao quadril)
    add(-3, -10, -2, 1, 2, 2, -5, 22, 0, -R * cosf(ph + 3.14159265f) * amp, 0, 1);            // braco direito
    add(-1, -10, -2, 3, 2, 2, 5, 22, 0, -R * cosf(ph) * amp, 0, 1);                            // braco esquerdo
    add(-2, -12, -2, 2, 0, 2, -1.9f, 12, 0, -R * cosf(ph) * 1.4f * amp, 0, 0);                 // perna direita
    add(-2, -12, -2, 2, 0, 2, 1.9f, 12, 0, -R * cosf(ph + 3.14159265f) * 1.4f * amp, 0, 0);    // perna esquerda
    (void)sneak; return n;
}
