// ---------- usar item no mundo: tesoura, comida de mobs (amor), balde ----------
// patchShear.1: botao direito com tesoura numa ovelha com la (adulta, mais perto que o bloco): 1-3 la, gasta 1 de durabilidade, ovelha fica tosquiada
// Nota 1.12.2: Nao mostra mensagem de chat ao tosquiar (somente efeito sonoro e drops).
static void mobUseSend(int uid, int act, int item) {
    if (uid <= 0) return; NBuf b = netMk(NP_MOBUSE); b.put<int32_t>(uid); b.put<uint8_t>((uint8_t)act); b.put<int32_t>(netWireId(item)); netBroadcast(b);
}
static bool shearUse(Slot& s, const float* eye, const float* dir) {
    if (!s.id || s.id != shearsId()) return false;
    const bool guestC = netConn && !netHost;
    int sh = -1; float bt = 2.8f;
    for (int i = 0; i < (int)MOBS.size(); i++) {
        const MobEnt& e = MOBS[i]; if (e.dead || e.baby || e.type != M_SHEEP || e.sheared) continue;
        const float hw = mobW(e) * .5f + .1f, lo[3] = {(float)e.x - hw, (float)e.y - .1f, (float)e.z - hw}, hi[3] = {(float)e.x + hw, (float)e.y + mobH(e) + .1f, (float)e.z + hw};
        float t0 = 0.f, t1 = bt; bool ok = true;
        for (int a = 0; a < 3 && ok; a++) {
            if (fabsf(dir[a]) < 1e-6f) { if (eye[a] < lo[a] || eye[a] > hi[a]) ok = false; continue; }
            float ta = (lo[a] - eye[a]) / dir[a], tb = (hi[a] - eye[a]) / dir[a]; if (ta > tb) std::swap(ta, tb); t0 = std::max(t0, ta); t1 = std::min(t1, tb); if (t0 > t1) ok = false;
        }
        if (ok && t0 < bt) { bt = t0; sh = i; }
    }
    if (sh < 0) return false;
    const float tb = raySolidDistance(eye, dir, 2.8f); if (tb >= 0.f && tb < bt) return false;
    MobEnt& e = MOBS[sh]; e.sheared = true;
    sndEvtAt(sndBlockEvt(WOOL, false), e.x, e.y + .5, e.z);
    // No vanilla 1.12.2: so drops e som, NENHUMA mensagem de chat
    const int n = 1 + rand() % 3;
    for (int i = 0; i < n; i++) spawnDrop(e.x + (frand() - .5) * .4, e.y + mobH(e) * .8, e.z + (frand() - .5) * .4, frand() * .1 - .05, .25, frand() * .1 - .05, WOOL, 1, 10);
    itemWear(s, 1);
    return true;
}
// patchBreed.1: reproducao. Animal adulto alimentado (love=600 ticks) anda ate outro da mesma especie tambem em amor (ate 8 blocos); a <1,6 blocos nasce um filhote
// Nota: sem mensagem de chat para alimentacao (somente efeitos visuais e contagem de amor).
static bool breedFood(int type, int id) {
    if (id <= 0) return false;
    if (type == M_COW || type == M_SHEEP || type == M_MOOSH) return id == cropItem("item/wheat");
    if (type == M_PIG) return id == cropItem("item/carrot") || id == cropItem("item/potato") || id == cropItem("item/beetroot");
    if (type == M_OCELOT) return id > 0 && (id == cropItem("item/fish_cod_raw") || id == cropItem("item/fish_salmon_raw"));
    if (type == M_CHICKEN) return id == cropItem("item/wheat_seeds") || id == cropItem("item/beetroot_seeds");
    if (mobCanBaby(type) && isRabbit(type)) { static const char* const RF[] = {"item/carrot", "item/golden_carrot", "item/carrot_golden", "block/dandelion", "block/flower_dandelion", "item/dandelion"}; for (const char* f : RF) { const int v = cropItem(f); if (v > 0 && v == id) return true; } return false; }
    if (type == M_PARROT) { const int s1 = cropItem("item/wheat_seeds"); const int s2 = cropItem("item/melon_seeds"); const int s3 = cropItem("item/pumpkin_seeds"); const int s4 = cropItem("item/beetroot_seeds"); return id == s1 || id == s2 || id == s3 || id == s4; }
    return false;
}
static bool breedUse(Slot& s, const float* eye, const float* dir, bool creative) {
    if (!s.id) return false;
    int pk = -1; float bt = 2.8f;
    for (int i = 0; i < (int)MOBS.size(); i++) {
        const MobEnt& e = MOBS[i]; if (e.dead || (!e.baby && (e.love > 0 || e.breedCd > 0)) || !breedFood(e.type, s.id)) continue;
        const float hw = mobW(e) * .5f + .1f, lo[3] = {(float)e.x - hw, (float)e.y - .1f, (float)e.z - hw}, hi[3] = {(float)e.x + hw, (float)e.y + mobH(e) + .1f, (float)e.z + hw};
        float t0 = 0.f, t1 = bt; bool ok = true;
        for (int a = 0; a < 3 && ok; a++) {
            if (fabsf(dir[a]) < 1e-6f) { if (eye[a] < lo[a] || eye[a] > hi[a]) ok = false; continue; }
            float ta = (lo[a] - eye[a]) / dir[a], tb = (hi[a] - eye[a]) / dir[a]; if (ta > tb) std::swap(ta, tb); t0 = std::max(t0, ta); t1 = std::min(t1, tb); if (t0 > t1) ok = false;
        }
        if (pk < 0) return false;
        const float tb = raySolidDistance(eye, dir, 2.8f); if (tb >= 0.f && tb < bt) return false;
        // No vanilla: o host aplica amor/crescimento, o cliente apenas recebe update visual
        // Nao enviamos NP_MOBUSE para evitar mensagem de chat desnecessaria
        if (MOBS[pk].baby) MOBS[pk].babyAge = std::min(24000, MOBS[pk].babyAge + 2400);
        else if (MOBS[pk].type == M_OCELOT) { if (rand() % 3 == 0) { MOBS[pk].type = M_CATBLK + rand() % 3; MOBS[pk].hp = MD[MOBS[pk].type].hp; MOBS[pk].hasT = false; } }
        else if (MOBS[pk].type == M_PARROT) { if (rand() % 10 < 3) { MOBS[pk].tame = true; spawnHearts(MOBS[pk].x, MOBS[pk].y + mobH(MOBS[pk]) * .6, MOBS[pk].z, 7); } }
        else MOBS[pk].love = 600;
    }
    if (!creative && --s.n <= 0) s = Slot();
    return true;
}
// patchBabyEgg.1: ovo de spawn clicado em mobs
static bool eggBabyUse(Slot& s, const float* eye, const float* dir, bool creative) {
    const int mt = eggMob(s.id); if (mt < 0 || !mobCanBaby(mt)) return false;
    const float reach = creative ? 6.f : 3.f; int pk = -1; float bt = reach;
    for (int i = 0; i < (int)MOBS.size(); i++) {
        const MobEnt& e = MOBS[i]; if (e.dead || !mobSameKind(e.type, mt)) continue;
        const float hw = mobW(e) * .5f + .1f, lo[3] = {(float)e.x - hw, (float)e.y - .1f, (float)e.z - hw}, hi[3] = {(float)e.x + hw, (float)e.y + mobH(e) + .1f, (float)e.z + hw};
        float t0 = 0.f, t1 = bt; bool ok = true;
        for (int a = 0; a < 3 && ok; a++) {
            if (fabsf(dir[a]) < 1e-6f) { if (eye[a] < lo[a] || eye[a] > hi[a]) ok = false; continue; }
            float ta = (lo[a] - eye[a]) / dir[a], tb = (hi[a] - eye[a]) / dir[a]; if (ta > tb) std::swap(ta, tb); t0 = std::max(t0, ta); t1 = std::min(t1, tb); if (t0 > t1) ok = false;
        }
        if (pk < 0) return false;
        const float tb = raySolidDistance(eye, dir, reach); if (tb >= 0.f && tb < bt) return false;
        const int pt = MOBS[pk].type; const double px = MOBS[pk].x, py = MOBS[pk].y, pz = MOBS[pk].z; const float pyaw = MOBS[pk].yaw;
        if (netOn && !netHost) netSendMobSpawn(pt, px, py, pz, pyaw, true); else spawnMob(pt, px, py, pz, pyaw, true);
    }
    if (!creative && --s.n <= 0) s = Slot();
    return true;
}
// ---------- pesca (patchFish.1): comportamento vanilla 1.12.2 ----------
// Nenhum comando /fish - a pesca e totalmente via clique direito em agua.
// IDs: fishing_rod = item fishing rod
// Fluxo vanilla:
// 1. Clique direito em agua -> lanza a linha (mostra bolhas)
// 2. Bolhas sobem da agua -> momento de puxar (clique direito novamente ou automático)
// 3. Puxar -> peixe/item cai na mao, som tocado
// 4. Sem peixe: linha some/apos timeout
// 5. Items possiveis: cod, salmao, peixe tropical, peixe-papagaio, livro encantado, couro, paus, etc.

// Estado de pesca por jogador (static simplificado para solo; multiplayer usaria dados do player)
static int gFishCast = 0; static long long gFishTick = 0; static int gFishLuck = 0;

// lança a linha de pesca em agua
static bool fishCast(Slot& s, const float* eye, const float* dir) {
    if (!s.id) return false;
    const int rodId = cxId("fishing_rod"); if (!rodId || s.id != rodId) return false;
    // Verificar se esta em agua (rayCast ate 32 blocos)
    RayHit r; if (!rayCast(eye, dir, 32.f, r, true)) { gFishCast = 0; return false; }
    const int b = getB(r.x, r.y, r.z);
    if (!isWater(b) && b != LAVA) { gFishCast = 0; return false; }
    // Setup do lance
    gFishCast = 1; gFishTick = gWorldTick; gFishLuck = 0;
    // Som de lancamento - importante para feedback
    sndEvtUi("bobber.launch");
    // Nota: NENHUMA mensagem de chat aqui - o vanilla so mostra particulas/bolhas
    return true;
}

// tenta puxar a linha (clique direito enquanto estiver pescando)
// vanilla: puxa automaticamente apos ~20 ticks (1s) se nao houver input,
// ou player pode clicar novamente para puxar imediatamente
static bool fishPull(Slot& s) {
    if (!gFishCast) return false; // nada lancado
    // vanilla: depois de ~20 ticks (1s) sem pull manual, chance de pegar aumenta
    // simplificado: a cada 20 ticks (1s) tentamos pegar algo
    if (gWorldTick - gFishTick >= 20) {
        // chance baseada no tempo de pesca e "sorte" do jogador
        // vanilla: luck oentamento afeta chance, aki usamos chance simples que aumenta levemente com o tempo
        int pullChance = 20; // base chance 1 em 5 por pull
        if (rand() % pullChance == 0) {
            // PEGOU ALGUMA COISA!
            // Determinar tipo de peixe ou item (vanilla tem varias tabelas)
            // Prioridade: peixe vivo > item > livro encantado
            int fishType = rand() % 4; // 0=cod, 1=salmon, 2=tropical, 3=puffer
            const char* fishNames[4] = {"fish_cod", "fish_salmon", "fish_tropical", "fish_puffer"};
            int fishId = pkFind(fishNames[fishType]);
            if (fishId && s.n < maxStack(fishId)) {
                s.id = fishId; s.n = 1;
                sndEvtUi("bobber.catch");
                // APENAS som e item - vanilla às vezes mostra o nome do peixe no chat
                // mas para compatibilidade simples, so faz o som e atualiza o item
                // Se quiser mensagem: return "Pegou um " + fishNames[fishType];
            } else {
                // Tentou pegar outro item (livro, couro, etc.)
                // simplificado: ignoramos ou damos uma isca de volta
            }
        }
        gFishCast = 0; // linha some (timeout ou pegou)
        return true;
    }
    // Ainda esperando pull - vanilla: depois de ~20 ticks puxa automaticamente
    // Aqui deixamos o timeout contar e puxar sozinho
    if (gWorldTick - gFishTick >= 600) { // 600 ticks = 30s vanilla max tempo
        gFishCast = 0;
        return true;
    }
    return true; // ainda esperando
}

// tick de pesca chamado por runWorldTick
static void fishTick() {
    if (!gFishCast) return;
    // vanilla: a cada 20 ticks (1s) verifica se ha bolhas e se deve puxar
    // Vanilla timing:
    // - 5-30 segundos antes de peixe morder
    // - Bolhas aparecem em 3 velocidades: rápido (5s), médio (15s), lento (30s)
    // - Player deve puxar quando as bolhas aparecerem
    
    // Simplificado: a cada 20 ticks (1s) avançamos o tempo e verificamos pull
    if (gWorldTick % 20 == 0) {
        // A cada segundo: verificar se deve puxar automaticamente
        // Ou o player pode clicar direito novamente para puxar antes
        if (gWorldTick - gFishTick >= 100) { // apos 5s (50 ticks) chance de bolhas
            // Em vanilla, apos 5s aparecem bolhas rápidas, apos 15s médias, apos 30s lentas
            // Aqui simplificado: apos 1s ja podemos puxar e pegar peixe
        }
        // Verificar se jogador puxou (gFishPull seria chamado pelo input handler)
        // Se passaram 30s sem pull, timeout e linha some
        if (gWorldTick - gFishTick >= 600) { // 30s vanilla max
            gFishCast = 0;
        }
    }
}

// -------------------------------------------------------
// Uso de item geral - detecta vara de pesca automaticamente
// -------------------------------------------------------
static bool useItemUse(Slot& s, const float* eye, const float* dir, bool rpt) {
    if (!s.id) return false;
    // 1. Vara de pesca: clique direito em agua lança linha
    const int rodId = cxId("fishing_rod"); if (s.id == rodId) {
        // Se ja estiver pescando, tenta puxar; se nao estiver, lança
        if (gFishCast) {
            return fishPull(s); // puxar linha
        } else {
            return fishCast(s, eye, dir); // lançar linha
        }
    }
    // 2. Tesoura (ja tratado em shearUse via main_loop) - sem mensagem de chat
    // 3. Comida / animal (ja tratado em breedUse)
    // 4. Balde (ja tratado em bucketUse)
    // 5. Outro: nada
    return false;
}
// -------------------------------------------------------

// Quando o jogador pressiona o botão de uso (clique direito)
// O main_loop.inc chama useItemUse, que por sua vez chama fishCast/fishPull
// O fishTick roda a cada tick verificando o tempo
})