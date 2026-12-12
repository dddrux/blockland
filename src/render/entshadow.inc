// ================= sombras PROJETADAS de mobs e jogadores (silhueta real, na direcao do sol/lua) =================
// Substitui as capsulas do shader (12 por pixel: caras no celular, formato de "palito") e o disco do blob quando as sombras estao ligadas (F7 / sol do HUD touch).
// So CPU + alguns quadriculados no chao: roda igual no PC (GL/Vulkan) e no Android (GLES nativo), sem shader e sem FBO. Matematica em entshadow_math.inc (testada).
// Fluxo por quadro: entShadowPrepare() (decide se esta ativo; chamado logo apos shadowFrame) -> entShadowRender() (junta as entidades mais proximas, atualiza as
// mascaras que mudaram, cola cada mascara nos topos de bloco perto dos pes, respeitando degraus: o deslocamento da sombra muda com a altura do chao).
// Celular: no maximo 6/3 entidades (qualidade gShQ 2/1; 0 = so blob), no maximo 3 mascaras refeitas por quadro, mascara so e refeita quando a pose muda >= 2 graus.
#include "entshadow_math.inc"
static const int ES_SLOTS = 12;
struct EsSlot { int id = 0; uint64_t key = 0; int used = -1; bool ok = false; float x0 = 0, z0 = 0, wx = 1, wz = 1, yp = 0; uint8_t tile[ES_T * ES_T]; };
static EsSlot gEsSlot[ES_SLOTS]; static GLuint gEsTex = 0; static int gEsFrame = 0;
struct EsPartC { EsBoxP b; int kind; bool wool; };   // caixa de repouso de uma parte de mob (extraida da malha MP[tipo])
static std::vector<EsPartC> gEsMobParts[M_N]; static bool gEsMobBuilt[M_N];
static int esMax() {
#ifdef __ANDROID__
    return gShQ >= 2 ? 6 : gShQ == 1 ? 3 : 0;   // celular: poucas entidades; cai sozinho se o FPS cair (gPerfShDrop)
#else
    return ES_SLOTS;
#endif
}
static inline int esBudget() {
#ifdef __ANDROID__
    return 3;
#else
    return ES_SLOTS;
#endif
}
static void entShadowPrepare() {   // chamado logo depois de shadowFrame(): gEsActive manda o blob (entBlobShadow) calar
    gEsActive = gShadowsOn && gShadowDraw && gSunStr > .05f && gEsLy > .08f && esMax() > 0;
}
static inline bool esIsCube(int b) { return b != AIR && (unsigned)b < 65536u && gBlkColl[b] == SHAPE_CUBE; }
static bool esGround(double ex, double ey, double ez, float& yp) {   // topo do chao sob os pes (ate 6 blocos abaixo)
    const int bx = (int)floor(ex), bz = (int)floor(ez);
    for (int y = (int)floor(ey + 1.3); y >= (int)floor(ey) - 6; y--) { if (y < 1 || y >= CH) continue; if (esIsCube(getB(bx, y - 1, bz)) && !esIsCube(getB(bx, y, bz))) { yp = (float)y; return true; } }
    return false;
}
// o terreno ja esta na sombra de uma arvore/parede neste ponto? (mapa de alturas do sol, shadows.inc): ai a sombra do mob nao escurece de novo
static float esGroundLit(float wx, float y, float wz) {
    if (gHsPix.size() < (size_t)HS_N * HS_N * 4) return 1.f;
    const int ix = (int)floorf(wx - gHsOx), iz = (int)floorf(wz - gHsOz); if (ix < 0 || iz < 0 || ix >= HS_N || iz >= HS_N) return 1.f;
    const uint8_t* t = &gHsPix[((size_t)iz * HS_N + ix) * 4]; const float S = (float)t[0] + (float)t[1] * (1.f / 255.f);
    return S > y + .3f ? .15f : 1.f;
}
static void esBuildMob(int t) {
    gEsMobBuilt[t] = true; gEsMobParts[t].clear();
    for (const MPart& p : MP[t]) {
        if (p.m.empty() || p.kind == 90) continue; if (p.wool && t != M_SHEEP) continue;   // camadas de overlay (stray etc.) nao mudam a silhueta; la da ovelha sim
        float lo[3] = {1e9f, 1e9f, 1e9f}, hi[3] = {-1e9f, -1e9f, -1e9f};
        for (const V& v : p.m) { lo[0] = std::min(lo[0], v.x); hi[0] = std::max(hi[0], v.x); lo[1] = std::min(lo[1], v.y); hi[1] = std::max(hi[1], v.y); lo[2] = std::min(lo[2], v.z); hi[2] = std::max(hi[2], v.z); }
        EsPartC c; c.b = {{lo[0], lo[1], lo[2]}, {hi[0], hi[1], hi[2]}, {p.px, p.py, p.pz}, p.rx, 0.f, 0.f, 0}; c.kind = p.kind; c.wool = p.wool; gEsMobParts[t].push_back(c);
    }
}
// pose do mob no quadro (mesmas formulas de drawMob para cabeca e pernas; o resto fica na pose de repouso)
static int esMobBoxes(const MobEnt& e, float pt, EsBoxP* out, int cap, float& unit, float& yaw) {
    if ((unsigned)e.type >= (unsigned)M_N) return 0; if (!gEsMobBuilt[e.type]) esBuildMob(e.type);
    auto L = [&](double a, double b) { return (float)(a + (b - a) * pt); };
    const float hy = L(e.phyaw, e.hyaw), hpt = L(e.phpit, e.hpit), amt = L(e.plimbAmt, e.limbAmt), ls = e.limb - e.limbAmt * (1.f - pt), R = 57.29578f, PI_ = 3.14159265f;
    int n = 0;
    for (const EsPartC& c : gEsMobParts[e.type]) {
        if (n >= cap) break; if (c.wool && e.sheared) continue;
        EsBoxP b = c.b;
        switch (c.kind) {
            case 1: case 14: b.rx = -(isLlama(e.type) ? std::max(hpt, -12.f) : hpt); b.ry = hy; break;
            case 80: b.rx = c.b.rx - hpt; b.ry = hy; break;
            case 2: b.rx = -R * cosf(ls * .6662f) * 1.4f * amt; break;
            case 3: b.rx = -R * cosf(ls * .6662f + PI_) * 1.4f * amt; break;
            case 6: b.rx = -R * cosf(ls * .6662f) * 1.4f * amt * .5f; break;
            case 7: b.rx = -R * cosf(ls * .6662f + PI_) * 1.4f * amt * .5f; break;
            default: break;
        }
        out[n++] = b;
    }
    unit = (1.f / 16.f) * (e.baby ? .5f : 1.f); yaw = L(e.pyaw, e.yaw); return n;
}
static uint64_t esKey(const EsBoxP* b, int n, float yaw, const EsXf& f, int type) {   // hash da pose quantizada (2 graus): so refaz a mascara quando algo mudou de verdade
    uint64_t h = 1469598103934665603ull; auto mix = [&](int v) { h ^= (uint64_t)(uint32_t)v; h *= 1099511628211ull; };
    mix(type); mix((int)floorf(yaw * .5f)); mix((int)floorf(f.s * 32.f)); mix((int)floorf(f.baseH * 8.f)); mix((int)floorf(f.grpRx)); mix((int)floorf(f.unit * 4096.f));
    for (int i = 0; i < n; i++) { mix((int)floorf(b[i].rx * .5f)); mix((int)floorf(b[i].ry * .5f)); }
    return h ? h : 1ull;
}
static bool esTexEnsure() {
    if (gEsTex) return true;
    glGenTextures(1, &gEsTex); glBindTexture(GL_TEXTURE_2D, gEsTex);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    std::vector<uint8_t> z((size_t)256 * 256 * 4, 0); glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 256, 256, 0, GL_RGBA, GL_UNSIGNED_BYTE, z.data());
    glBindTexture(GL_TEXTURE_2D, atlasTex); return true;
}
static void esUpload(int si) {   // 64x64 RGBA (rgb = 0, alfa = cobertura) no tile si do atlas 256x256
    static uint8_t px[ES_T * ES_T * 4]; const uint8_t* t = gEsSlot[si].tile;
    for (int i = 0; i < ES_T * ES_T; i++) { px[i * 4] = px[i * 4 + 1] = px[i * 4 + 2] = 0; px[i * 4 + 3] = t[i]; }
    glBindTexture(GL_TEXTURE_2D, gEsTex); glTexSubImage2D(GL_TEXTURE_2D, 0, (si % 4) * ES_T, (si / 4) * ES_T, ES_T, ES_T, GL_RGBA, GL_UNSIGNED_BYTE, px);
}
struct EsEnt { double x, y, z; float d2; int id; bool mob; const MobEnt* me; float yaw, hy, hp, limb, amp; bool sneak; };
struct EsLocalP { bool on = false; float bodyYaw = 0, yaw = 0, pitch = 0, limb = 0, amp = 0; bool sneak = false; };
static void entShadowRender(double cx, double cy, double cz, float pt, const EsLocalP& lp, bool dual) {
    if (!gEsActive) return;
    if (!esTexEnsure()) return;
    gEsFrame++;
    const float s = std::max(-3.5f, std::min(3.5f, gEsLx / gEsLy));
    static std::vector<EsEnt> ents; ents.clear();
    auto add = [&](double x, double y, double z, int id, bool mob, const MobEnt* me, float yaw, float hy, float hp, float limb, float amp, bool sneak) {
        const double dx = x - cx, dz = z - cz, d2 = dx * dx + dz * dz; if (d2 > 22.0 * 22.0 || ents.size() >= 40) return;
        ents.push_back({x, y, z, (float)d2, id, mob, me, yaw, hy, hp, limb, amp, sneak}); };
    if (lp.on) add(cx, cy, cz, -1, false, nullptr, lp.bodyYaw, wrap180(lp.yaw - lp.bodyYaw), lp.pitch, lp.limb, lp.amp, lp.sneak);
    for (MobEnt& me : MOBS) { if (me.dead || me.inWater || me.rideBoat) continue; add(me.px + (me.x - me.px) * pt, me.py + (me.y - me.py) * pt, me.pz + (me.z - me.pz) * pt, mobUid(me), true, &me, 0, 0, 0, 0, 0, false); }
    if (netOn) for (int rp = 0; rp < 2; rp++) for (const auto& kv : (rp ? remotesX : remotes)) {
        const RemotePl& r = kv.second; if (!r.init || r.dim != gDim || r.gm == 3 || r.deathT >= 0 || r.sleep) continue;
        const float by = r.pBodyYaw + (r.bodyYaw - r.pBodyYaw) * pt, hyw = r.pyaw + (r.yaw - r.pyaw) * pt, pit = r.ppitch + (r.pitch - r.ppitch) * pt;
        add(r.px + (r.x - r.px) * pt, r.py + (r.y - r.py) * pt, r.pz + (r.z - r.pz) * pt, -100 - kv.first - 1000 * rp, false, nullptr, by, wrap180(hyw - by), pit, r.limbSwing, r.pLimbAmt + (r.limbAmt - r.pLimbAmt) * pt, r.sneak); }
    if (dual) for (int xk = 0; xk < gSplitN - 1; xk++) { const SplitP& o = gSX[xk]; if (!o.init || o.sv.dead || gGm == 3) continue;
        const float by = o.prevBodyYaw + (o.bodyYaw - o.prevBodyYaw) * pt;
        add(o.P.px + (o.P.x - o.P.px) * pt, o.P.py + (o.P.y - o.P.py) * pt, o.P.pz + (o.P.z - o.P.pz) * pt, -5000 - xk, false, nullptr, by, wrap180(o.yaw - by), o.pitch, o.limbSwing, o.prevLimbAmt + (o.limbAmt - o.prevLimbAmt) * pt, o.P.sneak); }
    if (ents.empty()) return;
    std::sort(ents.begin(), ents.end(), [](const EsEnt& a, const EsEnt& b) { return a.d2 < b.d2; });
    const int nmax = std::min((int)ents.size(), esMax()); int budget = esBudget();
    struct Draw { int si; double x, y, z; float d2; }; Draw dr[ES_SLOTS]; int nd = 0;
    EsBoxP boxes[48]; EsHull hulls[48];
    for (int ei = 0; ei < nmax && nd < ES_SLOTS; ei++) {
        const EsEnt& E = ents[ei]; float yp; if (!esGround(E.x, E.y, E.z, yp)) continue;
        // slot da entidade (mesmo id => mesma mascara em cache; senao o menos usado que nao e deste quadro)
        int si = -1; for (int i = 0; i < ES_SLOTS; i++) if (gEsSlot[i].id == E.id && gEsSlot[i].used >= 0) { si = i; break; }
        if (si < 0) { int best = -1; for (int i = 0; i < ES_SLOTS; i++) if (gEsSlot[i].used != gEsFrame && (best < 0 || gEsSlot[i].used < gEsSlot[best].used)) best = i; if (best < 0) continue; si = best; gEsSlot[si].id = E.id; gEsSlot[si].ok = false; gEsSlot[si].key = 0; }
        EsSlot& S = gEsSlot[si]; S.used = gEsFrame;
        EsXf f{1.f / 16.f, 0.f, 0.f, 0.f, 0.f, (float)(E.y - yp), s}; int nb;
        if (E.mob) { nb = esMobBoxes(*E.me, pt, boxes, 48, f.unit, f.yawDeg); }
        else { nb = esBiped(boxes, E.limb, E.amp, E.hy, E.hp, E.sneak); f.unit = .9375f / 16.f; f.yawDeg = E.yaw; if (E.sneak) { f.grpRx = -28.6f; f.grpPy = 12.f * f.unit; f.grpDy = -.19f; } }
        if (nb <= 0) continue;
        const uint64_t key = esKey(boxes, nb, f.yawDeg, f, E.mob ? E.me->type : 999);
        if (S.key != key && (budget > 0 || !S.ok)) {   // refaz a mascara (sem orcamento: usa a anterior, que segue a entidade)
            budget--; S.key = key; S.yp = yp;
            int nh = 0; float mnx = 1e9f, mxx = -1e9f, mnz = 1e9f, mxz = -1e9f;
            for (int i = 0; i < nb; i++) if (esProjectBox(boxes[i], f, hulls[nh])) { const EsHull& H = hulls[nh]; for (int k = 0; k < H.n; k++) { mnx = std::min(mnx, H.x[k]); mxx = std::max(mxx, H.x[k]); mnz = std::min(mnz, H.z[k]); mxz = std::max(mxz, H.z[k]); } nh++; }
            if (nh == 0) { S.ok = false; continue; }
            const float pad = .3f, W = std::max(1.f, std::min(26.f, mxx - mnx + 2 * pad)), D = std::max(1.f, std::min(26.f, mxz - mnz + 2 * pad));
            S.x0 = (mnx + mxx) * .5f - W * .5f; S.z0 = (mnz + mxz) * .5f - D * .5f; S.wx = W / ES_T; S.wz = D / ES_T;
            memset(S.tile, 0, sizeof S.tile); for (int i = 0; i < nh; i++) esRasterHull(hulls[i], S.tile, S.x0, S.z0, S.wx, S.wz);
            esUpload(si); S.ok = true;
        }
        if (!S.ok) continue;
        dr[nd++] = {si, E.x, E.y, E.z, E.d2};
    }
    if (!nd) return;
    // ---- desenho: quadriculado nos topos de bloco perto dos pes; u/v seguem o deslocamento da sombra no plano de cada topo ----
    rdEnable(GL_TEXTURE_2D); rdDisable(GL_ALPHA_TEST); rdEnable(GL_BLEND); rdBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA); rdDepthMask(GL_FALSE);
    rdEnable(GL_POLYGON_OFFSET_FILL); glPolygonOffset(-2.f, -2.f); glBindTexture(GL_TEXTURE_2D, gEsTex);
    const float k0 = std::min(1.f, gSunStr * 1.15f) * .62f; const float inv = 1.f / 256.f;
    glBegin(GL_QUADS);
    for (int di = 0; di < nd; di++) {
        const Draw& D = dr[di]; const EsSlot& S = gEsSlot[D.si]; const float fade = 1.f - std::min(1.f, std::max(0.f, (sqrtf(D.d2) - 14.f) / 8.f));
        if (fade <= 0.f) continue;
        const float wx0 = (float)D.x + S.x0, wx1 = wx0 + S.wx * ES_T, wz0 = (float)D.z + S.z0, wz1 = wz0 + S.wz * ES_T;   // retangulo da mascara no plano yp
        const float cu = (float)((D.si % 4) * ES_T), cv = (float)((D.si / 4) * ES_T);
        const float shA = s * -3.f, shB = s * 1.3f;   // degraus de -3..+1,3 blocos deslocam a mascara em X
        const int bx0 = (int)floorf(wx0 + std::min(shA, shB)), bx1 = (int)floorf(wx1 + std::max(shA, shB)), bz0 = (int)floorf(wz0), bz1 = (int)floorf(wz1);
        for (int bx = bx0; bx <= bx1; bx++) for (int bz = bz0; bz <= bz1; bz++) {
            int gy = -1; for (int y = (int)floor(D.y + 1.3); y >= (int)floor(D.y) - 6; y--) { if (y < 1 || y >= CH) continue; if (esIsCube(getB(bx, y - 1, bz)) && !esIsCube(getB(bx, y, bz))) { gy = y; break; } }
            if (gy < 0) continue;
            const float sh = s * ((float)gy - S.yp);   // x_g = x_p + s * (gy - yp)
            const float X0 = std::max((float)bx, wx0 + sh), X1 = std::min((float)bx + 1.f, wx1 + sh), Z0 = std::max((float)bz, wz0), Z1 = std::min((float)bz + 1.f, wz1);
            if (X1 <= X0 || Z1 <= Z0) continue;
            const float br = std::min(1.f, lightNear(bx, gy, bz) * 1.15f); if (br < .05f) continue;
            const float a = k0 * br * fade * esGroundLit((float)bx + .5f, (float)gy, (float)bz + .5f); if (a < .02f) continue;
            const float y = gy + .015625f, uu0 = (cu + (X0 - sh - wx0) / S.wx) * inv, uu1 = (cu + (X1 - sh - wx0) / S.wx) * inv, vv0 = (cv + (Z0 - wz0) / S.wz) * inv, vv1 = (cv + (Z1 - wz0) / S.wz) * inv;
            glColor4f(1.f, 1.f, 1.f, a);
            glTexCoord2f(uu0, vv0); glVertex3f(X0, y, Z0); glTexCoord2f(uu0, vv1); glVertex3f(X0, y, Z1);
            glTexCoord2f(uu1, vv1); glVertex3f(X1, y, Z1); glTexCoord2f(uu1, vv0); glVertex3f(X1, y, Z0);
        }
    }
    glEnd();
    rdDisable(GL_POLYGON_OFFSET_FILL); rdDepthMask(GL_TRUE); rdDisable(GL_BLEND); glColor4f(1.f, 1.f, 1.f, 1.f); glBindTexture(GL_TEXTURE_2D, atlasTex);
}
