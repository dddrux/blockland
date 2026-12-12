// ---- Feixe do sinalizador (beacon beam) do 1.12.2 (patchBeaconBeam.1): passada translucida vertical ----
static GLuint gBeaconBeamTex = 0;
static void beaconBeamMakeTex() {
    if (gBeaconBeamTex) return;
    std::vector<uint8_t> px; int w = 0, h = 0;
    if (!packRGBA("entity/beacon_beam.png", px, w, h) || w < 1 || h < 1) { w = h = 16; px.assign((size_t)w * h * 4, 255); for (int i = 0; i < w * h; i++) { px[(size_t)i * 4 + 3] = 200; } }
    glGenTextures(1, &gBeaconBeamTex); glBindTexture(GL_TEXTURE_2D, gBeaconBeamTex);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, px.data());
}
// cor do vidro colorido do 1.12.2 (stained glass): nome do arquivo -> RGB (multiplicativo, varios blocos empilhados multiplicam)
static void beaconGlassColor(int blk, float& r, float& g, float& b) {
    r = g = b = 1.f;
    if (!isPk(blk)) return;
    const std::string& f = PK[blk - PK0].file;
    if (f.find("stained_glass") == std::string::npos && f.find("glass") == std::string::npos) return;
    auto has = [&](const char* t) { return f.find(t) != std::string::npos; };
    if (has("white")) { r = .95f; g = .95f; b = .95f; }
    else if (has("orange")) { r = 1.f; g = .5f; b = 0.f; }
    else if (has("magenta")) { r = 1.f; g = 0.f; b = 1.f; }
    else if (has("light_blue")) { r = .31f; g = .56f; b = 1.f; }
    else if (has("yellow")) { r = 1.f; g = 1.f; b = 0.f; }
    else if (has("lime")) { r = .5f; g = 1.f; b = 0.f; }
    else if (has("pink")) { r = 1.f; g = .69f; b = .84f; }
    else if (has("gray") && !has("light")) { r = .37f; g = .37f; b = .37f; }
    else if (has("light_gray") || has("silver")) { r = .7f; g = .7f; b = .7f; }
    else if (has("cyan")) { r = 0.f; g = .7f; b = .7f; }
    else if (has("purple")) { r = .5f; g = 0.f; b = .7f; }
    else if (has("blue")) { r = 0.f; g = 0.f; b = 1.f; }
    else if (has("brown")) { r = .44f; g = .29f; b = .14f; }
    else if (has("green")) { r = 0.f; g = .5f; b = 0.f; }
    else if (has("red")) { r = 1.f; g = 0.f; b = 0.f; }
    else if (has("black")) { r = .12f; g = .12f; b = .12f; }
    // vidro comum (sem cor) = branco (sem alteracao)
}
static bool isGlassBlk(int blk) {   // vidro (comum ou colorido) do pack
    if (!isPk(blk)) return false;
    const std::string& f = PK[blk - PK0].file;
    return f.find("glass") != std::string::npos;
}
// patchPerf.12: ACHADO do latest.log (4 FPS): o feixe varria TODOS os blocos de TODOS os chunks carregados A CADA QUADRO
// ((2*RAD+1)^2 chunks x 16x16x254 chamadas getB/getM = 11-18 milhoes de leituras = ~200 ms), mesmo sem nenhum sinalizador no mundo.
// Agora: lista de sinalizadores POR CHUNK em cache; so reescaneia chunk novo/alterado (uid ou c->dirty mudou) + 1 chunk por quadro (seguranca),
// com orcamento de 6 chunks/quadro e leitura direta de c->b/c->m. Cada posicao em cache e revalidada por quadro (remocao e imediata).
// Predicado corrigido: sinalizador = XB_DECOR com (meta & 7) == 2 (redstone.inc: modelo/variante 2); (meta & 7) == 6 e a CERVEJARIA (brewing.inc).
static inline bool beaconIsBlock(int b, int m) { return b == XB_DECOR && (m & 7) == 2; }
struct BeaconChunkEnt { uint32_t uid = 0; bool wasDirty = false; std::vector<std::array<int, 3>> pos; };
static std::unordered_map<int64_t, BeaconChunkEnt> gBeaconCache;
static void beaconScanChunk(const Chunk* c, int cx, int cz, BeaconChunkEnt& e) {
    e.uid = c->uid; e.wasDirty = c->dirty; e.pos.clear();
    for (int y = 1; y < CH - 1; y++) for (int z = 0; z < CW; z++) { const int i0 = idx(0, y, z);
        for (int x = 0; x < CW; x++) if (beaconIsBlock(c->b[i0 + x], c->m[i0 + x])) e.pos.push_back({cx * CW + x, y, cz * CW + z}); }
}
static void beaconCollect(double px, double pz, int rad, std::vector<std::array<int, 3>>& out) {
    const int cr = (int)floor(px / 16.0), cz = (int)floor(pz / 16.0), span = 2 * rad + 1;
    static unsigned rr = 0; const int safe = (int)(rr++ % (unsigned)(span * span)); int budget = 6, k = 0;
    if (gBeaconCache.size() > (size_t)(4 * span * span)) gBeaconCache.clear();   // chunks que sairam da vista: recomeca (reescaneia em poucos quadros)
    for (int dz = -rad; dz <= rad; dz++) for (int dx = -rad; dx <= rad; dx++, k++) {
        Chunk* c = getC(cr + dx, cz + dz); if (!c) continue;
        BeaconChunkEnt& e = gBeaconCache[key(cr + dx, cz + dz)];
        if (budget > 0 && (e.uid != c->uid || e.wasDirty != c->dirty || k == safe)) { beaconScanChunk(c, cr + dx, cz + dz, e); budget--; }
        for (const auto& p : e.pos) if (beaconIsBlock(c->b[idx(p[0] - (cr + dx) * CW, p[1], p[2] - (cz + dz) * CW)], c->m[idx(p[0] - (cr + dx) * CW, p[1], p[2] - (cz + dz) * CW)])) out.push_back(p);
    }
}
static void drawBeaconBeams(float, double px, double pz) {
    std::vector<std::array<int, 3>> beacons; beaconCollect(px, pz, RAD, beacons);
    if (beacons.empty()) return;
    if (!gBeaconBeamTex) beaconBeamMakeTex();
    rdEnable(GL_TEXTURE_2D); rdDisable(GL_CULL_FACE); rdDisable(GL_ALPHA_TEST);
    rdEnable(GL_BLEND); rdBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    rdDepthMask(GL_FALSE); rdDisable(GL_DEPTH_TEST);
    glBindTexture(GL_TEXTURE_2D, gBeaconBeamTex);
    for (const auto& b : beacons) {
        // vidro colorido empilhado acima do sinalizador tinge o feixe (1.12.2)
        float cr = 1.f, cg = 1.f, cb = 1.f;
        int start = b[1] + 1;
        while (start < CH && isGlassBlk(getB(b[0], start, b[2]))) {
            float gr, gg, gb; beaconGlassColor(getB(b[0], start, b[2]), gr, gg, gb);
            cr *= gr; cg *= gg; cb *= gb; start++;
        }
        int topY = start;
        while (topY < CH && getB(b[0], topY, b[2]) == AIR) topY++;
        if (topY <= start) continue;
        const float h = (float)(topY - start);
        glColor4f(cr, cg, cb, 0.5f);
        // plano X (quad na direcao X, centrado em z)
        glBegin(GL_QUADS);
        glTexCoord2f(0.f, 0.f); glVertex3f((float)b[0] + 0.3f, (float)start, (float)b[2] + 0.5f);
        glTexCoord2f(1.f, 0.f); glVertex3f((float)b[0] + 0.7f, (float)start, (float)b[2] + 0.5f);
        glTexCoord2f(1.f, h); glVertex3f((float)b[0] + 0.7f, (float)topY, (float)b[2] + 0.5f);
        glTexCoord2f(0.f, h); glVertex3f((float)b[0] + 0.3f, (float)topY, (float)b[2] + 0.5f);
        glEnd();
        // plano Z (quad na direcao Z, centrado em x)
        glBegin(GL_QUADS);
        glTexCoord2f(0.f, 0.f); glVertex3f((float)b[0] + 0.5f, (float)start, (float)b[2] + 0.3f);
        glTexCoord2f(1.f, 0.f); glVertex3f((float)b[0] + 0.5f, (float)start, (float)b[2] + 0.7f);
        glTexCoord2f(1.f, h); glVertex3f((float)b[0] + 0.5f, (float)topY, (float)b[2] + 0.7f);
        glTexCoord2f(0.f, h); glVertex3f((float)b[0] + 0.5f, (float)topY, (float)b[2] + 0.3f);
        glEnd();
    }
    rdDisable(GL_BLEND); rdDepthMask(GL_TRUE); rdEnable(GL_DEPTH_TEST);
    rdEnable(GL_CULL_FACE); rdEnable(GL_ALPHA_TEST);
    glColor4f(1.f, 1.f, 1.f, 1.f);
    glBindTexture(GL_TEXTURE_2D, atlasTex);
}