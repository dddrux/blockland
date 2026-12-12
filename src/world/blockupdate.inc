// ================= atualizacao de vizinhos e ticks de bloco =================
// Equivalente simples do neighborChanged / onBlockAdded / updateTick do Minecraft. Cada id pode registrar ganchos (blockHooksSet):
//   neighbor(x,y,z, fx,fy,fz)  um vizinho (fx,fy,fz) do bloco (x,y,z) mudou -> o bloco reavalia (suporte, redstone, gravidade, portas...)
//   added(x,y,z)               o bloco acabou de ser colocado/trocado na celula
//   tick(x,y,z)                tick agendado com scheduleTick (delay em ticks de 20 TPS; redstone, areia, agua...)
// setBM() enfileira a celula alterada; a fila e drenada NA HORA (quem chamou ve o mundo ja estabilizado) mas em largura, sem recursao: uma
// cascata longa (coluna de tochas, areia empilhada) nao estoura a pilha, e ha um limite de passos contra laços infinitos entre dois blocos.
// Ganchos NAO rodam para edicoes vindas da rede (gNoBlockHooks) nem durante a geracao do mundo (gen escreve direto no chunk).
typedef void (*BlockNeighborFn)(int x, int y, int z, int fx, int fy, int fz);
typedef void (*BlockAddedFn)(int x, int y, int z);
typedef void (*BlockTickFn)(int x, int y, int z);
struct BlockHooks { BlockNeighborFn neighbor = nullptr; BlockAddedFn added = nullptr; BlockTickFn tick = nullptr; };
static uint8_t gHookSel[65536];            // 0 = sem ganchos; senao indice em gHooks
static std::vector<BlockHooks> gHooks(1);
static void blockHooksSet(int id, const BlockHooks& h) {
    if ((unsigned)id >= 65536u) return;
    gHooks.push_back(h); gHookSel[id] = (uint8_t)(gHooks.size() - 1);
}
static void blockHooksSetRange(int id0, int id1, const BlockHooks& h) {   // [id0, id1)
    gHooks.push_back(h); const uint8_t i = (uint8_t)(gHooks.size() - 1);
    for (int id = id0; id < id1 && id < 65536; id++) gHookSel[id] = i;
}

struct UpdItem { int x, y, z; bool added; };
static std::vector<UpdItem> gUpdQ; static size_t gUpdHead = 0; static bool gUpdBusy = false;
static long long gUpdDropped = 0;   // vezes que o limite de seguranca cortou uma cascata (diagnostico/teste)
static const int UPD_LIMIT = 200000;
static void drainBlockUpdates() {
    if (gUpdBusy) return;   // ja drenando (chamada aninhada vinda de um gancho): o laco externo continua depois
    gUpdBusy = true;
    int steps = 0;
    while (gUpdHead < gUpdQ.size()) {
        if (++steps > UPD_LIMIT) { gUpdDropped++; gUpdQ.clear(); gUpdHead = 0; break; }
        const UpdItem u = gUpdQ[gUpdHead++];
        if (u.added) { const int id = getB(u.x, u.y, u.z); const uint8_t hs = gHookSel[id]; if (hs && gHooks[hs].added) gHooks[hs].added(u.x, u.y, u.z); }
        static const int D6[6][3] = {{1, 0, 0}, {-1, 0, 0}, {0, 1, 0}, {0, -1, 0}, {0, 0, 1}, {0, 0, -1}};
        for (int d = 0; d < 6; d++) {
            const int nx = u.x + D6[d][0], ny = u.y + D6[d][1], nz = u.z + D6[d][2];
            if (ny < 0 || ny >= CH) continue;
            const int nid = getB(nx, ny, nz); const uint8_t hs = gHookSel[nid];
            if (hs && gHooks[hs].neighbor) gHooks[hs].neighbor(nx, ny, nz, u.x, u.y, u.z);
        }
    }
    gUpdQ.clear(); gUpdHead = 0; gUpdBusy = false;
}
static void blockChangedHook(int x, int y, int z, int oldId, int newId) {
    // atalho barato: se nem o proprio bloco novo nem nenhum vizinho tem gancho, nao ha nada a avisar (caso comum: agua fluindo, terreno)
    static const int D6[6][3] = {{1, 0, 0}, {-1, 0, 0}, {0, 1, 0}, {0, -1, 0}, {0, 0, 1}, {0, 0, -1}};
    const bool added = oldId != newId && gHookSel[newId] && gHooks[gHookSel[newId]].added;
    bool any = added;
    for (int d = 0; d < 6 && !any; d++) { const int ny = y + D6[d][1]; if (ny >= 0 && ny < CH && gHookSel[getB(x + D6[d][0], ny, z + D6[d][2])]) any = true; }
    if (!any) return;
    gUpdQ.push_back({x, y, z, oldId != newId});
    drainBlockUpdates();
}

// ---- ticks agendados (20 TPS). Rodam so em jogo local ou no host: o convidado recebe o resultado como edicoes de bloco ----
static long long gWorldTick = 0;
struct SchedTick { long long due; int x, y, z; int prio; long long seq; };   // patchTick.1 (docs/scheduled-ticks.md do Horizon; 1.12.2 NextTickListEntry): ordem = due, prioridade (menor roda antes), ordem do pedido
static std::vector<SchedTick> gTicks; static std::unordered_set<int64_t> gTickSet; static long long gTickSeq = 0;
static void scheduleTick(int x, int y, int z, int delay, int prio = 0) {   // 1o pedido da celula vence (duplicado, mesmo mais cedo ou de prioridade maior, e ignorado); prio 0 = normal, negativo = mais cedo
    if (delay < 1) delay = 1;
    if (gTickSet.insert(k3(x, y, z)).second) gTicks.push_back({gWorldTick + delay, x, y, z, prio, gTickSeq++});
}
static bool tickBefore(const SchedTick& a, const SchedTick& b) { if (a.due != b.due) return a.due < b.due; if (a.prio != b.prio) return a.prio < b.prio; return a.seq < b.seq; }
static void rsChunkLoaded(Chunk* c, int cx, int cz) {   // ticks nao sao salvos: botao/placa que estava apertado ao salvar voltaria preso para sempre; reagenda a soltura
    for (int y = 0; y < CH; y++) for (int z = 0; z < CW; z++) for (int x = 0; x < CW; x++) {
        const int b = c->b[idx(x, y, z)];
        if (b == XB_REPT) { scheduleTick(cx * CW + x, y, cz * CW + z, (1 + ((c->m[idx(x, y, z)] >> 2) & 3)) * 2); continue; }   // repetidor/tocha/comparador no meio de um atraso: reavalia (rsTick ignora se algum vizinho de chunk nao carregou)
        if (b == XB_COMP || (b >= XB_RTORCH && b < XB_RTORCH + 5)) { scheduleTick(cx * CW + x, y, cz * CW + z, 2); continue; }   // patchPend.10: tocha e comparador tem atraso 2 no 1.12.2 (antes 4 fixo)
        if (b != XB_BTN && b != XB_PLATE) continue;
        if ((c->m[idx(x, y, z)] >> 4) & 1) scheduleTick(cx * CW + x, y, cz * CW + z, b == XB_BTN ? 20 : 10);
    }
}
static bool tickPending(int x, int y, int z) { return gTickSet.count(k3(x, y, z)) != 0; }
static void vilEdgeTick(); static void rsPlatesTick();
static void pAnimExpire() {   // animacao do pistao dura 2 ticks; ao acabar a celula volta para a malha
    for (size_t i = 0; i < gPAnim.size();) {
        const PAnim a = gPAnim[i]; if (gWorldTick - a.tick0 < 2) { i++; continue; }
        gPAnim.erase(gPAnim.begin() + i);
        if (a.hide) for (int dz = -1; dz <= 1; dz++) for (int dx = -1; dx <= 1; dx++) dirtyC(fdiv(a.x, CW) + dx, fdiv(a.z, CW) + dz);
    }
}
static void fallTickAll(); static void cartNetTick();   // falling.inc
static void lavaIgniteTick();   // nether.inc
static void cropRandomTick();   // crops.inc
static void furnTick();   // furnace.inc
static void brewTick(); static void brewWatchPush();   // brewing.inc
static void runWorldTick() {
    cartNetTick();   // BUG-040: roda tambem no convidado (interpola os carrinhos do host)
    if (netOn && !netHost) return;
    ++gWorldTick; furnTick(); brewTick(); if (gWorldTick % 10 == 0) brewWatchPush(); cropRandomTick(); if (gWorldTick % 20 == 0) lavaIgniteTick(); fallTickAll(); if (!gPAnim.empty()) pAnimExpire(); rsPlatesTick(); if (!gVilEdge.empty() && (gWorldTick & 3) == 0) vilEdgeTick(); fishTick();
    if (gTicks.empty()) return;
    std::vector<SchedTick> due, keep;
    for (const SchedTick& t : gTicks) (t.due <= gWorldTick ? due : keep).push_back(t);
    gTicks.swap(keep);
    for (const SchedTick& t : due) gTickSet.erase(k3(t.x, t.y, t.z));
    std::sort(due.begin(), due.end(), tickBefore);   // patchTick.1: antes rodava na ordem em que foram agendados, mesmo com due diferente (um pedido de delay 4 feito antes rodava antes de um de delay 1 que ja vencia)
    for (const SchedTick& t : due) {
        if (!getC(fdiv(t.x, CW), fdiv(t.z, CW))) continue;
        if (!simNearC(fdiv(t.x, CW), fdiv(t.z, CW))) { SchedTick d2 = t; d2.due = gWorldTick + 20; gTicks.push_back(d2); gTickSet.insert(k3(t.x, t.y, t.z)); continue; }   // patchChunks.4: fora do raio de simulacao: adia
        const uint8_t hs = gHookSel[getB(t.x, t.y, t.z)];
        if (hs && gHooks[hs].tick) gHooks[hs].tick(t.x, t.y, t.z);   // so o bloco que esta la AGORA reage (o agendado pode ter sido trocado)
    }
}
static void rsConnFix(int x, int y, int z, int b);   // redstone.inc
static void vilEdgeTick() {   // cerca/painel na borda de chunk da vila: reconecta quando os 4 vizinhos ja existem
    static const int DX[4] = {0, 1, 0, -1}, DZ[4] = {-1, 0, 1, 0};
    for (size_t i = 0; i < gVilEdge.size();) {
        const int x = gVilEdge[i][0], y = gVilEdge[i][1], z = gVilEdge[i][2]; bool ok = getC(fdiv(x, CW), fdiv(z, CW)) != nullptr;
        for (int d = 0; ok && d < 4; d++) ok = getC(fdiv(x + DX[d], CW), fdiv(z + DZ[d], CW)) != nullptr;
        if (!ok) { ++i; continue; }
        const int b = getB(x, y, z); if (b == XB_FENCE || b == XB_PANE || b == XB_WALL || b == XB_CPANE) rsConnFix(x, y, z, b); else if (b == XB_STAIR) { const int m0 = getM(x, y, z); setM(x, y, z, m0); for (int d = 0; d < 4; d++) setM(x + DX[d], y, z + DZ[d], getM(x + DX[d], y, z + DZ[d])); }   // remalha (canto da escada)
        gVilEdge[i] = gVilEdge.back(); gVilEdge.pop_back();
    }
}
static void resetBlockUpdates() { gVilEdge.clear(); gUpdQ.clear(); gUpdHead = 0; gUpdBusy = false; gTicks.clear(); gTickSet.clear(); gTickSeq = 0; }

// ---- tocha / alavanca / plantas: caem quando perdem o suporte (substitui as chamadas manuais a xbFixAround) ----
static void pistonCheck(int x, int y, int z); static void pistonScan(int x, int y, int z); static void rsTick(int x, int y, int z); static void rsPlatesTick(); static void rsRepCheck(int x, int y, int z); static void rsTorchCheck(int x, int y, int z);
static void rsObsNeighbor(int x, int y, int z); static void rsObsAdded(int x, int y, int z); static void rsTrapCheck(int x, int y, int z); static void rsOpenCheck(int x, int y, int z);
static void xbNeighbor(int x, int y, int z, int fx, int fy, int fz) {
    const int b = getB(x, y, z);
    if (b == XB_OBS) { rsObsNeighbor(x, y, z); return; }
    if (!isXB(b) && b != AIR && solid(b)) {   // patchProp.11: bloco solido vizinho mudou de energia -> alcapao/porta/portao colados nele reavaliam
        static const int D6[6][3] = {{0, -1, 0}, {0, 1, 0}, {-1, 0, 0}, {1, 0, 0}, {0, 0, -1}, {0, 0, 1}};
        for (int s = 0; s < 6; s++) { const int cx = x + D6[s][0], cy = y + D6[s][1], cz = z + D6[s][2], cb = getB(cx, cy, cz); if (cb == XB_TRAP) rsTrapCheck(cx, cy, cz); else if (cb == XB_GATE || cb == XB_DOOR) rsOpenCheck(cx, cy, cz); } }
    if (!isXB(b) || xbSolid(b)) return;
    if (xbIsLower(b) && fx == x && fz == z && fy == y + 1 && getB(x, y + 1, z) != b + 1) {   // patch5.68: quebrou a metade de cima da planta alta -> a de baixo some junto (sem 2o drop)
        spawnBreak(x, y, z, b); setB(x, y, z, AIR); netSendBlock(x, y, z, AIR); return; }
    if (b == XB_PIST || b == XB_PIST + 1) { pistonCheck(x, y, z); return; }
    if (b == XB_TRAP) rsTrapCheck(x, y, z);
    if (b == XB_GATE || b == XB_DOOR) rsOpenCheck(x, y, z);
    if (xbSupported(b, x, y, z)) { if (b == XB_REPT || b == XB_COMP) rsRepCheck(x, y, z); if (b >= XB_RTORCH && b < XB_RTORCH + 5) rsTorchCheck(x, y, z); if (xbIsRail(b)) railNeighbor(x, y, z, b); else if (b == XB_DUST) rsDustFix(x, y, z); else if (b == XB_FENCE || b == XB_PANE || b == XB_WALL || b == XB_CPANE) rsConnFix(x, y, z, b); return; }
    const int lm0 = gRsLastMeta;   // patchCraft.1: a cascata (metade da cama/porta) sobrescrevia o meta guardado => a metade quebrada pelo jogador nao dropava a cama
    spawnBreak(x, y, z, b);
    setB(x, y, z, AIR); netSendBlock(x, y, z, AIR);   // o setB avisa os vizinhos: a cascata (planta alta, tocha ao lado) continua sozinha
    if (!creative) blockDrops(x, y, z, b);
    gRsLastMeta = lm0;
}
static void rsAddedXb(int x, int y, int z) { const int b = getB(x, y, z); if (b == XB_OBS) rsObsAdded(x, y, z); if (b == XB_TRAP) rsTrapCheck(x, y, z); if (b == XB_GATE || b == XB_DOOR) rsOpenCheck(x, y, z); if (b >= XB_RTORCH && b < XB_RTORCH + 5) rsTorchCheck(x, y, z); }
static const struct BlockUpdateInit {
    BlockUpdateInit() {
        BlockHooks h; h.neighbor = xbNeighbor; h.tick = rsTick; h.added = rsAddedXb;
        blockHooksSetRange(XB_TORCH, XB_TORCH + 5, h); blockHooksSetRange(XB_RTORCH, XB_RTORCH + 5, h);
        blockHooksSetRange(XB_LEVER, XB_LEVER + 24, h);
        blockHooksSetRange(XB_PLANT, XB_PLANT + 24, h); blockHooksSetRange(XB_PEONY, XB_PEONY + 3, h);
        blockHooksSetRange(XB_SAPLING, XB_SAPLING + 6, h);
        blockHooksSetRange(XB_RAIL, XB_RAIL + 4, h);
        blockHooksSetRange(XB_DUST, XB_END, h); blockHooksSetRange(XB_BANNER, XB_BANNER + 1, h); blockHooksSetRange(XB_WBANNER, XB_WBANNER + 1, h);
        blockHooksSetRange(XB_BED, XB_BED + 1, h);   // patchSleep.1: cama - aciona lógica de sono
        blockHooksSetRange(XB_CHEST, XB_CHEST + 18, h);   // patchChest.2: baus normais (0..2) e shulker boxes (3..18)
        blockHooksSetRange(XB_DAY, XB_DAY + 1, h);   // patchDaylight.1: sensor de luz do dia
    }
} blockUpdateInit;
