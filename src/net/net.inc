// ---------- multiplayer (UDP, LAN / ZeroTier / IP direto; PC Windows, Linux e Android) ----------
// A rede so abre pelo menu: Multiplayer > Hospedar LAN / lista / Conexao Direta, ou pause > "Abrir para LAN" (descoberta e lista em netlan.inc).
// Linha de comando (opcional): --join IP[:porta] | --host (abre o 1o mundo jogado para LAN) | --port N
// Sincroniza: jogadores (posição, mira, item, braço), blocos quebrados/colocados, drops, pickup e chat.
#ifdef _WIN32   // Winsock (headers já incluídos em main.cpp); Linux usa sockets POSIX
typedef int socklen_t;
static void netSockInit() { static bool done = false; if (!done) { WSADATA w; WSAStartup(MAKEWORD(2, 2), &w); done = true; } }
static void netSockNonBlock(int s) { u_long m = 1; ioctlsocket((SOCKET)s, FIONBIO, &m); }
static void netSockClose(int s) { closesocket((SOCKET)s); }
#else
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <fcntl.h>
#include <unistd.h>
static void netSockInit() {}
static void netSockNonBlock(int s) { fcntl(s, F_SETFL, fcntl(s, F_GETFL, 0) | O_NONBLOCK); }
static void netSockClose(int s) { close(s); }
#endif
// patchMP.2: host com 2+ interfaces (ex.: Wi-Fi + cabo na mesma rede): o kernel escolhia sozinho o IP de ORIGEM da resposta, diferente do IP que o convidado procurou;
// o firewall do Windows (e roteadores) descartam resposta UDP vinda de outro IP -> \"nao conecta\". Linux: IP_PKTINFO responde pelo MESMO IP em que o pacote chegou.
#ifndef _WIN32
#include <sys/uio.h>
static bool netPktInfoOn(int s) { int one = 1; return setsockopt(s, IPPROTO_IP, IP_PKTINFO, &one, sizeof one) == 0; }
static int netRecvFrom(int s, uint8_t* buf, int cap, sockaddr_in& from, socklen_t& fl, uint32_t& lip) {   // lip = IP local (rede) em que chegou; 0 = desconhecido
    lip = 0; iovec iov{buf, (size_t)cap}; alignas(cmsghdr) char cb[128]; msghdr m{}; m.msg_name = &from; m.msg_namelen = fl; m.msg_iov = &iov; m.msg_iovlen = 1; m.msg_control = cb; m.msg_controllen = sizeof cb;
    const int n = (int)recvmsg(s, &m, 0); if (n < 0) return n; fl = m.msg_namelen;
    for (cmsghdr* c = CMSG_FIRSTHDR(&m); c; c = CMSG_NXTHDR(&m, c)) if (c->cmsg_level == IPPROTO_IP && c->cmsg_type == IP_PKTINFO) { in_pktinfo pi; memcpy(&pi, CMSG_DATA(c), sizeof pi); lip = pi.ipi_spec_dst.s_addr ? pi.ipi_spec_dst.s_addr : pi.ipi_addr.s_addr; }
    return n;
}
static int netSendFrom(int s, const void* d, int n, const sockaddr_in& to, uint32_t lip) {
    if (!lip) return (int)sendto(s, d, n, 0, (const sockaddr*)&to, sizeof to);
    iovec iov{(void*)d, (size_t)n}; alignas(cmsghdr) char cb[CMSG_SPACE(sizeof(in_pktinfo))]; memset(cb, 0, sizeof cb); msghdr m{}; m.msg_name = (void*)&to; m.msg_namelen = sizeof to; m.msg_iov = &iov; m.msg_iovlen = 1; m.msg_control = cb; m.msg_controllen = sizeof cb;
    cmsghdr* c = CMSG_FIRSTHDR(&m); c->cmsg_level = IPPROTO_IP; c->cmsg_type = IP_PKTINFO; c->cmsg_len = CMSG_LEN(sizeof(in_pktinfo)); in_pktinfo pi; memset(&pi, 0, sizeof pi); pi.ipi_spec_dst.s_addr = lip; memcpy(CMSG_DATA(c), &pi, sizeof pi);
    const int r = (int)sendmsg(s, &m, 0); return r < 0 ? (int)sendto(s, d, n, 0, (const sockaddr*)&to, sizeof to) : r;
}
#else
static bool netPktInfoOn(int) { return false; }
static int netRecvFrom(int s, uint8_t* buf, int cap, sockaddr_in& from, socklen_t& fl, uint32_t& lip) { lip = 0; return (int)recvfrom(s, (char*)buf, cap, 0, (sockaddr*)&from, &fl); }
static int netSendFrom(int s, const void* d, int n, const sockaddr_in& to, uint32_t) { return (int)sendto(s, (const char*)d, n, 0, (const sockaddr*)&to, sizeof to); }
#endif
static sockaddr_in gRxFrom; static uint32_t gRxLip = 0;   // origem e IP local do datagrama em tratamento (netPoll, so no host)
#include <deque>
#include <map>
enum { NP_HELLO = 1, NP_WELCOME, NP_STATE, NP_BLOCKS, NP_DROP, NP_DROPSET, NP_BYE, NP_CHAT, NP_KICK, NP_MON, NP_MONF, NP_CHEST, NP_CHESTREQ, NP_BOAT, NP_BOATDEL, NP_BOATHIT, NP_ENDER, NP_ENDERREQ, NP_PVP, NP_DEATH, NP_HURT, NP_ARROW, NP_PRIV, NP_TPTO, NP_GIVE, NP_ROSTER, NP_NICKREQ, NP_SYS, NP_SKIN, NP_PING, NP_PONG, NP_MOBS, NP_MOBHIT, NP_MOBDMG, NP_EGG, NP_EGGHATCH, NP_NBT, NP_CHUNKREQ, NP_CHUNK, NP_KILL, NP_OPS, NP_TIME, NP_BOOM, NP_TNT, NP_PROP, NP_EXPL, NP_BOLT, NP_DRAGON, NP_DRAGONHIT, NP_DRAGONBITE, NP_FBALL, NP_SIGN, NP_XSTATE, NP_MOBSPAWN, NP_TNTREQ, NP_TYPING, NP_VOICE, NP_MOBUSE, NP_BOATPAX, NP_CAPE, NP_FALL, NP_CARTS, NP_MODMSG };   // patchApi.4: NP_MODMSG = mensagem generica de modulo (api::net)
static void jukeNetEdit(int x, int y, int z, int id, int meta);   // jukebox.inc
static const int NET_VER = 55, NET_DISC_PORT = 47778, NET_MAXP = 8;   // NET_VER 55 (BUG-046c): NP_MOBUSE item por nome. NET_VER 54 (BUG-046b): drop/held/worn com id por nome (int32, netWireId). NET_VER 53 (patchSleep.1): NP_STATE sf bit 2 = dormindo ha 100+ ticks (todos precisam dormir para amanhecer) e dimensao 3 (Rubra); NET_VER 50: NP_CAPE (capa do jogador: dono u8, tipo u8 [0 nenhuma, 1 pronta, 2 arquivo/GIF], id u8, geracao u8, nch u16, idx u16, len u16, dados; tipo 2 = quadros RGB332 + PackBits em ate ~130 pacotes de 1000 bytes; host repassa); NET_VER 49: NP_SKIN leva 1 byte de bracos finos (slim) apos o indice; NET_VER 48: bote grande de 4 removido (lotacao 2; tipo >= 6 vira normal); NET_VER 46: bote com 4 jogadores (NP_BOAT leva 3 passageiros i8 no fim; NP_BOATPAX: id i32, quem i8, entrou u8); NET_VER 45: NP_BOATPAX (2 jogadores); NET_VER 44: NP_MOBUSE (convidado -> host: alimentar/tosquiar um mob: uid i32, acao u8 [1 comida, 2 tesoura], item i32; o host valida distancia e aplica); NET_VER 43: plataforma do jogador (0 Windows, 1 Linux, 2 Android, 3 Raspberry) no fim do NP_HELLO e depois do time de cada jogador no NP_ROSTER (icone ao lado do nick); NET_VER 42: NP_PVP leva a origem do atacante (x,z float) no fim (recuo certo quando bate o extra do split); NET_VER 41: NP_VOICE (voice chat: seq uint16 + 320 bytes u-law 8 kHz, so o jogador do teclado; o host repassa); NET_VER 39: NP_TYPING (1 byte: 1 = abriu o chat, 0 = fechou; mostra "..." no nome); NET_VER 38: NP_MOBSPAWN (convidado -> host: ovo de spawn: tipo, x y z, yaw, dim) e NP_TNTREQ (convidado -> host: acender TNT com isqueiro: x y z, dim); NET_VER 37: NP_PVP com alvo = id | ((k+1)<<4) (PvP contra extras do split); NET_VER 36: NP_XSTATE (jogadores extras do split screen de um cliente: k + ligado + o mesmo corpo do NP_STATE; so visual, chave 1000+id*4+k em remotesX); NET_VER 33: NP_EXPL (nuvem da explosao em convidados) e mob novo M_MOOSH = tipo 13; NET_VER 30: mob novo (M_BLAZE = tipo 9); 29: NP_PROP (props do Decocraft: colocar/remover/trocar/sincronizar ao entrar), id de item e de drop em uint16 (ids de props passam de 32767) e NP_STATE leva o estado sentado no fim. 28: edicoes de bloco reenviadas 2x (150 ms entre elas) com o valor atual: pacote UDP perdido nao deixa mais bloco fantasma. 27: NP_BOOM (host -> vitima: dano e recuo de explosao: TNT/creeper) e NP_TNT (host -> todos: TNT acesa, so para o convidado desenhar). 26: NP_TIME (host -> todos a cada 1 s e ao mudar: hora do mundo + ciclo; operador convidado manda o comando ao host) e NP_TPTO leva +1 byte (dimensao de destino). 25: NP_EGG leva 1 byte a mais (kind: 0 ovo, 1 perola do Ender). 24: NP_KILL (op/host mata um jogador) e NP_OPS (host -> todos: ids dos operadores); o host repassa TPTO/GIVE/KILL de convidados operadores ao alvo. 23: NP_CHUNKREQ/NP_CHUNK (o convidado pede ao host cada chunk do SAVE do host - mapa importado, edicoes de sessoes antigas - em fragmentos de 1200 bytes; sem isso o convidado gerava o terreno so pela seed e via outro mundo). 22: NP_NBT (texto do NBT de uma pilha, em fragmentos de ate 1000 bytes: hash, tamanho, deslocamento) e campo opcional no FIM de NP_CHEST/NP_ENDER/NP_DROP com o hash do NBT de cada pilha. 21: NP_ARROW tipo 3 (flecha do dono cravou: ponto + direcao, a copia remota cola igual). 20: NP_ARROW tipo 2 (flecha cravada recolhida: some nos outros) e flags no byte final do tipo 0 (bit1 recolhivel, bit2 so criativo). 19: NP_EGGHATCH (convidado -> host: pede galinha(s) do ovo). 18: NP_EGG (ovo arremessado, so visual nos outros). 16: NP_MOBS (host -> todos: estado dos mobs), NP_MOBHIT (convidado -> host: golpe em mob), NP_MOBDMG (host -> jogador: dano de mob). 15: NP_PING/NP_PONG (host mede o ping de cada convidado) e NP_ROSTER leva o ping (uint16, ms) depois de cada nick. 14: NP_SKIN (pixels da skin 64x64 em 16 pacotes: dono, indice, 1024 bytes). 13: WELCOME leva o nome final do convidado; NP_ROSTER (host -> todos: id+nick), NP_NICKREQ (/nick de convidado), NP_SYS (erro do host). 12: NP_PRIV/NP_TPTO/NP_GIVE (tell, puxar, give por nick). 11: HELLO leva o nome do jogador e WELCOME o do host
enum { NJ_IDLE, NJ_CONNECTING, NJ_WELCOMED, NJ_INGAME, NJ_FAILED };   // estado do convidado: tela "Conectando" -> mundo -> jogando
static int gJoin = NJ_IDLE, gNetPort = 47777, gJoinCreative = 0; static std::string gJoinMsg, gCliJoin;
static bool gGuestReady = false, gHostPending = false, gHostNext = false, gCliHost = false;
static Uint32 gJoinT0 = 0; static int64_t gJoinSeed = 0; static int32_t gJoinTime = 0; static float gJoinPos[3] = {8.5f, 0, 8.5f}; static double gNetPos[3] = {8.5, 0, 8.5};
static void netStop(); static void lanTick(Uint32 now);
static void mpResRecord(const std::string& nick, int dim, double x, double y, double z); static bool mpResGet(const std::string& nick, int& dim, double& x, double& y, double& z);   // menu.inc: onde cada convidado parou (saves/<mundo>/mp_players.txt)   // netlan.inc
struct NBuf {
    uint8_t d[1400]; int n = 0, r = 0;
    template <class T> void put(T v) { if (n + (int)sizeof(T) <= (int)sizeof d) { memcpy(d + n, &v, sizeof(T)); n += sizeof(T); } }
    template <class T> T get() { T v{}; if (r + (int)sizeof(T) <= n) { memcpy(&v, d + r, sizeof(T)); r += sizeof(T); } return v; }
};
static void voiceNetRecv(NBuf& b, int sender); static void voiceTick(Uint32 now);   // voice.inc
static void modNetRecv(NBuf& b, int sender);   // api.inc (patchApi.4)
static void modNetJoin(int id);   // api.inc (patchApi.5)
static void modNetLeave(int id);   // api.inc (patchApiNet.1)
struct NetPeer { sockaddr_in a; Uint32 seen; int id; std::deque<NBuf> q; bool synced = false; std::string name; int ping = -1; int plat = 0; uint32_t lip = 0; };
static std::map<int, std::string> gNetNames; static std::map<int, int> gNetPing;   // id -> ping em ms (convidado: vem no NP_ROSTER; host: medido com PING/PONG)
static int netPingOf(int id);   // abaixo   // convidado: id -> nick (lista que o host manda em NP_ROSTER)
static std::string gNetNickOv, gNickPending;   // nick atribuido pelo host nesta sessao (nao vai pro profile.cfg) / /nick pedido e ainda nao confirmado
static std::string gHostPlName;   // nome do host (vem no WELCOME)
static int gSleepT = 0; static float gSleepYaw = 0;   // patchNet.2: dormindo (movido de propsys.inc: netSendState envia a pose deitada)
static bool gSeated = false; static double gSeatPx = 0, gSeatPy = 0, gSeatPz = 0; static float gSeatYaw = 0;   // patchProp.6: sentado numa cadeira (prop identificado por x,y,z); gSeatYaw = direcao do corpo (graus, mesma convencao do bodyYaw)
struct RState { double x, y, z; float yaw, pitch, swing; int held; bool sneak; uint8_t ely = 0; bool sit = false, sleep = false, sleepFull = false; float sitYaw = 0; int worn[4] = {0, 0, 0, 0}; };   // ely: bit0 = veste elitra, bit1 = planando
// Jogador remoto: simulado a cada tick (20/s) com a MESMA lógica do jogador local (corpo, membros, balanço) e interpolado com partialTicks.
struct RemotePl {
    double x = 0, y = 0, z = 0, px = 0, py = 0, pz = 0; float yaw = 0, pyaw = 0, pitch = 0, ppitch = 0;
    float bodyYaw = 0, pBodyYaw = 0, limbSwing = 0, limbAmt = 0, pLimbAmt = 0, ageTicks = 0, swing = 0, lastRecvSwing = 0;
    int gm = 0, bow = -1, held = 0, deathT = -1, hurtT = 0; bool sneak = false, swinging = false, init = false; Uint32 seen = 0; std::deque<RState> q;
    uint8_t ely = 0; float elyTicks = 0; ElySm elySm; bool sit = false, sleep = false, sleepFull = false; float sitYaw = 0; int worn[4] = {0, 0, 0, 0};   // worn: armadura (ids uint16, patchNet.3)
      // sit: sentado numa cadeira (o corpo fica virado para sitYaw)
    int dim = 0;   // dimensao em que o jogador remoto esta (0 superficie, 1 Nether, 2 End); quem esta em outra dimensao nao e desenhado nem alvejavel
};
static void mobUseRecv(NBuf& b, int sender); static void mobSyncRecv(NBuf& b); static void mobSyncHitRecv(NBuf& b, int sender); static void mobDmgRecv(NBuf& b);   // mobsync.inc
static void arrowNetRecv(NBuf& b, int sender);   // bow.inc
static void signNetRecv(NBuf& b); static void signNetSyncPeer(struct NetPeer& p);   // sign.inc (patchSign.2: NET_VER 35 = NP_SIGN)
static void propNetRecv(NBuf& b, int sender); struct NetPeer; static void propNetSyncPeer(NetPeer& p);   // propsys.inc (patchProp.6)
static void eggNetRecv(NBuf& b, int sender);   // egg.inc
static void eggHatchRecv(NBuf& b, int sender);   // egg.inc
static void pvpReceive(int from, int dmg, float kx, float kz, float kb, float oax, float oaz);   // pvp.inc
static void split2PvpReceive(int k, int from, int dmg, float kx, float kz, float kb, float oax, float oaz);   // splitscreen.inc
static void chestNetRecv(NBuf& b); static void chestNetReq(NBuf& b); static void enderNetRecv(NBuf& b, int sender); static void enderNetReq(int sender);   // chest.inc: conteudo de bau (NP_CHEST) e pedido do convidado (NP_CHESTREQ)
static void monNetRecv(NBuf& b); static void monNetSync(NetPeer& p); static void monFrameRecv(NBuf& b);   // modules/monitor
struct BlockEdit { int x, y, z, id; int meta = 0; };
static bool gNetReseed = false;   // pede ao loop principal para recolocar o jogador acima do terreno novo
static int netSock = -1; static bool netHost = false, netConn = false;
static bool pregenGuest() { return netOn && !netHost; }   // patchPregen.1: convidado nao pre-gera (o host manda os chunks)
static sockaddr_in netHostAddr; static SDL_Window* netWin = nullptr;
static std::vector<NetPeer> peers; static std::map<int, RemotePl> remotes;
static std::map<int, RemotePl> remotesX;   // patchSplit.3: jogadores do split screen de OUTROS clientes (so desenho/nametag; nao entram em PvP, mobs, colisao)
static int netXKey(int sender, int k) { return 1000 + sender * 4 + k; }
#if defined(BL_RPI)
#define BL_PLAT 3
#elif defined(__ANDROID__)
#define BL_PLAT 2
#elif defined(_WIN32)
#define BL_PLAT 0
#else
#define BL_PLAT 1
#endif
static std::map<int, int> gNetPlat;   // patchPlat.1: id -> plataforma (convidado: vem no NP_ROSTER; host: do HELLO)
static int platOf(int id) { if (id >= 1000) id = (id - 1000) / 4; if (id == netSelf) return BL_PLAT; auto it = gNetPlat.find(id); return it == gNetPlat.end() ? -1 : it->second; }
static GLuint platTex(int p) {   // icone 64x64 em assets/ui/platform (carrega na 1a vez)
    static GLuint t[4] = {0, 0, 0, 0}; static bool tried[4] = {false, false, false, false}; if (p < 0 || p > 3) return 0;
    if (!tried[p]) { tried[p] = true; static const char* const N[4] = {"windows", "linux", "android", "raspberry"};
        std::vector<uint8_t> px; int w = 0, h = 0; if (loadPNG((std::string("assets/ui/platform/") + N[p] + ".png").c_str(), px, w, h)) {
            glGenTextures(1, &t[p]); glBindTexture(GL_TEXTURE_2D, t[p]); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
            glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, px.data()); } }
    return t[p];
}
static int netBaseId(int id) { return id >= 1000 ? (id - 1000) / 4 : id; }
static std::unordered_map<int64_t, int> netEdits, netPend;   // edits conhecidas / edits em chunks ainda não carregados. Valor = id | meta << 16
static inline int netPackEdit(int id, int meta) { return (id & 0xFFFF) | ((meta & 0xFF) << 16); }
static inline int netEditId(int v) { return v & 0xFFFF; }
static inline int netEditMeta(int v) { return (v >> 16) & 0xFF; }
static Uint32 netLastHello = 0, netLastRec = 0, netHostSeen = 0;

static NBuf netMk(int type) { NBuf b; b.put<uint8_t>((uint8_t)type); b.put<uint8_t>((uint8_t)netSelf); return b; }
static void netTo(const sockaddr_in& a, const NBuf& b) {
    uint32_t lip = 0;
    if (netHost) { bool f = false; for (const NetPeer& q : peers) if (q.a.sin_addr.s_addr == a.sin_addr.s_addr && q.a.sin_port == a.sin_port) { lip = q.lip; f = true; break; }
        if (!f && a.sin_addr.s_addr == gRxFrom.sin_addr.s_addr && a.sin_port == gRxFrom.sin_port) lip = gRxLip; }
    netSendFrom(netSock, b.d, b.n, a, lip);
}
static void netBroadcast(const NBuf& b) {
    if (netSock < 0) return;
    if (netHost) { for (auto& p : peers) netTo(p.a, b); } else if (netConn) netTo(netHostAddr, b);
}
static std::string netName() { if (!gNetNickOv.empty()) return gNetNickOv; if (!gPlayerName.empty()) return gPlayerName; return netSock < 0 ? "Jogador" : "Jogador " + std::to_string(netSelf + 1); }
static void netPutName(NBuf& b) { const std::string n = netName().substr(0, 40); b.put<uint8_t>((uint8_t)n.size()); for (char ch : n) b.put<uint8_t>((uint8_t)ch); }
static std::string netGetName(NBuf& b) { const int l = b.get<uint8_t>(); std::string s; for (int i = 0; i < l; i++) s += (char)b.get<uint8_t>(); return profClean(s); }
static void netResRecordId(int id);   // definida depois de remotes
static std::map<int, Uint32> gNetTyping;   // id de rede -> instante em que abriu o chat (indicador "digitando")
static std::string netLabel(int id) {   // nome de um jogador pelo id de rede (0 = host)
    if (id >= 1000) return netLabel(netBaseId(id)) + " (J" + std::to_string((id - 1000) % 4 + 2) + ")";
    if (id == netSelf) return netName(); { auto it = gNetNames.find(id); if (it != gNetNames.end() && !it->second.empty()) return it->second; }
    if (id == 0 && !gHostPlName.empty()) return gHostPlName;
    for (const NetPeer& p : peers) if (p.id == id && !p.name.empty()) return p.name;
    return "Jogador " + std::to_string(id + 1);
}
// ---- botes (boat.inc): autoridade = quem monta (ou o host se ninguém); os outros recebem NP_BOAT e interpolam ----
static NBuf boatNetPacket(const BoatEnt& e) {
    NBuf b = netMk(NP_BOAT); b.put<int32_t>(e.id); b.put<uint8_t>((uint8_t)e.type);
    b.put<double>(e.x); b.put<double>(e.y); b.put<double>(e.z); b.put<float>(e.yaw); b.put<float>(e.damage);
    b.put<uint8_t>((uint8_t)std::max(0, std::min(255, e.timeSinceHit))); b.put<uint8_t>((uint8_t)((e.paddle[0] ? 1 : 0) | (e.paddle[1] ? 2 : 0))); b.put<uint8_t>((uint8_t)e.status);
    b.put<int8_t>((int8_t)e.fwdDir); b.put<int8_t>((int8_t)e.rider); for (int k = 0; k < 3; k++) b.put<int8_t>((int8_t)e.pax[k]);
    return b;
}
static void boatNetSend(const BoatEnt& e) { if (netOn) netBroadcast(boatNetPacket(e)); }
static void boatNetRecv(NBuf& b) {
    const int id = b.get<int32_t>(), ty = b.get<uint8_t>(); BNState s{};
    s.x = b.get<double>(); s.y = b.get<double>(); s.z = b.get<double>(); s.yaw = b.get<float>(); s.damage = b.get<float>();
    s.hit = b.get<uint8_t>(); s.flags = b.get<uint8_t>(); s.status = b.get<uint8_t>(); s.fwd = b.get<int8_t>(); s.rider = b.get<int8_t>(); for (int k = 0; k < 3; k++) s.pax[k] = b.get<int8_t>();
    boatNetApply(id, ty, s);
}
static void boatNetPax(int id, bool on) { if (!netOn) return; NBuf b = netMk(NP_BOATPAX); b.put<int32_t>(id); b.put<int8_t>((int8_t)netSelf); b.put<uint8_t>(on ? 1 : 0); netBroadcast(b); }   // patchBoat2.1: passageiro entra/sai/avisa que continua
static void boatNetDel(int id) { if (!netOn) return; NBuf b = netMk(NP_BOATDEL); b.put<int32_t>(id); netBroadcast(b); }
static void boatNetHit(int id, float dmg, bool creative) { if (!netOn) return; NBuf b = netMk(NP_BOATHIT); b.put<int32_t>(id); b.put<float>(dmg); b.put<uint8_t>(creative ? 1 : 0); netBroadcast(b); }
static bool boatNetAlive(int id) { if (!netHost || id == netSelf) return true; for (const NetPeer& p : peers) if (p.id == id) return true; return false; }   // so o host confere
static int netPingOf(int id) {   // ping em ms de um jogador; -1 = desconhecido. Host = 0 para si mesmo
    if (id == 0 && netHost) return 0;
    if (netHost) { for (const NetPeer& p : peers) if (p.id == id) return p.ping; return -1; }
    auto it = gNetPing.find(id); return it == gNetPing.end() ? -1 : it->second;
}
static void netSendChat(const std::string& s) {
    if (!netOn) return;
    NBuf b = netMk(NP_CHAT); const int l = (int)std::min<size_t>(s.size(), 250); b.put<uint8_t>((uint8_t)l);
    for (int i = 0; i < l; i++) b.put<uint8_t>((uint8_t)s[i]);
    netBroadcast(b);
}
static void netSay(const std::string& s) { chatAdd(s, 0xFFFF55); if (netHost) netSendChat(s); }
static void resetWorldData();
// ids do pack dependem do resource pack de cada máquina: na rede o bloco vai como hash do nome do arquivo (bit 30 ligado)
static int32_t netWireId(int id) { if (id >= MOD0 && id < 256 && !modKey[id].empty()) return (int32_t)(0x80000000u | netFnvMod(modKey[id])); return isPk(id) ? (int32_t)(0x40000000u | netFnvPk(PK[id - PK0].file)) : id; }
static int netUnwireId(int32_t v) { if (v < 0) { auto im = gModByHash.find((uint32_t)v & 0x7FFFFFFFu); return im == gModByHash.end() ? -1 : im->second; }   if (!(v & 0x40000000)) { if (v >= MOD0 && v < 256 && modName[v].empty()) return -1; return v; }   auto it = gPkByHash.find((uint32_t)v & 0x3FFFFFFFu); return it == gPkByHash.end() ? -1 : it->second; }   // BUG-046: id de mod que este cliente nao tem = desconhecido (vira pedra no chunk, ignorado nas edicoes) em vez de derrubar
static void netPutEdit(NBuf& b, const BlockEdit& e) { b.put<int32_t>(e.x); b.put<int32_t>(e.y); b.put<int32_t>(e.z); b.put<int32_t>(netWireId(e.id)); b.put<uint8_t>((uint8_t)e.meta); }
static std::unordered_map<int64_t, uint8_t> gEditRepeat;   // v28: edicoes de bloco ainda a reenviar (UDP sem confirmacao: um pacote perdido deixava bloco fantasma/pistao preso no outro lado)
static bool gNetBatch = false; static std::vector<BlockEdit> gNetBatchQ;   // patch5.74: lote de edicoes (1 pacote por 80 blocos em vez de 1 por bloco)
static void netBatchBegin() { gNetBatch = true; }
static int netBatchEnd() {   // envia o lote acumulado em pacotes de 80 e agenda o reenvio (UDP) de cada celula; devolve quantos pacotes
    gNetBatch = false; int np = 0; std::vector<BlockEdit> q; q.swap(gNetBatchQ);
    for (size_t i = 0; i < q.size(); i += 80) {
        NBuf b = netMk(NP_BLOCKS); const size_t c = std::min<size_t>(80, q.size() - i); b.put<uint8_t>((uint8_t)c);
        for (size_t k = 0; k < c; k++) netPutEdit(b, q[i + k]);
        netBroadcast(b); np++;
    }
    for (const BlockEdit& e : q) if (gEditRepeat.size() < 20000) gEditRepeat[k3(e.x, e.y, e.z)] = 2;
    return np;
}
static void netSendBlock(int x, int y, int z, int id, int meta) {   // (valor padrao de meta = 0 na declaracao antecipada em models.inc)
    y += gDim << 10;   // a dimensao viaja no bit 10 de y (0 = superficie, 1 = Nether)
    netEdits[k3(x, y, z)] = netPackEdit(id, meta);
    if (!netOn) return;
    if (gNetBatch) { gNetBatchQ.push_back({x, y, z, id, meta}); return; }   // patch5.74: dentro de uma explosao, junta e envia em lote (netBatchEnd)
    NBuf b = netMk(NP_BLOCKS); b.put<uint8_t>(1); netPutEdit(b, {x, y, z, id, meta}); netBroadcast(b);
    if (gEditRepeat.size() < 20000) gEditRepeat[k3(x, y, z)] = 2;   // mais 2 envios (com o valor ATUAL da celula, entao nao desfaz edicao mais nova)
}

// ---- NBT de pilha na rede: o texto vai UMA vez em NP_NBT (fragmentos) e os pacotes de bau/drop levam so o hash (u32). Cache hash -> texto nos dois lados.
// Hash desconhecido (pacote perdido) vira "?<hash>": a pilha guarda o marcador, e ao reenviar o hash o outro lado (que tem o texto) reconhece.
static std::map<uint32_t, std::string> gNbtCache;
struct NbtAsm { std::string buf; std::vector<bool> got; };
static std::map<uint32_t, NbtAsm> gNbtAsm;
static uint32_t nbtHash(const std::string& s) {   // 0 = sem NBT
    if (s.empty()) return 0;
    if (s[0] == '?') return (uint32_t)strtoul(s.c_str() + 1, nullptr, 10);
    uint32_t h = 2166136261u; for (unsigned char c : s) { h ^= c; h *= 16777619u; } return h ? h : 1u;
}
static std::string nbtResolve(uint32_t h) {
    if (!h) return std::string();
    auto it = gNbtCache.find(h); return it != gNbtCache.end() ? it->second : "?" + std::to_string(h);
}
static const int NBT_FRAG = 1000;
static std::vector<NBuf> nbtFragments(const std::string& s) {   // NP_NBT: hash, tamanho total, deslocamento, tamanho do pedaco, bytes
    std::vector<NBuf> o; const uint32_t h = nbtHash(s);
    for (size_t off = 0; off < s.size(); off += NBT_FRAG) {
        const size_t len = std::min((size_t)NBT_FRAG, s.size() - off);
        NBuf b = netMk(NP_NBT); b.put<uint32_t>(h); b.put<uint16_t>((uint16_t)s.size()); b.put<uint16_t>((uint16_t)off); b.put<uint16_t>((uint16_t)len);
        for (size_t i = 0; i < len; i++) b.put<uint8_t>((uint8_t)s[off + i]);
        o.push_back(b);
    }
    return o;
}
static void netSendNbt(const std::string& s) {   // manda o texto (se for real e couber) antes do pacote que o referencia
    if (!netOn || s.empty() || s[0] == '?' || s.size() > 60000) return;
    gNbtCache[nbtHash(s)] = s;
    for (const NBuf& b : nbtFragments(s)) netBroadcast(b);
}
static void nbtNetRecv(NBuf& b) {
    const uint32_t h = b.get<uint32_t>(); const int tot = b.get<uint16_t>(), off = b.get<uint16_t>(), len = b.get<uint16_t>();
    if (!h || tot <= 0 || off < 0 || len <= 0 || off + len > tot || b.n - b.r < len || off % NBT_FRAG != 0 || gNbtCache.count(h)) return;
    NbtAsm& a = gNbtAsm[h]; if ((int)a.buf.size() != tot) { a.buf.assign(tot, 0); a.got.assign((tot + NBT_FRAG - 1) / NBT_FRAG, false); }
    for (int i = 0; i < len; i++) a.buf[off + i] = (char)b.get<uint8_t>();
    a.got[off / NBT_FRAG] = true;
    for (bool g : a.got) if (!g) return;
    if (nbtHash(a.buf) == h) gNbtCache[h] = a.buf;   // so aceita se o texto confere com o hash
    gNbtAsm.erase(h);
}
static NBuf netDropPacket(const DropEnt& d) {
    NBuf b = netMk(NP_DROP); b.put<uint32_t>(d.nid);
    b.put<float>((float)d.x); b.put<float>((float)d.y); b.put<float>((float)d.z); b.put<float>((float)d.vx); b.put<float>((float)d.vy); b.put<float>((float)d.vz);
    b.put<int32_t>(netWireId(d.id)); b.put<int16_t>((int16_t)d.n); b.put<int16_t>((int16_t)d.delay);
    b.put<uint32_t>(nbtHash(d.nbt));   // campo opcional no fim: hash do NBT da pilha (0 = nenhum)
    return b;
}
static bool netRemotePos(int id, float pt, double* o) {
    auto it = remotes.find(id); if (it == remotes.end() || !it->second.init) return false; const RemotePl& r = it->second;
    o[0] = r.px + (r.x - r.px) * pt; o[1] = r.py + (r.y - r.py) * pt; o[2] = r.pz + (r.z - r.pz) * pt; return true;
}
static void netSendDrop(const DropEnt& d) { if (netOn) { netSendNbt(d.nbt); netBroadcast(netDropPacket(d)); } }
static void netSendDropSet(uint32_t nid, int n, int picker) {
    if (!netOn) return;
    NBuf b = netMk(NP_DROPSET); b.put<uint32_t>(nid); b.put<int16_t>((int16_t)n); b.put<uint8_t>((uint8_t)picker); netBroadcast(b);
}
static void netApplyEdit(int x, int y, int z, int id, int meta = 0) {
    netEdits[k3(x, y, z)] = netPackEdit(id, meta);
    if (((y >> 10) & 3) != gDim || !getC(fdiv(x, CW), fdiv(z, CW))) { netPend[k3(x, y, z)] = netPackEdit(id, meta); return; }   // outra dimensao ou chunk ainda nao carregado: fica pendente
    y &= 1023;
    const int old = getB(x, y, z); if (old == id && getM(x, y, z) == meta) return;
    if (id == AIR && old) spawnBreak(x, y, z, old);
    if (isLogB(old) || isLeafB(old)) { keepLeaves.erase(k3(x, y, z)); }
    gNoBlockHooks = true; setBM(x, y, z, id, meta); gNoBlockHooks = false;   // a cascata (queda de tocha etc.) ja veio como edicoes de quem editou
    if (isLeafB(id)) keepLeaves.insert(k3(x, y, z));
    if (isLogB(old) || isLeafB(old)) leafNeighbors(x, y, z);
}
static void propNetRepeatTick(Uint32 now);
static int netEditRepeatTick(Uint32 now) {   // a cada 150 ms reenvia ate 80 edicoes pendentes (valor atual em netEdits); devolve quantas
    static Uint32 last = 0; if (now - last < 150) return 0; last = now;
    if (!netOn || gEditRepeat.empty()) { if (!netOn) gEditRepeat.clear(); return 0; }
    std::vector<BlockEdit> v; std::vector<int64_t> done;
    for (auto& kv : gEditRepeat) {
        if (v.size() >= 80) break;
        auto e = netEdits.find(kv.first); if (e != netEdits.end()) { int x, y, z; unk3(kv.first, x, y, z); v.push_back({x, y, z, netEditId(e->second), netEditMeta(e->second)}); }
        if (--kv.second == 0 || e == netEdits.end()) done.push_back(kv.first);
    }
    for (int64_t k : done) gEditRepeat.erase(k);
    if (!v.empty()) { NBuf b = netMk(NP_BLOCKS); b.put<uint8_t>((uint8_t)v.size()); for (const BlockEdit& e : v) netPutEdit(b, e); netBroadcast(b); }
    return (int)v.size();
}
static void netSyncPeer(NetPeer& p) {   // chamado quando o convidado ja carregou o mundo (HELLO "pronto"): edicoes de blocos + drops existentes
    std::vector<BlockEdit> v;
    for (auto& kv : netEdits) { int x, y, z; unk3(kv.first, x, y, z); v.push_back({x, y, z, netEditId(kv.second), netEditMeta(kv.second)}); }
    for (size_t i = 0; i < v.size(); i += 80) {
        NBuf b = netMk(NP_BLOCKS); const size_t c = std::min<size_t>(80, v.size() - i); b.put<uint8_t>((uint8_t)c);
        for (size_t k = 0; k < c; k++) netPutEdit(b, v[i + k]);
        p.q.push_back(b);
    }
    for (const DropEnt& d : DROPS) p.q.push_back(netDropPacket(d));
    for (const BoatEnt& e : BOATS) if (!e.dead && e.rider < 0) p.q.push_back(boatNetPacket(e));   // botes existentes
    monNetSync(p);   // URLs dos monitores
    propNetSyncPeer(p);   // props (Decocraft) ja colocados
    signNetSyncPeer(p);   // texto das placas
    modNetJoin(p.id);   // patchApi.5: modulos mandam o estado atual (api::net::onJoin + sendTo)
}
static void netKick(const sockaddr_in& to, const char* msg) {
    NBuf k = netMk(NP_KICK); const int l = (int)strlen(msg); k.put<uint8_t>((uint8_t)l); for (int i = 0; i < l; i++) k.put<uint8_t>((uint8_t)msg[i]); netTo(to, k);
}
static bool netNickTaken(const std::string& n, const NetPeer* except, const std::string* hostNm = nullptr) {   // host + convidados, sem diferenciar maiuscula
    if (nickEq(n, hostNm ? *hostNm : netName())) return true;
    for (const NetPeer& q : peers) if (&q != except && nickEq(q.name, n)) return true;
    return false;
}
// ---- sincronizacao de nick: o host manda a lista (id -> nick) a todos; convidado pede troca com NP_NICKREQ ----
static void netPutStr(NBuf& b, const std::string& t) { const int l = (int)std::min<size_t>(t.size(), 40); b.put<uint8_t>((uint8_t)l); for (int i = 0; i < l; i++) b.put<uint8_t>((uint8_t)t[i]); }
// ---- times (como o /team do Minecraft): o host decide quem esta em qual time e manda tudo no NP_ROSTER ----
static const char* const TEAM_COLOR[16] = {"black", "dark_blue", "dark_green", "dark_aqua", "dark_red", "dark_purple", "gold", "gray", "dark_gray", "blue", "green", "aqua", "red", "light_purple", "yellow", "white"};
static const unsigned TEAM_RGB[16] = {0x000000, 0x0000AA, 0x00AA00, 0x00AAAA, 0xAA0000, 0xAA00AA, 0xFFAA00, 0xAAAAAA, 0x555555, 0x5555FF, 0x55FF55, 0x55FFFF, 0xFF5555, 0xFF55FF, 0xFFFF55, 0xFFFFFF};
struct TeamDef { std::string name; int col; };
static std::vector<TeamDef> gTeams;                     // times existentes (convidado: copia do host)
static std::map<int, std::string> gTeamOfId;            // id de rede -> nome do time (convidado: copia do host)
static std::map<std::string, std::string> gTeamOfNick;  // so host/solo: nick (minusculo) -> time, como o scoreboard (quem troca de nick sai do time)
static std::string teamKey(std::string s) { for (char& c : s) c = (char)tolower((unsigned char)c); return s; }
static int teamFind(const std::string& n) { for (size_t i = 0; i < gTeams.size(); i++) if (nickEq(gTeams[i].name, n)) return (int)i; return -1; }
static std::string teamStrOf(int id) { auto it = gTeamOfId.find(id); return it == gTeamOfId.end() ? std::string() : it->second; }
static int teamIndexOf(int id) { const std::string t = teamStrOf(id); return t.empty() ? -1 : teamFind(t); }
static unsigned teamRgbOf(int id) { const int t = teamIndexOf(id); return t < 0 ? 0xFFFFFFu : TEAM_RGB[gTeams[t].col & 15]; }
static bool teamSame(int a, int b) { const int x = teamIndexOf(a); return x >= 0 && x == teamIndexOf(b); }
static void teamRebuild() {   // host/solo: recalcula "id -> time" a partir dos nicks de agora
    gTeamOfId.clear();
    auto put = [&](int id, const std::string& nm) { auto it = gTeamOfNick.find(teamKey(nm)); if (it != gTeamOfNick.end() && teamFind(it->second) >= 0) gTeamOfId[id] = it->second; };
    put(netHost ? 0 : netSelf, netName()); if (netHost) for (const NetPeer& p : peers) put(p.id, p.name.empty() ? "Jogador " + std::to_string(p.id + 1) : p.name);
}

// ---- v24: operadores (host sempre e op; /op e /deop so no host; lista em saves/ops.txt por nick; NP_OPS leva os ids online) ----
static std::set<std::string> gOpNicks; static std::set<int> gOpIds; static bool gOpsLoaded = false;
static std::string opLow(std::string s) { for (auto& ch : s) ch = (char)tolower((unsigned char)ch); return s; }
static void opsLoad() { if (gOpsLoaded) return; gOpsLoaded = true; if (FILE* f = fopen("saves/ops.txt", "rb")) { char ln[128]; while (fgets(ln, sizeof ln, f)) { std::string t = ln; while (!t.empty() && (t.back() == '\n' || t.back() == '\r')) t.pop_back(); if (!t.empty()) gOpNicks.insert(opLow(t)); } fclose(f); } }
static void opsSaveFile() { std::error_code ec; std::filesystem::create_directories("saves", ec); if (FILE* f = fopen("saves/ops.txt", "wb")) { for (auto& t : gOpNicks) fprintf(f, "%s\n", t.c_str()); fclose(f); } }
static bool isOp() { return !netOn || netHost || gOpIds.count(netSelf) > 0; }
static void opsSync() {   // host: recalcula quem e op (por nick) e avisa todos
    if (!netHost || !netOn) return; opsLoad(); gOpIds.clear(); gOpIds.insert(0);
    for (const NetPeer& p : peers) if (gOpNicks.count(opLow(p.name))) gOpIds.insert(p.id);
    NBuf b = netMk(NP_OPS); b.put<uint8_t>((uint8_t)gOpIds.size()); for (int i : gOpIds) b.put<uint8_t>((uint8_t)i); netBroadcast(b);
}
static void netRosterSend() {   // so o host
    if (!netHost || !netOn) return;
    teamRebuild();
    NBuf b = netMk(NP_ROSTER); b.put<uint8_t>((uint8_t)(peers.size() + 1));
    b.put<uint8_t>(0); netPutStr(b, netName()); b.put<uint16_t>(0); netPutStr(b, teamStrOf(0)); b.put<uint8_t>((uint8_t)BL_PLAT);
    for (const NetPeer& p : peers) { b.put<uint8_t>((uint8_t)p.id); netPutStr(b, p.name.empty() ? "Jogador " + std::to_string(p.id + 1) : p.name); b.put<uint16_t>((uint16_t)std::max(0, std::min(p.ping, 9999))); netPutStr(b, teamStrOf(p.id)); b.put<uint8_t>((uint8_t)p.plat); }
    b.put<uint8_t>((uint8_t)gTeams.size()); for (const TeamDef& t : gTeams) { netPutStr(b, t.name); b.put<uint8_t>((uint8_t)(t.col & 15)); }
    netBroadcast(b); opsSync();
}
static void netSysTo(int id, const std::string& t) { NBuf b = netMk(NP_SYS); b.put<uint8_t>((uint8_t)id); netPutStr(b, t); netBroadcast(b); }
static void netNameRecv(int type, int sender, NBuf& b) {
    if (type == NP_ROSTER) {
        if (netHost || sender != 0) return;
        gNetNames.clear(); gNetPing.clear(); gNetPlat.clear(); gTeamOfId.clear(); gTeams.clear(); const int n = b.get<uint8_t>();
        for (int i = 0; i < n; i++) { const int id = b.get<uint8_t>(); const std::string nm = netGetName(b); gNetNames[id] = nm; gNetPing[id] = b.get<uint16_t>(); { const std::string tn = netGetName(b); if (!tn.empty()) gTeamOfId[id] = tn; } gNetPlat[id] = std::max(0, std::min(3, (int)b.get<uint8_t>()));
            if (id == netSelf && !nm.empty()) { if (!gNickPending.empty() && nickEq(nm, gNickPending)) { gPlayerName = nm; profileSave(); } gNickPending.clear(); gNetNickOv = nm; } }
        { const int nt = b.get<uint8_t>(); for (int i = 0; i < nt && i < 16; i++) { TeamDef d; d.name = netGetName(b); d.col = b.get<uint8_t>() & 15; gTeams.push_back(d); } }
    } else if (type == NP_NICKREQ) {
        if (!netHost) return;
        NetPeer* q = nullptr; for (auto& p : peers) if (p.id == sender) q = &p; if (!q) return;
        const std::string nm = netGetName(b);
        if (!nickValid(nm)) { netSysTo(sender, "Nick inválido: use de 1 a 16 caracteres entre A-Z, a-z, 0-9 e _."); return; }
        if (!nickEq(nm, q->name) && netNickTaken(nm, q)) { netSysTo(sender, "Já existe um jogador com o nick \"" + nm + "\" neste servidor."); return; }
        const std::string old = q->name; q->name = nm; netSay(old + " agora se chama " + nm); netRosterSend();
    } else if (type == NP_SYS) {
        const int target = b.get<uint8_t>(); const std::string t = netGetName(b);
        if (target == netSelf && sender == 0) { gNickPending.clear(); chatAdd(t, 0xFF5555); }
    }
}
// ---- sincronizacao de skin: cada jogador manda os PIXELS da propria skin (64x64 RGBA = 16 KB em 16 pacotes); o host guarda e repassa ----
static const int SKIN_BYTES = 64 * 64 * 4, SKIN_CH = 1024, SKIN_NCH = SKIN_BYTES / SKIN_CH;
struct SkinSlot { std::vector<uint8_t> px, asmb; unsigned got = 0; bool dirty = false, slim = false; GLuint tex = 0; };
static std::map<int, SkinSlot> gSkins;   // id de rede -> skin recebida (o host tambem guarda para repassar a quem entra depois)
static Uint32 gSkinT = 0;                // ultima vez que mandamos skins (0 = nunca nesta sessao)
static bool slimFromPx(const uint8_t* px) {   // patchSlim.1: braco fino (Alex) = areas extras do braco transparentes (mesma regra do loadSkin)
    auto clear = [&](int x, int y, int w, int h) { for (int j = 0; j < h; j++) for (int i = 0; i < w; i++) if (px[((y + j) * 64 + x + i) * 4 + 3]) return false; return true; };
    return clear(50, 16, 2, 4) && clear(54, 20, 2, 12) && clear(42, 48, 2, 4) && clear(46, 52, 2, 12);
}
static void netSkinSend(int owner, const uint8_t* px, const sockaddr_in* to, bool sl) {
    for (int i = 0; i < SKIN_NCH; i++) {
        NBuf b = netMk(NP_SKIN); b.put<uint8_t>((uint8_t)owner); b.put<uint8_t>((uint8_t)i); b.put<uint8_t>(sl ? 1 : 0);
        for (int k = 0; k < SKIN_CH; k++) b.put<uint8_t>(px[i * SKIN_CH + k]);
        if (to) netTo(*to, b); else netBroadcast(b);
    }
}
static void netSkinSendExtras(const sockaddr_in* to) {   // skins dos meus extras (J2..J4) com dono 16 + eu*4 + k
    if (!gSplit) return; uint8_t px[SKIN_BYTES];
    for (int k = 0; k < gSplitN - 1 && k < 3; k++) if (xSkinPx(k, px)) netSkinSend(16 + netSelf * 4 + k, px, to, slimFromPx(px));
}
static void netSkinSendAll(const sockaddr_in* to) {   // host: a skin dele + a de cada convidado (quem entra agora ainda nao tem nenhuma)
    netSkinSend(netSelf, skin, to, slim); netSkinSendExtras(to);
    for (auto& kv : gSkins) if (kv.second.px.size() == (size_t)SKIN_BYTES && kv.first != netSelf) netSkinSend(kv.first, kv.second.px.data(), to, kv.second.slim);
}
// ---- patchCapa.1/.2: capas na rede (NP_CAPE). Pronta = so o id; arquivo/GIF = quadros RGB332+PackBits em pacotes de 1000 bytes (enfileirados: 6 por quadro, sem estourar o buffer UDP).
// Mesma regra do NP_SKIN: so o dono (ou o host, repassando) manda a capa de alguem; o host guarda tudo e reenvia a quem entra e a cada 30 s (perda de UDP) ----
struct CapeSlot { uint8_t kind = 0, id = 0, gen = 0, agen = 0; bool done = false; int nch = 0; std::vector<uint8_t> enc; CapeAnim anim; std::map<int, std::vector<uint8_t>> parts; };
static std::map<int, CapeSlot> gCapes;   // id de rede -> capa recebida
struct CapeOut { bool all; sockaddr_in to; NBuf b; };
static std::deque<CapeOut> gCapeQ; static Uint32 gCapeT = 0; static const int CAPE_CH = 1000;
static void netCapeEnqueue(int owner, int kind, int id, int gen, const std::vector<uint8_t>& enc, const sockaddr_in* to) {
    const int nch = kind == 2 ? (int)((enc.size() + CAPE_CH - 1) / CAPE_CH) : 0;
    if (!to) for (size_t i = gCapeQ.size(); i-- > 0;) if (gCapeQ[i].all && gCapeQ[i].b.n > 2 && gCapeQ[i].b.d[2] == owner) gCapeQ.erase(gCapeQ.begin() + i);   // versao antiga do mesmo dono ainda na fila
    for (int i = 0; i < std::max(1, nch); i++) {
        CapeOut o; o.all = !to; memset(&o.to, 0, sizeof o.to); if (to) o.to = *to;
        o.b = netMk(NP_CAPE); o.b.put<uint8_t>((uint8_t)owner); o.b.put<uint8_t>((uint8_t)kind); o.b.put<uint8_t>((uint8_t)id); o.b.put<uint8_t>((uint8_t)gen);
        const int len = kind == 2 ? std::min<int>(CAPE_CH, (int)enc.size() - i * CAPE_CH) : 0;
        o.b.put<uint16_t>((uint16_t)nch); o.b.put<uint16_t>((uint16_t)i); o.b.put<uint16_t>((uint16_t)len); for (int k = 0; k < len; k++) o.b.put<uint8_t>(enc[(size_t)i * CAPE_CH + k]);
        gCapeQ.push_back(o);
    }
}
static void netCapePump() { for (int n = 0; n < 6 && !gCapeQ.empty(); n++) { CapeOut& o = gCapeQ.front(); if (o.all) netBroadcast(o.b); else netTo(o.to, o.b); gCapeQ.pop_front(); } }
static void netCapeSendMine(const sockaddr_in* to) {
    const int kind = gCapeSelCur == 0 ? 0 : gCapeSelCur <= CAPE_NBI ? 1 : (gCapeMyEnc.empty() ? 0 : 2);
    netCapeEnqueue(netSelf, kind, kind == 1 ? gCapeSelCur : 0, gCapeGen, kind == 2 ? gCapeMyEnc : std::vector<uint8_t>(), to);
}
static void netCapeSendAll(const sockaddr_in* to) {   // host: a minha + a de cada convidado
    netCapeSendMine(to);
    for (auto& kv : gCapes) if (kv.first != netSelf && kv.second.done) netCapeEnqueue(kv.first, kv.second.kind, kv.second.id, kv.second.gen, kv.second.enc, to);
}
static void netCapeRecv(int sender, NBuf& b) {
    if (b.n - b.r < 10) return;
    const int owner = b.get<uint8_t>(), kind = b.get<uint8_t>(), id = b.get<uint8_t>(), gen = b.get<uint8_t>(), nch = b.get<uint16_t>(), idx = b.get<uint16_t>(), len = b.get<uint16_t>();
    if (owner >= 16 || owner == netSelf || (owner != sender && sender != 0) || kind > 2 || len > CAPE_CH || b.n - b.r < len) return;
    CapeSlot& s = gCapes[owner];
    if (s.done && s.kind == kind && s.gen == gen && (kind != 1 || s.id == id)) return;   // reenvio periodico: ja temos
    bool got = false;
    if (kind == 0) { s.anim.clear(); s.enc.clear(); s.parts.clear(); got = true; }
    else if (kind == 1) { if (id < 1 || id > CAPE_NBI) return; s.anim.clear(); capeBuiltin(id, s.anim); s.enc.clear(); s.parts.clear(); got = true; }
    else {
        if (nch < 1 || nch > 170 || idx >= nch) return;
        if (s.agen != gen || s.nch != nch || s.done) { s.parts.clear(); s.agen = (uint8_t)gen; s.nch = nch; s.done = false; }
        s.parts[idx].assign(b.d + b.r, b.d + b.r + len);
        if ((int)s.parts.size() == nch) {
            std::vector<uint8_t> cat; for (auto& kv : s.parts) cat.insert(cat.end(), kv.second.begin(), kv.second.end()); s.parts.clear();
            CapeAnim t; if (capeUnpack(cat.data(), cat.size(), t)) { s.anim.clear(); s.anim = std::move(t); s.enc = cat; got = true; }
        }
    }
    if (!got) return;
    s.kind = (uint8_t)kind; s.id = (uint8_t)(kind == 1 ? id : 0); s.gen = (uint8_t)gen; s.done = true;
    if (netHost && sender != 0) netCapeEnqueue(owner, s.kind, s.id, s.gen, s.enc, nullptr);   // repassa aos outros convidados
}
static void netSkinForget(int id);
static void netDropAllRemotes() {   // patch5.69: o host saiu/caiu -> some todo mundo que ele hospedava (os outros convidados tambem)
    std::vector<int> ids; for (auto& kv : remotes) ids.push_back(kv.first); for (int id : ids) netSkinForget(id);
    remotes.clear(); remotesX.clear(); gNetNames.clear();
}
static void netSkinForget(int id) { if (id < 16) for (int k = 0; k < 4; k++) netSkinForget(16 + id * 4 + k); { auto ci = gCapes.find(id); if (ci != gCapes.end()) { ci->second.anim.clear(); gCapes.erase(ci); } } auto it = gSkins.find(id); if (it == gSkins.end()) return; if (it->second.tex) glDeleteTextures(1, &it->second.tex); gSkins.erase(it); }
static void netSkinRecv(int sender, NBuf& b) {
    const int owner = b.get<uint8_t>(), idx = b.get<uint8_t>();
    const bool xo = owner >= 16;   // extras do split: dono = 16 + cliente*4 + k
    if (idx >= SKIN_NCH || owner == netSelf || (xo && (owner - 16) / 4 == netSelf) || (xo ? ((owner - 16) / 4 != sender && sender != 0) : (owner != sender && sender != 0)) || b.n - b.r < SKIN_CH + 1) return;   // so o dono (ou o host, repassando) manda a skin de alguem
    const bool sf = b.get<uint8_t>() != 0;   // patchSlim.1
    SkinSlot& sl = gSkins[owner]; if (sl.asmb.empty()) sl.asmb.assign(SKIN_BYTES, 0); sl.slim = sf;
    memcpy(sl.asmb.data() + idx * SKIN_CH, b.d + b.r, SKIN_CH); sl.got |= 1u << idx;
    if (sl.got != (1u << SKIN_NCH) - 1) return;
    sl.got = 0; if (sl.px != sl.asmb) { sl.px = sl.asmb; sl.dirty = true; }   // so recria a textura se a skin mudou
}
// ---- nick do jogador 2 (split): proprio, valido, nunca igual ao do jogador 1 nem ao de quem esta na rede ----
static std::string splitNick(int k);   // splitscreen.inc
static std::string xNickK(int k) {   // nick do extra k (0 = J2): proprio, valido e unico (J1, outros extras e rede)
    auto taken = [k](const std::string& c) { if (nickEq(c, netName()) || (netOn && netNickTaken(c, nullptr))) return true;
        for (int j = 0; j < 3; j++) if (j != k && j < gSplitN - 1 && nickValid(gXName[j]) && nickEq(c, gXName[j]) && j < k) return true; return false; };
    std::string n = nickValid(gXName[k]) ? gXName[k] : xDefName(k);
    return taken(n) ? nickSuggest(n, taken) : n;
}
static std::string p2Nick() { return xNickK(0); }
static std::string cmdNick2Change(const std::string& arg) {   // "" = trocou; senao o erro
    if (!nickValid(arg)) return "Nick inválido: use de 1 a 16 caracteres entre A-Z, a-z, 0-9 e _.";
    if (nickEq(arg, netName()) || (netOn && netNickTaken(arg, nullptr))) return "Já existe um jogador com o nick \"" + arg + "\".";
    gP2Name = arg; profileSave(); return "";
}
static bool netChatOk(int senderId, const std::string& s) {   // host: o convidado so pode falar com o proprio nick (impede forjar "<Outro> msg")
    const std::string L = netLabel(senderId); bool ok = false;
    for (const std::string& pre : {"<" + L + "> ", "* " + L + " ", "[" + L + "] "}) if (s.size() > pre.size() && s.compare(0, pre.size(), pre) == 0) ok = true;   // fala, /me e /say
    if (!ok) return false;
    for (unsigned char c : s) if (c < 32 || c == 127) return false; return true;
}
// ---- /list e /nick (chat_debug.inc) ----
static std::vector<std::string> cmdPlayerList() {   // jogadores online: eu + host/convidados conhecidos (convidado so conhece os nomes que ja chegaram)
    std::vector<std::string> v; v.push_back(netName()); if (gSplit) for (int k = 0; k < gSplitN - 1; k++) v.push_back(splitNick(k));
    if (netOn) {
        if (!netHost) v.push_back(netLabel(0));
        for (const NetPeer& p : peers) v.push_back(p.name.empty() ? netLabel(p.id) : p.name);
        if (!netHost) for (auto& kv : gNetNames) if (kv.first != 0 && kv.first != netSelf) v.push_back(kv.second);
        if (!netHost) for (auto& kv : remotes) if (kv.first != 0 && kv.first != netSelf) v.push_back(netLabel(kv.first));
    }
    std::vector<std::string> u; for (auto& n : v) { bool dup = false; for (auto& m : u) if (nickEq(m, n)) dup = true; if (!dup) u.push_back(n); }
    return u;
}
static std::string cmdNickChange(const std::string& arg) {   // "" = trocou; "~..." = informacao (pedido enviado); senao a mensagem de erro
    if (!nickValid(arg)) return "Nick inválido: use de 1 a 16 caracteres entre A-Z, a-z, 0-9 e _.";
    if (gSplit) for (int k = 0; k < gSplitN - 1; k++) if (nickEq(arg, xNickK(k))) return "Esse nick já é do jogador " + std::to_string(k + 2) + ".";
    if (netOn && !netHost) { gNickPending = arg; NBuf b = netMk(NP_NICKREQ); netPutStr(b, arg); netBroadcast(b); return "~Pedindo ao host para trocar seu nick para " + arg + "..."; }
    if (netOn && !nickEq(arg, netName()) && netNickTaken(arg, nullptr)) return "Já existe um jogador com o nick \"" + arg + "\" neste servidor.";
    const std::string old = netName(); gPlayerName = arg; profileSave();
    if (netOn) { netSay(old + " agora se chama " + arg); netRosterSend(); }
    return "";
}
// ---- comandos por nick: /tell /msg /w /r, /tp <nick>, /puxar, /give <nick> (chat_debug.inc) ----
struct NetTpReq { bool on = false; double x = 0, y = 0, z = 0;  int dim = -1; };
static NetTpReq gNetTp;      // teletransporte pedido pelo host: o loop principal aplica (tem a Phys)
static int gLastTell = -1;   // id de quem falou comigo por ultimo (/r)
static int netFindNick(const std::string& n) {   // id de rede pelo nick (sem diferenciar caixa); -1 se nao existe
    if (nickEq(n, netName())) return netSelf;
    if (!netOn) return -1;
    if (!netHost && nickEq(n, netLabel(0))) return 0;
    for (const NetPeer& p : peers) if (nickEq(p.name.empty() ? netLabel(p.id) : p.name, n)) return p.id;
    if (!netHost) for (auto& kv : gNetNames) if (kv.first != netSelf && nickEq(kv.second, n)) return kv.first;
    if (!netHost) for (auto& kv : remotes) if (kv.first != netSelf && nickEq(netLabel(kv.first), n)) return kv.first;
    return -1;
}
static bool cmdIsPlayer(const std::string& n) { return netFindNick(n) >= 0; }
static bool cmdIsSelf(const std::string& n) { return nickEq(n, netName()); }
static bool cmdPlayerPos(const std::string& n, double* xyz, std::string& err) {   // posicao de OUTRO jogador (remotes e sincronizado em todos os clientes)
    const int id = netFindNick(n);
    if (id < 0) { err = "Jogador não encontrado: " + n; return false; }
    if (id == netSelf) { err = "Esse é você mesmo."; return false; }
    auto it = remotes.find(id);
    if (it == remotes.end() || !it->second.init) { err = netLabel(id) + " ainda não carregou no mundo."; return false; }
    xyz[0] = it->second.x; xyz[1] = it->second.y; xyz[2] = it->second.z; return true;
}
static std::string netPrivSend(const std::string& n, const std::string& msg) {
    const int id = netFindNick(n);
    if (id < 0) return "Jogador não encontrado: " + n;
    if (id == netSelf) return "Você não pode enviar mensagem para si mesmo.";
    NBuf b = netMk(NP_PRIV); b.put<uint8_t>((uint8_t)id); const int l = (int)std::min<size_t>(msg.size(), 250); b.put<uint8_t>((uint8_t)l);
    for (int i = 0; i < l; i++) b.put<uint8_t>((uint8_t)msg[i]);
    netBroadcast(b); gLastTell = id;
    chatAdd("Você sussurra para " + netLabel(id) + ": " + msg, 0xAAAAAA); return "";
}
static std::string cmdTell(const std::string& n, const std::string& msg) { return netPrivSend(n, msg); }
static std::string cmdReply(const std::string& msg) {
    if (gLastTell < 0 || (gLastTell != 0 && !netOn)) return "Ninguém falou com você ainda (use /tell <nick> <mensagem>).";
    if (netLabel(gLastTell).empty()) return "Jogador não encontrado."; return netPrivSend(netLabel(gLastTell), msg);
}
static std::string cmdSendKill(const std::string& n) {   // /kill <nick>: host ou operador (o host repassa ao alvo)
    const int id = netFindNick(n); if (id < 0) return "Jogador não encontrado: " + n;
    if (netOn && !netHost && !isOp()) return "Só operadores podem matar outros jogadores.";
    NBuf b = netMk(NP_KILL); b.put<uint8_t>((uint8_t)id); netBroadcast(b); return "";
}
static std::string cmdOp(const std::string& n, bool on) {
    if (!netOn) return "Sem multiplayer: você já é operador.";
    if (!netHost) return "Só o host pode usar /op e /deop.";
    opsLoad(); const std::string k = opLow(n); if (on) gOpNicks.insert(k); else gOpNicks.erase(k);
    opsSaveFile(); opsSync(); return "";
}
static std::vector<std::string> cmdSelect(const std::string& sel, const Phys& P, bool& mobs) {   // @s eu, @a todos, @e todos + mobs, @r um aleatorio, @p o outro jogador mais proximo (sem outro: eu)
    mobs = false; const std::vector<std::string> all = cmdPlayerList(); std::vector<std::string> r; const char k = sel.size() > 1 ? sel[1] : 's';
    if (k == 's') r.push_back(netName());
    else if (k == 'a') r = all;
    else if (k == 'e') { r = all; mobs = true; }
    else if (k == 'r') { if (!all.empty()) r.push_back(all[rand() % all.size()]); }
    else if (k == 'p') {
        double best = 1e30; std::string bn = netName();
        for (const std::string& nm : all) { if (cmdIsSelf(nm)) continue; const int id = netFindNick(nm); auto it = remotes.find(id); if (id < 0 || it == remotes.end() || !it->second.init) continue; const double dx = it->second.x - P.x, dz = it->second.z - P.z, d = dx * dx + dz * dz; if (d < best) { best = d; bn = nm; } }
        r.push_back(bn);
    }
    return r;
}
static int cmdPlayerDim(const std::string& n) {   // dimensao de um jogador (o proprio ou remoto; desconhecido = a minha)
    if (cmdIsSelf(n)) return gDim; const int id = netFindNick(n); auto it = remotes.find(id); return id >= 0 && it != remotes.end() && it->second.init ? it->second.dim : gDim;
}
static std::string cmdSendTp(const std::string& n, double x, double y, double z, int dim) {   // so o host move os outros (sem sistema de op)
    const int id = netFindNick(n);
    if (id < 0) return "Jogador não encontrado: " + n;
    if (netOn && !netHost && !isOp()) return "Só operadores podem teletransportar outros jogadores.";
    NBuf b = netMk(NP_TPTO); b.put<uint8_t>((uint8_t)id); b.put<double>(x); b.put<double>(y); b.put<double>(z); b.put<uint8_t>((uint8_t)(dim < 0 ? gDim : dim)); netBroadcast(b); return "";
}
static std::string cmdSendGive(const std::string& n, int item, int cnt) {
    const int id = netFindNick(n);
    if (id < 0) return "Jogador não encontrado: " + n;
    if (netOn && !netHost && !isOp()) return "Só operadores podem dar itens a outros jogadores.";
    NBuf b = netMk(NP_GIVE); b.put<uint8_t>((uint8_t)id); b.put<int32_t>(item); b.put<int32_t>(cnt); netBroadcast(b); return "";
}
static void netCmdRecv(int type, int sender, NBuf& b) {   // NP_PRIV / NP_TPTO / NP_GIVE: so age quem e o alvo; TPTO e GIVE so valem vindos do host (id 0)
    const int target = b.get<uint8_t>(); if (target != netSelf) return;
    if (type == NP_PRIV) {
        const int l = b.get<uint8_t>(); std::string t; for (int i = 0; i < l; i++) t += (char)b.get<uint8_t>();
        gLastTell = sender; chatAdd(netLabel(sender) + " sussurra para você: " + t, 0xAAAAAA);
    } else if (sender != 0 && !gOpIds.count(sender)) return;   // TPTO/GIVE/KILL: so do host ou de operador
    else if (type == NP_KILL) { cmdKillSelf(); chatAdd("Você foi morto por " + netLabel(sender)); }
    else if (type == NP_TPTO) {
        gNetTp.x = b.get<double>(); gNetTp.y = b.get<double>(); gNetTp.z = b.get<double>(); gNetTp.dim = b.r < b.n ? (b.get<uint8_t>() & 3) : -1; gNetTp.on = true;   // dim: dimensao de destino (-1 = sem informacao, fica onde esta)
        const bool resume = b.r < b.n && b.get<uint8_t>() == 1;   // patchNet.3: 1 = host devolvendo o convidado de onde parou
        chatAdd(resume ? std::string("Você voltou de onde parou.") : "Você foi teletransportado por " + netLabel(sender));
    } else if (type == NP_GIVE) {
        const int item = b.get<int32_t>(), cnt = std::max(1, std::min((int)b.get<int32_t>(), 2304));
        if (item > 0) { const int left = addItem(item, cnt); chatAdd("Você recebeu " + std::to_string(cnt - left) + "x " + itemName(item) + " de " + netLabel(sender)); }
    }
}
static NetPeer* netAddPeer(const sockaddr_in& from, Uint32 now, const std::string& name = "") {
    int id = 1; for (bool used = true; used;) { used = false; for (auto& p : peers) if (p.id == id) { used = true; id++; } }
    peers.push_back({from, now, id, {}, false, name, -1});
    netSay((name.empty() ? "Jogador " + std::to_string(id + 1) : name) + " entrou no jogo");
    return &peers.back();
}

// ---- v23: chunks do save do host para o convidado (sem isso o convidado so gera pela seed e nao ve o mapa salvo) ----
struct ChRx { std::vector<std::vector<uint8_t>> fr; std::vector<bool> got; int total = 0, have = 0; Uint32 t = 0, t0 = 0; };
static std::unordered_map<int64_t, ChRx> gChRx; static std::unordered_set<int64_t> gChOK;
static void netChunkServe(const sockaddr_in& to, int cx, int cz) {   // host: manda o chunk salvo (ou "nada" = gere pela seed)
    const int64_t k = key(cx, cz); auto sv = savedC.find(k); std::vector<uint8_t> blob;
    auto p32 = [&](uint32_t v) { for (int i = 0; i < 4; i++) blob.push_back((uint8_t)(v >> (8 * i))); };
    auto p16 = [&](int v) { blob.push_back((uint8_t)(v & 255)); blob.push_back((uint8_t)(v >> 8)); };
    if (gDim == 0 && sv != savedC.end()) {
        const size_t N = (size_t)CW * CH * CW; std::vector<BT> av(N, 0); savedDecB(sv->second, av.data(), N); const BT* a = av.data(); std::vector<std::pair<int, int32_t>> r;
        for (size_t i = 0; i < N;) { size_t j = i + 1; while (j < N && a[j] == a[i] && j - i < 65535) j++; r.push_back({(int)(j - i), netWireId(a[i])}); i = j; }
        p32((uint32_t)r.size()); for (auto& q : r) { p16(q.first); p32((uint32_t)q.second); }
        std::vector<std::pair<int, int>> m; auto sm = savedM.find(k);
        if (sm != savedM.end()) { std::vector<uint8_t> mv(N, 0); savedDecM(sm->second, mv.data(), N); const uint8_t* mm = mv.data(); for (size_t i = 0; i < N;) { size_t j = i + 1; while (j < N && mm[j] == mm[i] && j - i < 65535) j++; m.push_back({(int)(j - i), mm[i]}); i = j; } }
        p32((uint32_t)m.size()); for (auto& q : m) { p16(q.first); blob.push_back((uint8_t)q.second); }
    }
    const size_t FR = 1200; const int total = blob.empty() ? 1 : (int)((blob.size() + FR - 1) / FR);
    for (int i = 0; i < total; i++) {
        NBuf b = netMk(NP_CHUNK); b.put<int32_t>(cx); b.put<int32_t>(cz); b.put<uint16_t>((uint16_t)total); b.put<uint16_t>((uint16_t)i);
        const size_t o = (size_t)i * FR, n = blob.size() > o ? std::min(FR, blob.size() - o) : 0; for (size_t q = 0; q < n; q++) b.put<uint8_t>(blob[o + q]);
        netTo(to, b);
    }
}
static void netChunkRecv(NBuf& b) {   // convidado: junta os fragmentos; completo => vira savedC/savedM e o gen() normal usa
    const int cx = b.get<int32_t>(), cz = b.get<int32_t>(), total = b.get<uint16_t>(), idx = b.get<uint16_t>(); const int64_t k = key(cx, cz);
    if (gChOK.count(k) || total < 1 || idx >= total) return;
    auto it = gChRx.find(k); if (it == gChRx.end()) return;   // so aceita o que foi pedido
    ChRx& r = it->second; if (r.total != total) { r.total = total; r.fr.assign(total, {}); r.got.assign(total, false); r.have = 0; }
    if (!r.got[idx]) { r.got[idx] = true; r.fr[idx].assign(b.d + b.r, b.d + b.n); r.have++; }
    if (r.have < total) return;
    std::vector<uint8_t> blob; for (auto& f : r.fr) blob.insert(blob.end(), f.begin(), f.end());
    gChRx.erase(it); gChOK.insert(k);
    if (blob.empty()) return;
    const size_t N = (size_t)CW * CH * CW; size_t p = 0;
    auto g32 = [&]() -> uint32_t { uint32_t v = 0; if (p + 4 <= blob.size()) memcpy(&v, &blob[p], 4); p += 4; return v; };
    const uint32_t nr = g32(); std::vector<BT> d(N, 0); size_t o = 0;
    for (uint32_t i = 0; i < nr && p + 6 <= blob.size() && o < N; i++) { size_t c = blob[p] | (blob[p + 1] << 8); p += 2; int id = netUnwireId((int32_t)g32()); if (id < 0) id = STONE; c = std::min(c, N - o); std::fill(d.begin() + o, d.begin() + o + c, (BT)id); o += c; }
    const uint32_t nm = g32(); std::vector<uint8_t> md(N, 0); o = 0;
    for (uint32_t i = 0; i < nm && p + 3 <= blob.size() && o < N; i++) { size_t c = blob[p] | (blob[p + 1] << 8); const uint8_t v = blob[p + 2]; p += 3; c = std::min(c, N - o); std::fill(md.begin() + o, md.begin() + o + c, v); o += c; }
    savedC[k] = savedEncB(d.data(), N); savedM[k] = savedEncM(md.data(), N);
}
static void netChunkReq(int cx, int cz) { NBuf b = netMk(NP_CHUNKREQ); b.put<int32_t>(cx); b.put<int32_t>(cz); netBroadcast(b); }
static bool netChunkWait(int cx, int cz) {   // convidado: true = ainda esperando o host (o gen() espera); false = pode gerar
    if (netSock < 0 || netHost || !netConn || gDim != 0) return false;
    const int64_t k = key(cx, cz); if (gChOK.count(k)) return false;
    static bool rb = false; if (!rb) { rb = true; int v = 4 << 20; setsockopt(netSock, SOL_SOCKET, SO_RCVBUF, (const char*)&v, sizeof v); }
    const Uint32 now = SDL_GetTicks(); auto it = gChRx.find(k);
    if (it == gChRx.end()) { if (gChRx.size() >= 4) return true; ChRx& r = gChRx[k]; r.t = r.t0 = now; netChunkReq(cx, cz); return true; }
    if (now - it->second.t0 > 12000) { gChRx.erase(it); gChOK.insert(k); return false; }   // host nao responde: gera pela seed
    if (now - it->second.t > 1500) { it->second.t = now; netChunkReq(cx, cz); }   // reenvia o pedido (fragmento perdido)
    return true;
}
// ---- v26: hora do mundo sincronizada (antes so o WELCOME levava a hora: cada cliente andava no seu relogio e /time set nao chegava aos outros) ----
static int gTimeSyncCtr = 0;
static void dragonNetRecv(int type, NBuf& b, int sender); static void wxBoltRecv(NBuf& b, int sender); static void fbNetRecv(NBuf& b, int sender);   // dragon.inc / weather.inc (patchNet.1)
static void netSendTime(bool cmd) { if (!netOn) return; NBuf b = netMk(NP_TIME); b.put<int64_t>((int64_t)gWorldTime); b.put<uint8_t>((gDayCycle ? 1 : 0) | (cmd ? 2 : 0) | ((gWeather & 3) << 2)); netBroadcast(b); }
static void netTimePush() { if (netOn) netSendTime(!netHost); }   // depois de /time set|add|pause|resume: host avisa todos; operador convidado pede ao host
static void netTimeRecv(NBuf& b, int sender) {
    const int64_t t = b.get<int64_t>(); const int fl = b.get<uint8_t>();
    if (!netHost && sender == 0) { gWorldTime = (long long)t; gDayCycle = (fl & 1) != 0; gWeather = std::min(2, (fl >> 2) & 3); }
    else if (netHost && sender != 0 && (fl & 2) && gOpIds.count(sender)) { gWorldTime = (long long)t; gDayCycle = (fl & 1) != 0; const int wn = std::min(2, (fl >> 2) & 3); if (wn != gWeather) { gWeather = wn; gWxLeft = wn ? 12000 + rand() % 12000 : 12000 + rand() % 168000; } netSendTime(false); }   // patchWx.6: operador convidado tambem muda o clima (/weather)   // comando de operador convidado
}
static bool tntIgnite(int x, int y, int z); static void drawFireWH(float w, float h, float entYaw); static void tntNetRecv(double x, double y, double z, int fuse); static void boomReceive(int dmg, bool tnt, float kx, float ky, float kz);   // falling.inc / pvp.inc
static void fallNetRecv(double x, double y, double z, int id, int m);   // falling.inc (BUG-056)
static void cartNetRecv(NBuf& b);   // falling.inc (BUG-040)
static void netStateParse(RemotePl& r, NBuf& b, Uint32 now) {   // corpo do NP_STATE / NP_XSTATE
            RState st; st.x = b.get<double>(); st.y = b.get<double>(); st.z = b.get<double>();
            st.yaw = b.get<float>(); st.pitch = b.get<float>(); st.swing = b.get<float>(); st.held = std::max(0, netUnwireId(b.get<int32_t>())); st.sneak = b.get<uint8_t>() != 0;
            { const int gmb = b.get<uint8_t>(); r.gm = gmb & 3; if (!netHost && (gmb & 4)) gHard = true; }
            { const int bw = b.get<uint8_t>(); r.bow = bw ? bw - 1 : -1; }
            st.ely = b.r < b.n ? b.get<uint8_t>() : 0;
            r.dim = b.r < b.n ? (b.get<uint8_t>() & 3) : 0;
            { const int sf = b.r < b.n ? b.get<uint8_t>() : 0; st.sit = (sf & 1) != 0; st.sleep = (sf & 2) != 0; st.sleepFull = (sf & 4) != 0; if (sf) st.sitYaw = b.get<float>(); for (int i = 0; i < 4; i++) st.worn[i] = b.r + 4 <= b.n ? std::max(0, netUnwireId(b.get<int32_t>())) : 0; }   // patchProp.6: sentado (campo no fim)   // dimensao (campo no fim: compativel com versoes sem ele)   // elitra (compativel com versoes sem o campo)   // ticks de carga do arco (0 = nao carrega)   // modo do jogador remoto (espectador some) e hardcore do host
            if (!r.init) { r.init = true; r.x = r.px = st.x; r.y = r.py = st.y; r.z = r.pz = st.z; r.yaw = r.pyaw = st.yaw; r.pitch = r.ppitch = st.pitch; r.bodyYaw = r.pBodyYaw = st.yaw; }
            if (st.swing > 0.f && (!r.swinging || st.swing < r.lastRecvSwing)) { r.swinging = true; r.swing = st.swing; }   // início ou reinício do golpe
            r.lastRecvSwing = st.swing;
            r.q.push_back(st); r.seen = now;
}
static void netPoll(Uint32 now) {
    for (int guard = 0; guard < 512; guard++) {
        NBuf b; sockaddr_in from{}; socklen_t fl = sizeof from;
        uint32_t rxLip = 0; const int n = netRecvFrom(netSock, b.d, (int)sizeof b.d, from, fl, rxLip);
        if (n < 0) break;
        if (n < 2) continue;
        if (netHost) { gRxFrom = from; gRxLip = rxLip; }
        b.n = n;
        const int type = b.get<uint8_t>(), sender = b.get<uint8_t>();
        if (netHost) {
            NetPeer* p = nullptr;
            for (auto& q : peers) if (q.a.sin_addr.s_addr == from.sin_addr.s_addr && q.a.sin_port == from.sin_port) p = &q;
            if (type == NP_HELLO) {
                const int ver = b.get<uint8_t>(), ready = b.get<uint8_t>();
                if (ver != NET_VER) { logWarn("[NET] HELLO de %s recusado: versao de rede %d (host: %d). Atualize os dois com o mesmo build.", inet_ntoa(from.sin_addr), ver, NET_VER); netKick(from, ("Versão do jogo diferente da do host (host " + std::to_string(NET_VER) + ", você " + std::to_string(ver) + ").").c_str()); continue; }
                const std::string pname0 = nickSanitize(netGetName(b)); std::string pname = pname0; const int plat0 = std::max(0, std::min(3, (int)b.get<uint8_t>()));
                if (!pname.empty()) {   // convidado fantasma (caiu e voltou por outra porta) com o mesmo nick: libera o nick em vez de recusar quem voltou
                    for (size_t i = 0; i < peers.size();) {
                        NetPeer& q = peers[i];
                        const bool same = q.a.sin_addr.s_addr == from.sin_addr.s_addr && q.a.sin_port == from.sin_port;
                        if (!same && nickEq(q.name, pname) && now - q.seen > 2000) { netResRecordId(q.id); remotes.erase(q.id); netSkinForget(q.id); peers.erase(peers.begin() + i); } else i++;
                    }
                    p = nullptr; for (auto& q : peers) if (q.a.sin_addr.s_addr == from.sin_addr.s_addr && q.a.sin_port == from.sin_port) p = &q;
                }
                if (pname.empty() || netNickTaken(pname, p)) {   // sem nick valido ou ja em uso
                    if (pname.empty() || nickIsAuto(pname)) pname = nickSuggest("Jogador", [&](const std::string& c) { return netNickTaken(c, p); });   // nome padrao: troca sozinho
                    else {   // nick escolhido pelo jogador: recusa e sugere variacao (como o oficial recusa "ja logado")
                        const std::string alt = nickSuggest(pname, [&](const std::string& c) { return netNickTaken(c, p); });
                        netKick(from, ("Já existe um jogador com o nick \"" + pname + "\" neste servidor. Tente \"" + alt + "\".").c_str()); continue;
                    }
                }
                const bool fresh = !p;
                if (!p) { if ((int)peers.size() >= NET_MAXP - 1) { netKick(from, "Servidor cheio."); continue; } p = netAddPeer(from, now, pname); }
                p->name = pname; p->plat = plat0; gNetPlat[p->id] = plat0; p->lip = rxLip;
                if (fresh) logInfo("[NET] %s entrou (HELLO de %s:%d, pela interface %s, plataforma %d)", pname.c_str(), inet_ntoa(from.sin_addr), (int)ntohs(from.sin_port), rxLip ? inet_ntoa(*(in_addr*)&rxLip) : "?", plat0);
                p->seen = now; if (ready && !p->synced) { p->synced = true; netSyncPeer(*p);
                    { int rd = 0; double rx, ry, rz; if (mpResGet(p->name, rd, rx, ry, rz)) { NBuf rb = netMk(NP_TPTO); rb.put<uint8_t>((uint8_t)p->id); rb.put<double>(rx); rb.put<double>(ry); rb.put<double>(rz); rb.put<uint8_t>((uint8_t)rd); rb.put<uint8_t>(1); netTo(from, rb); } } }   // volta de onde parou (dimensao + posicao)
                NBuf w = netMk(NP_WELCOME); w.put<uint8_t>((uint8_t)p->id); w.put<int64_t>(WORLD_SEED); w.put<int32_t>((int32_t)gWorldTime);
                w.put<uint8_t>(creative ? 1 : 0); w.put<float>((float)gNetPos[0]); w.put<float>((float)gNetPos[1]); w.put<float>((float)gNetPos[2]); netPutName(w); netPutStr(w, p->name); netTo(from, w);
                if (fresh) { netRosterSend(); netSkinSendAll(&from); netCapeSendAll(&from); }
                continue;
            }
            if (!p) continue;
            p->seen = now; if (rxLip) p->lip = rxLip;
            if (type == NP_CHAT) { NBuf pk = b; const int l = pk.get<uint8_t>(); std::string s; for (int i = 0; i < l; i++) s += (char)pk.get<uint8_t>(); if (sender != p->id || !netChatOk(p->id, s)) continue; }   // forjar nick de outro: descarta
            for (auto& q : peers) if (&q != p) netSendFrom(netSock, b.d, n, q.a, q.lip);   // repassa aos outros
            if (type == NP_BYE) {
                netResRecordId(sender); remotes.erase(sender); for (int xk = 0; xk < 4; xk++) remotesX.erase(netXKey(sender, xk)); netSkinForget(sender); netSay(netLabel(sender) + " saiu do jogo");
                for (size_t i = 0; i < peers.size(); i++) if (peers[i].id == sender) { modNetLeave(sender); peers.erase(peers.begin() + i); break; }
                continue;
            }
        } else {
            if (type == NP_KICK) {
                const int l = b.get<uint8_t>(); std::string m; for (int i = 0; i < l; i++) m += (char)b.get<uint8_t>();
                if (gJoin == NJ_CONNECTING) { gJoin = NJ_FAILED; gJoinMsg = m; logWarn("[NET] recusado pelo host: %s", m.c_str()); }
                continue;
            }
            if (type == NP_WELCOME) {   // o mundo (seed, modo, hora, posicao) e criado pelo loop principal depois deste aviso; HELLO repetido e ignorado
                if (gJoin != NJ_CONNECTING) continue;
                gChRx.clear(); gChOK.clear();
                netSelf = b.get<uint8_t>(); gJoinSeed = b.get<int64_t>(); gJoinTime = b.get<int32_t>(); gJoinCreative = b.get<uint8_t>();
                for (int i = 0; i < 3; i++) gJoinPos[i] = b.get<float>();
                gHostPlName = netGetName(b); { const std::string fin = netGetName(b); if (!fin.empty()) gNetNickOv = fin; }   // nome final escolhido pelo host (ex.: Jogador_1)
                netConn = true; netHostSeen = now; gJoin = NJ_WELCOMED; logInfo("[NET] WELCOME recebido de %s:%d (id %d)", inet_ntoa(from.sin_addr), (int)ntohs(from.sin_port), netSelf);
                continue;
            }
            if (!netConn) continue;
            netHostSeen = now;
            if (type == NP_BYE) {
                remotes.erase(sender); for (int xk = 0; xk < 4; xk++) remotesX.erase(netXKey(sender, xk)); gNetNames.erase(sender); netSkinForget(sender);
                if (sender == 0) { netConn = false; netOn = false; netDropAllRemotes(); chatAdd("O host saiu do jogo.", 0xFF5555); }
                continue;
            }
        }
        if (sender == netSelf && type != NP_CHAT) continue;
        switch (type) {
        case NP_STATE: { netStateParse(remotes[sender], b, now); break; }
        case NP_XSTATE: { const int xk = b.get<uint8_t>() & 3, on = b.get<uint8_t>(); const int key = netXKey(sender, xk); if (!on) { remotesX.erase(key); break; } netStateParse(remotesX[key], b, now); break; }
        case NP_BLOCKS: {
            int c = b.get<uint8_t>();
            while (c-- > 0) { const int x = b.get<int32_t>(), y = b.get<int32_t>(), z = b.get<int32_t>(), wid = b.get<int32_t>(), meta = b.get<uint8_t>(); const int id = netUnwireId(wid); if (id >= 0) { netApplyEdit(x, y, z, id, meta); jukeNetEdit(x, y, z, id, meta); } }   // patchJuke.2: toca-discos remoto toca/para aqui tambem
            break; }
        case NP_DROP: {
            const uint32_t nid = b.get<uint32_t>(); bool has = false;
            for (const DropEnt& d : DROPS) if (d.nid == nid) { has = true; break; }
            const double x = b.get<float>(), y = b.get<float>(), z = b.get<float>(), vx = b.get<float>(), vy = b.get<float>(), vz = b.get<float>();
            const int id = netUnwireId(b.get<int32_t>()), cnt = b.get<int16_t>(), dl = b.get<int16_t>(); const std::string dn = nbtResolve(b.get<uint32_t>());
            if (!has && id > 0) spawnDrop(x, y, z, vx, vy, vz, id, cnt, dl, nid, dn);
            break; }
        case NP_DROPSET: {
            const uint32_t nid = b.get<uint32_t>(); const int cnt = b.get<int16_t>(), picker = b.get<uint8_t>();
            for (size_t i = 0; i < DROPS.size(); i++) if (DROPS[i].nid == nid) {
                if (cnt <= 0) { if (picker != 255 && picker != netSelf) PICKS.push_back({DROPS[i].x, DROPS[i].y, DROPS[i].z, DROPS[i].id, 0, picker});   // anima a coleta de outro jogador
                    DROPS[i] = DROPS.back(); DROPS.pop_back(); } else DROPS[i].n = cnt;
                break;
            }
            break; }
        case NP_VOICE: voiceNetRecv(b, sender); break;
        case NP_ARROW: arrowNetRecv(b, sender); break;
        case NP_EGG: eggNetRecv(b, sender); break;
        case NP_EGGHATCH: eggHatchRecv(b, sender); break;
        case NP_MOBS: mobSyncRecv(b); break;
        case NP_MOBSPAWN: { const int mt = b.get<uint8_t>(); const double mx = b.get<double>(), my = b.get<double>(), mz = b.get<double>(); const float myaw = b.get<float>(); const int md = b.get<uint8_t>(), mbb = b.get<uint8_t>();
            if (netHost && sender != 0 && mt < M_N && md == gDim && std::fabs(mx) < 3e7 && std::fabs(mz) < 3e7 && my > -64 && my < 1100 && (int)MOBS.size() < 400) spawnMob(mt, mx, my, mz, myaw, mbb != 0); break; }   // host: ovo de spawn de convidado
        case NP_TYPING: { const int on = b.get<uint8_t>(); if (sender != netSelf) { if (on) gNetTyping[sender] = SDL_GetTicks(); else gNetTyping.erase(sender); } break; }
        case NP_TNTREQ: { const int tx = b.get<int32_t>(), ty = b.get<int32_t>(), tz = b.get<int32_t>(); const int td = b.get<uint8_t>(); if (netHost && sender != 0 && td == gDim) tntIgnite(tx, ty, tz); break; }   // host: isqueiro de convidado em TNT
        case NP_MOBHIT: if (netHost) mobSyncHitRecv(b, sender); break;
        case NP_MOBUSE: if (netHost && sender != 0) mobUseRecv(b, sender); break;   // patchMP.3
        case NP_MOBDMG: mobDmgRecv(b); break;
        case NP_TIME: netTimeRecv(b, sender); break;
        case NP_TNT: { const double tx = b.get<double>(), ty = b.get<double>(), tz = b.get<double>(); const int fu = b.get<uint8_t>(); if (!netHost && sender == 0) tntNetRecv(tx, ty, tz, fu); break; }   // so desenho (a explosao vem pelos blocos)
        case NP_FALL: { const double fx = b.get<double>(), fy = b.get<double>(), fz = b.get<double>(); const int fi = b.get<int32_t>(), fm = b.get<int32_t>(); if (!netHost && sender == 0) fallNetRecv(fx, fy, fz, fi, fm); break; }   // BUG-056: so a animacao; o pouso vem pelos blocos
        case NP_CARTS: if (!netHost && sender == 0) cartNetRecv(b); break;   // BUG-040: carrinhos do host (so desenho no convidado)
        case NP_MODMSG: modNetRecv(b, sender); break;   // patchApi.4: o host ja repassou aos outros; aqui entrega ao canal do modulo

        case NP_BOLT: wxBoltRecv(b, sender); break;
        case NP_FBALL: fbNetRecv(b, sender); break;
        case NP_DRAGON: case NP_DRAGONHIT: case NP_DRAGONBITE: dragonNetRecv(type, b, sender); break;
        case NP_EXPL: { const int dm = b.get<uint8_t>(); const float ex = b.get<float>(), ey = b.get<float>(), ez = b.get<float>();   // patchTnt.3: host avisa a explosao; convidado so desenha a nuvem (blocos/dano ja vem por NP_BLOCKS/NP_BOOM)
            if (!netHost && sender == 0 && dm == (gDim & 255) && HBOOMS.size() < 16) { HBOOMS.push_back({ex, ey, ez, 0}); sndEvtAt("explode", ex, ey, ez); } break; }
        case NP_BOOM: { const int tid = b.get<uint8_t>(), dmg = b.get<int16_t>(), tnt = b.get<uint8_t>(); const float kx = b.get<float>(), ky = b.get<float>(), kz = b.get<float>();
            if (!netHost && sender == 0 && tid == netSelf) boomReceive(dmg, tnt != 0, kx, ky, kz); break; }
        case NP_OPS: if (!netHost && sender == 0) { gOpIds.clear(); int c = b.get<uint8_t>(); while (c-- > 0) gOpIds.insert(b.get<uint8_t>()); } break;
        case NP_PRIV: case NP_TPTO: case NP_GIVE: case NP_KILL:
            if (netHost && type != NP_PRIV && sender != 0 && b.r < b.n && b.d[b.r] != netSelf) {   // convidado operador agindo sobre outro convidado: o host repassa
                if (gOpIds.count(sender)) for (auto& pp : peers) if (pp.id == b.d[b.r]) netTo(pp.a, b);
                break;
            }
            netCmdRecv(type, sender, b); break;
        case NP_ROSTER: case NP_NICKREQ: case NP_SYS: netNameRecv(type, sender, b); break;
        case NP_SKIN: netSkinRecv(sender, b); break;
        case NP_CAPE: netCapeRecv(sender, b); break;
        case NP_PING: if (!netHost && sender == 0) { NBuf pb = netMk(NP_PONG); pb.put<uint32_t>(b.get<uint32_t>()); netTo(netHostAddr, pb); } break;   // convidado devolve o mesmo token
        case NP_PONG: if (netHost) { const Uint32 t = b.get<uint32_t>(), rtt = now - t; for (auto& p : peers) if (p.id == sender) p.ping = p.ping < 0 ? (int)std::min<Uint32>(rtt, 9999u) : (p.ping * 3 + (int)std::min<Uint32>(rtt, 9999u)) / 4; } break;   // suavizado (media movel)
        case NP_PVP: { const int tid = b.get<uint8_t>(), dmg = b.get<int16_t>(); const float kx = b.get<float>(), kz = b.get<float>(), kb = b.get<float>(), oax = b.get<float>(), oaz = b.get<float>(); if ((tid & 15) == netSelf) { if ((tid >> 4) == 0) pvpReceive(sender, dmg, kx, kz, kb, oax, oaz); else split2PvpReceive((tid >> 4) - 1, sender, dmg, kx, kz, kb, oax, oaz); } break; }   // patchSplit.4: tid = id | ((k+1)<<4) para os extras do split   // o flash vermelho so aparece quando a VITIMA confirma o dano (NP_HURT)
        case NP_HURT: { b.get<uint8_t>(); auto it = remotes.find(sender); if (it != remotes.end() && it->second.deathT < 0) it->second.hurtT = 10; break; }   // vitima levou dano de verdade (nao criativo, nao bloqueado pela invulnerabilidade)

        case NP_DEATH: {
            const int fl = b.get<uint8_t>(), l = b.get<uint8_t>(); std::string s; for (int i = 0; i < l; i++) s += (char)b.get<uint8_t>();
            RemotePl& r = remotes[sender];
            if (fl) { if (r.deathT < 0) r.deathT = 0; if (!s.empty()) chatAdd(profClean(s), 0xFFFFFF); }
            else { r.deathT = -1; r.init = false; r.q.clear(); }   // renasceu: o proximo estado reposiciona
            break; }
        case NP_PROP: propNetRecv(b, sender); break;
        case NP_SIGN: if (sender != netSelf) signNetRecv(b); break;
        case NP_BOAT: boatNetRecv(b); break;
        case NP_BOATPAX: { const int id = b.get<int32_t>(), who = b.get<int8_t>(); const bool on = b.get<uint8_t>() != 0; if (BoatEnt* e = boatById(id)) if (!e->dead) { if (on) { if (who != netSelf) boatPaxAdd(*e, who); } else boatPaxDel(*e, who); } break; }
        case NP_BOATDEL: { const int id = b.get<int32_t>(); if (BoatEnt* e = boatById(id)) if (!e->dead) { boatEject(*e); e->dead = true; } break; }
        case NP_BOATHIT: { const int id = b.get<int32_t>(); const float dmg = b.get<float>(); const bool cr = b.get<uint8_t>() != 0; if (BoatEnt* e = boatById(id)) if (!e->dead && boatAuth(*e)) boatApplyHit(*e, dmg, cr); break; }
        case NP_NBT: nbtNetRecv(b); break;
        case NP_CHEST: chestNetRecv(b); break;
        case NP_CHESTREQ: chestNetReq(b); break;
        case NP_CHUNKREQ: if (netHost) { const int rcx = b.get<int32_t>(), rcz = b.get<int32_t>(); netChunkServe(from, rcx, rcz); } break;
        case NP_CHUNK: if (!netHost) netChunkRecv(b); break;
        case NP_ENDER: enderNetRecv(b, sender); break;
        case NP_ENDERREQ: enderNetReq(sender); break;
        case NP_MON: monNetRecv(b); break;
        case NP_MONF: monFrameRecv(b); break;   // fragmento JPEG da pagina de um monitor
        case NP_CHAT: {
            const int l = b.get<uint8_t>(); std::string s; for (int i = 0; i < l; i++) s += (char)b.get<uint8_t>();
            chatAdd(s); break; }
        }
    }
}
static void netTick() {   // 1x por tick do jogo (20/s): consome 1 estado de cada remoto e roda a lógica de EntityLivingBase.onUpdate
    for (int pass = 0; pass < 2; pass++) for (auto& kv : (pass ? remotesX : remotes)) {
        RemotePl& r = kv.second; if (!r.init) continue;
        r.px = r.x; r.py = r.y; r.pz = r.z; r.pyaw = r.yaw; r.ppitch = r.pitch; r.pBodyYaw = r.bodyYaw; r.pLimbAmt = r.limbAmt;
        while (r.q.size() > 2) r.q.pop_front();   // buffer curto: sem acumular atraso
        if (!r.q.empty()) {
            const RState s = r.q.front(); r.q.pop_front();
            r.x = s.x; r.y = s.y; r.z = s.z; r.yaw = r.pyaw + wrap180(s.yaw - r.pyaw); r.pitch = s.pitch; r.held = s.held; r.sneak = s.sneak; r.ely = s.ely; r.sit = s.sit; r.sleep = s.sleep; r.sleepFull = s.sleepFull; r.sitYaw = s.sitYaw; for (int i = 0; i < 4; i++) r.worn[i] = s.worn[i];
        }
        if (r.ely & 2) r.elyTicks += 1.f; else r.elyTicks = 0.f;
        r.ageTicks++; if (r.hurtT > 0) r.hurtT--; if (r.deathT >= 0 && r.deathT < 100) r.deathT++;
        const double d0 = r.x - r.px, d1 = r.z - r.pz; const float dsq = (float)(d0 * d0 + d1 * d1);
        float f1 = r.bodyYaw;
        if (dsq > .0025000002f) f1 = (float)(atan2(-d0, -d1) * 57.29577951308232);
        if (r.swinging) f1 = r.yaw;
        r.bodyYaw += wrap180(f1 - r.bodyYaw) * .3f;
        float h = wrap180(r.yaw - r.bodyYaw); if (h < -75.f) h = -75.f; if (h >= 75.f) h = 75.f;
        r.bodyYaw = r.yaw - h; if (h * h > 2500.f) r.bodyYaw += h * .2f;
        if (r.sit || r.sleep) r.bodyYaw += wrap180(r.sitYaw - r.bodyYaw) * .5f;   // sentado: o corpo fica virado para a frente da cadeira
        while (r.bodyYaw - r.pBodyYaw < -180.f) r.pBodyYaw -= 360.f;
        while (r.bodyYaw - r.pBodyYaw >= 180.f) r.pBodyYaw += 360.f;
        float f6 = (float)sqrt(d0 * d0 + d1 * d1) * 4.f; if (f6 > 1.f || r.sit || r.sleep) f6 = (r.sit || r.sleep) ? 0.f : 1.f;
        r.limbAmt += (f6 - r.limbAmt) * .4f; r.limbSwing += r.limbAmt;
    }
}
static void netSendState(double x, double y, double z, float yaw, float pitch, int held, float swing, bool sneak, int ely = 0) {   // 1x por tick
    gNetPos[0] = x; gNetPos[1] = y; gNetPos[2] = z;   // o host informa a posicao a quem entra
    if (!netOn) return;
    NBuf b = netMk(NP_STATE); b.put<double>(x); b.put<double>(y); b.put<double>(z); b.put<float>(yaw); b.put<float>(pitch); b.put<float>(swing);
    b.put<int32_t>(netWireId(held)); b.put<uint8_t>(sneak ? 1 : 0); b.put<uint8_t>((uint8_t)(gGm | (gHard ? 4 : 0))); b.put<uint8_t>(gBowOn && gBowT >= 0 ? (uint8_t)(std::min(gBowT, 254) + 1) : 0); b.put<uint8_t>((uint8_t)(ely | (gFire > 0 && !creative && !gDead ? 4 : 0))); b.put<uint8_t>((uint8_t)gDim); { const int sf = (gSeated ? 1 : 0) | (gSleepT > 0 ? 2 : 0) | (gSleepT >= 100 ? 4 : 0); b.put<uint8_t>((uint8_t)sf); if (sf) b.put<float>(gSleepT > 0 ? gSleepYaw : gSeatYaw); for (int i = 0; i < 4; i++) b.put<uint16_t>((uint16_t)armor[i].id); } netBroadcast(b);   // bit 2 do ely = pegando fogo (os outros desenham as chamas)
}
static NBuf netXPacket(int k, double x, double y, double z, float yaw, float pitch, float swing, int held, bool sneak, int gm, int bowT, bool fire, bool sit, float sitYaw, const Slot* arm) {   // patchSplit.3: pacote de estado de um jogador extra do split
    NBuf b = netMk(NP_XSTATE); b.put<uint8_t>((uint8_t)k); b.put<uint8_t>(1);
    b.put<double>(x); b.put<double>(y); b.put<double>(z); b.put<float>(yaw); b.put<float>(pitch); b.put<float>(swing);
    b.put<int32_t>(netWireId(held)); b.put<uint8_t>(sneak ? 1 : 0); b.put<uint8_t>((uint8_t)gm); b.put<uint8_t>(bowT >= 0 ? (uint8_t)(std::min(bowT, 254) + 1) : 0); b.put<uint8_t>(fire ? 4 : 0); b.put<uint8_t>((uint8_t)gDim);
    b.put<uint8_t>(sit ? 1 : 0); if (sit) b.put<float>(sitYaw); for (int i = 0; i < 4; i++) b.put<int32_t>(netWireId(arm[i].id));
    return b;
}
static void netSendStateX(int k, double x, double y, double z, float yaw, float pitch, float swing, int held, bool sneak, int gm, int bowT, bool fire, bool sit, float sitYaw, const Slot* arm) { if (netOn) netBroadcast(netXPacket(k, x, y, z, yaw, pitch, swing, held, sneak, gm, bowT, fire, sit, sitYaw, arm)); }   // 1x por tick
static void netSendXGone(int k) { if (!netOn) return; NBuf b = netMk(NP_XSTATE); b.put<uint8_t>((uint8_t)k); b.put<uint8_t>(0); netBroadcast(b); }   // extra saiu (split desligado/menos jogadores)
static void netUpdate(float dt) {
    const Uint32 now = SDL_GetTicks(); netEditRepeatTick(now); propNetRepeatTick(now);
    lanTick(now);   // descoberta de servidores (aba Multiplayer) e resposta do host
    if (netSock < 0) return;
    netPoll(now); voiceTick(now);
    if (!netHost && (gJoin == NJ_CONNECTING || gJoin == NJ_WELCOMED || gJoin == NJ_INGAME) && now - netLastHello > (gGuestReady ? 1000u : 500u)) {   // HELLO ate o WELCOME; depois mantem a conexao viva durante o loading e pede a sincronizacao ("pronto")
        netLastHello = now; NBuf h = netMk(NP_HELLO); h.put<uint8_t>(NET_VER); h.put<uint8_t>(gGuestReady ? 1 : 0); netPutName(h); h.put<uint8_t>((uint8_t)BL_PLAT); netTo(netHostAddr, h);
    }
    if (gJoin == NJ_CONNECTING && now - gJoinT0 > 7000) { logWarn("[NET] sem resposta do host %s em 7 s (firewall/IP/porta UDP?)", gJoinMsg.c_str()); gJoin = NJ_FAILED; gJoinMsg = "Sem resposta do servidor. Confira o IP, a porta (47777 UDP) e o firewall."; }
    if (gCapeNetDirty) { gCapeNetDirty = false; if (netHost) { if (!peers.empty()) netCapeSendMine(nullptr); } else gCapeT = 0; }   // trocou de capa: manda ja
    if (netHost && !peers.empty() && now - gCapeT > 30000) { gCapeT = now; netCapeSendAll(nullptr); }
    else if (!netHost && netConn && gJoin == NJ_INGAME && (gCapeT == 0 || now - gCapeT > 30000)) { gCapeT = now ? now : 1; netCapeSendMine(nullptr); }
    netCapePump();
    if (gSkinNetDirty) { gSkinNetDirty = false; gSkinT = 0; }   // trocou skin de algum jogador: reenvia ja
    if (netHost && !peers.empty() && now - gSkinT > 20000) { gSkinT = now; netSkinSendAll(nullptr); }   // reenvia (perda de UDP)
    else if (!netHost && netConn && gJoin == NJ_INGAME && (gSkinT == 0 || now - gSkinT > 20000)) { gSkinT = now ? now : 1; netSkinSend(netSelf, skin, nullptr, slim); netSkinSendExtras(nullptr); }
    if (netHost && !peers.empty()) { static Uint32 pingT = 0; if (now - pingT > 2000) { pingT = now; NBuf pb = netMk(NP_PING); pb.put<uint32_t>(now); netBroadcast(pb); } }
    if (netHost && !peers.empty()) { static Uint32 resT = 0; if (now - resT > 8000) { resT = now; for (const NetPeer& q : peers) netResRecordId(q.id); } }
    if (netHost) {
        static Uint32 rosterT = 0; if (now - rosterT > 5000) { rosterT = now; netRosterSend(); }   // reenvia a lista de nicks (perda de UDP / convidado que chegou antes do WELCOME)
        for (size_t i = 0; i < peers.size();) {   // timeout de quem sumiu
            if (now - peers[i].seen < 6000) { ++i; continue; }
            const int id = peers[i].id; const std::string who = netLabel(id); netResRecordId(id); modNetLeave(id); peers.erase(peers.begin() + i); remotes.erase(id); netSkinForget(id);
            NBuf by; by.put<uint8_t>(NP_BYE); by.put<uint8_t>((uint8_t)id); netBroadcast(by);
            netSay(who + " perdeu a conexão");
        }
        for (auto& p : peers) for (int k = 0; k < 8 && !p.q.empty(); k++) { netTo(p.a, p.q.front()); p.q.pop_front(); }
    } else if (netConn && now - netHostSeen > 8000) { netConn = false; netOn = false; netDropAllRemotes(); chatAdd("Conexão com o host perdida.", 0xFF5555); }
    netOn = netHost ? !peers.empty() : netConn;
    if (now - netLastRec > 1000) {   // aplica edições que chegaram antes do chunk existir
        netLastRec = now;
        for (auto it = netPend.begin(); it != netPend.end();) {
            int bx, by, bz; unk3(it->first, bx, by, bz);
            if (((by >> 10) & 3) == gDim && getC(fdiv(bx, CW), fdiv(bz, CW))) { const int id = netEditId(it->second), meta = netEditMeta(it->second); it = netPend.erase(it); netApplyEdit(bx, by, bz, id, meta); } else ++it;
        }
    }
    for (int pass = 0; pass < 2; pass++) { auto& RM = pass ? remotesX : remotes; for (auto it = RM.begin(); it != RM.end();) {
        RemotePl& r = it->second;
        if (r.seen && now - r.seen > 8000) { it = RM.erase(it); continue; }
        if (r.swinging) { r.swing += dt / .3f; if (r.swing >= 1.f) { r.swing = 0; r.swinging = false; } }   // balanço contínuo por frame, igual ao local
        ++it;
    } }
}
static GLuint netSkinFromPx(const uint8_t* px) {   // textura propria; nao mexe no modelo nem na skin do jogador local
    std::vector<uint8_t> bak(skin, skin + sizeof skin); const GLuint keep = skinTex; skinTex = 0;
    memcpy(skin, px, sizeof skin); uploadSkin(); const GLuint t = skinTex;
    skinTex = keep; memcpy(skin, bak.data(), sizeof skin); return t;
}
static GLuint netSkinTexFor(int id) {   // skin do remoto; sem skin recebida ainda: a padrao (Steve), nunca a do jogador local
    static GLuint def = 0; static bool defTried = false;
    if (id >= 1000) id = id - 1000 + 16;   // extra do split (netXKey) -> dono 16 + cliente*4 + k
    auto it = gSkins.find(id);
    if (it != gSkins.end() && it->second.px.size() == (size_t)SKIN_BYTES) {
        SkinSlot& sl = it->second;
        if (sl.dirty || !sl.tex) { if (sl.tex) glDeleteTextures(1, &sl.tex); sl.tex = netSkinFromPx(sl.px.data()); sl.dirty = false; }
        return sl.tex;
    }
    if (!defTried) { defTried = true;
        std::vector<uint8_t> bak(skin, skin + sizeof skin); const bool bs = slim, ba = slimAuto; const GLuint keep = skinTex;
        if (loadSkin("assets/skins/default.png")) { skinTex = 0; uploadSkin(); def = skinTex; }
        skinTex = keep; memcpy(skin, bak.data(), sizeof skin); slim = bs; slimAuto = ba; uploadSkin(); buildModel(); }
    return def;
}
static bool netSlimFor(int id) { if (id >= 1000) id = id - 1000 + 16; auto it = gSkins.find(id); return it != gSkins.end() && it->second.slim; }
struct NetSkinSwap {   // textura + bracos (fino/normal) do remoto; restaura ao fim (patchSlim.1: remonta o modelo so se diferir do meu)
    GLuint keep; bool ks, ch;
    NetSkinSwap(GLuint t, bool sl) : keep(skinTex), ks(slim), ch(false) { if (t) skinTex = t; if (sl != slim) { slim = sl; buildModel(); ch = true; } }
    ~NetSkinSwap() { skinTex = keep; if (ch) { slim = ks; buildModel(); } }
};
static void netDraw(float pt) {
    for (int pass = 0; pass < 2; pass++) for (auto& kv : (pass ? remotesX : remotes)) {
        const RemotePl& r = kv.second; if (!r.init || r.dim != gDim || (r.gm == 3 && gGm != 3)) continue;
        NetSkinSwap skinSwap(netSkinTexFor(kv.first), netSlimFor(kv.first));   // cada remoto com a propria skin (restaura ao fim da iteracao)
        const float bodyY = r.pBodyYaw + (r.bodyYaw - r.pBodyYaw) * pt, headY = r.pyaw + (r.yaw - r.pyaw) * pt;
        Pose p; for (int i = 0; i < 4; i++) p.worn[i] = r.worn[i]; p.headYaw = wrap180(headY - bodyY); p.headPitch = r.ppitch + (r.pitch - r.ppitch) * pt;
        p.limb = r.limbSwing - r.limbAmt * (1.f - pt); p.amp = std::min(1.f, r.pLimbAmt + (r.limbAmt - r.pLimbAmt) * pt);
        p.atk = r.swinging ? r.swing : 0.f; p.held = r.held; p.bow = r.bow >= 0 ? (float)r.bow : -1.f; p.age = r.ageTicks + pt; p.sneak = r.sneak; p.hurt = (r.hurtT > 0 || r.deathT >= 0) ? 1.f : 0.f;
        { auto ci = gCapes.find(kv.first); if (ci != gCapes.end() && ci->second.done) { p.capeTex = ci->second.anim.texAt(SDL_GetTicks()); p.capeVy = (float)(r.y - r.py); } }   // patchCapa.1
        p.elySm = const_cast<ElySm*>(&r.elySm); p.elyWorn = (r.ely & 1) && r.gm != 3; p.elyFly = p.elyWorn && (r.ely & 2);
        if (p.elyFly) { p.elyTicks = r.elyTicks + pt; p.elyMot[0] = (float)(r.x - r.px); p.elyMot[1] = (float)(r.y - r.py); p.elyMot[2] = (float)(r.z - r.pz);
            const float yr = (r.pyaw + (r.yaw - r.pyaw) * pt) * .0174533f, pr = (r.ppitch + (r.pitch - r.ppitch) * pt) * .0174533f;
            p.elyLook[0] = -sinf(yr) * cosf(pr); p.elyLook[1] = sinf(pr); p.elyLook[2] = -cosf(yr) * cosf(pr); }
        const BoatEnt* rb = boatOfRider(kv.first); if (!rb) rb = boatOfPax(kv.first);
        if (rb) {   // remoto montado (condutor ou passageiro, patchBoat2.1): preso ao assento do bote (balanço/inclinação do casco), sentado, remando no ritmo dos remos
            const float by = boatYawLerp(*rb, pt);
            Pose q; q.headYaw = std::max(-105.f, std::min(105.f, wrap180(headY - by))); q.headPitch = p.headPitch; q.sit = true; q.held = r.held; q.age = r.ageTicks + pt; q.hurt = r.hurtT > 0 ? 1.f : 0.f;
            q.atk = r.swinging ? r.swing : 0.f;
            boatRowPose(q, *rb, pt, rb->rider == kv.first);
            rdPushMatrix(); double sf = 0, sl = 0; boatSeatNet(*rb, kv.first, sf, sl); boatRiderBegin(*rb, pt, nullptr, sf, sl); rdRotatef(by, 0, 1, 0);
            entLightAt(rb->x, rb->y + 1.0, rb->z, gEntDim); drawPlayer(q); entDimReset();
            rdPopMatrix(); continue;
        }
        if (r.deathT >= 20) continue;   // 1.8.9: o corpo some 20 ticks depois da morte
        if (r.sleep) { p.sleep = true; p.sneak = false; p.limb = 0; p.amp = 0; p.atk = 0.f; p.headYaw = 0.f; }   // patchNet.2: deitado na cama
        else if (r.sit) { p.sit = true; p.sneak = false; p.limb = 0; p.amp = 0; p.atk = r.swinging ? r.swing : 0.f; p.headYaw = std::max(-105.f, std::min(105.f, wrap180(headY - bodyY))); }   // cadeira: pernas para a frente, como no bote
        rdPushMatrix(); rdTranslatef((float)(r.px + (r.x - r.px) * pt), (float)(r.py + (r.y - r.py) * pt), (float)(r.pz + (r.z - r.pz) * pt)); rdRotatef(bodyY, 0, 1, 0);
        entLightAt(r.x, r.y + 1.0, r.z, gEntDim);
        if (r.deathT >= 0) {   // RendererLivingEntity.rotateCorpse: tomba ate 90 graus (sqrt((t-1)/20*1.6)) e fica avermelhado
            float f = sqrtf(std::max(0.f, (r.deathT + pt - 1.f) / 20.f * 1.6f)); if (f > 1.f) f = 1.f;
            rdRotatef(-f * 90.f, 0, 0, 1); gEntDim[1] *= .4f; gEntDim[2] *= .4f;
        }
        drawPlayer(p);
        if ((r.ely & 4) && r.gm != 3 && r.deathT < 0) drawFireWH(.6f, 1.8f, bodyY);   // jogador remoto em chamas
        entDimReset();
        rdPopMatrix();
    }
}
// ---- nametag acima do jogador remoto (como o Minecraft: billboard, fundo preto 25%, texto branco com sombra, 1/60 do bloco por pixel x 1.6) ----
static float gNetTagYaw = 0.f, gNetTagPitch = 0.f; static bool gNetTagOn = false;   // o loop principal liga e passa a camera (so na passada principal)
static bool netTagVisible(const RemotePl& r, double dx, double dy, double dz) {   // some agachado, morto, espectador alheio ou alem de 64 blocos
    if (!r.init || r.sneak || r.deathT >= 0 || (r.gm == 3 && gGm != 3)) return false;
    return dx * dx + dy * dy + dz * dz <= 64.0 * 64.0;
}
struct NetTagState { bool cull, lit, blend; NetTagState() : cull(rdIsEnabled(GL_CULL_FACE)), lit(rdIsEnabled(GL_LIGHTING)), blend(rdIsEnabled(GL_BLEND)) {
        rdDisable(GL_CULL_FACE); rdDisable(GL_LIGHTING); rdEnable(GL_BLEND); rdBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA); rdDepthMask(GL_FALSE); }   // sem escrever profundidade: o texto nao briga com o fundo; paredes ainda escondem
    ~NetTagState() { glColor4f(1, 1, 1, 1); rdDepthMask(GL_TRUE); rdEnable(GL_TEXTURE_2D); if (cull) rdEnable(GL_CULL_FACE); if (lit) rdEnable(GL_LIGHTING); if (!blend) rdDisable(GL_BLEND); } };
static void netTagOne(const std::string& nm, double x, double y, double z, unsigned rgb = 0xFFFFFF, bool xray = false, int plat = -1) {   // 1 nametag no ponto (pes do jogador); rgb = cor do time; xray = mesmo time: tambem aparece atras de paredes (esmaecida, como o Minecraft)
    const GLuint ptex = plat >= 0 ? platTex(plat) : 0; const float iw = ptex ? 10.f : 0.f, w = textWidth(nm.c_str(), 1.f) + iw, s = 0.016666668f * 1.6f, cr = ((rgb >> 16) & 255) / 255.f, cg = ((rgb >> 8) & 255) / 255.f, cb = (rgb & 255) / 255.f;
    rdPushMatrix(); rdTranslatef((float)x, (float)y + 2.3f, (float)z);   // altura do jogador (1.8) + 0.5
    rdRotatef(gNetTagYaw, 0, 1, 0); rdRotatef(gNetTagPitch, 1, 0, 0); rdScalef(s, -s, s);   // inverso da rotacao da camera: sempre de frente, sem distorcer com FOV
    for (int pass = xray ? 0 : 1; pass < 2; pass++) {   // passada 0: sem teste de profundidade (atras de paredes); passada 1: normal
        if (pass == 0) rdDisable(GL_DEPTH_TEST);
        rdDisable(GL_TEXTURE_2D); glColor4f(0.f, 0.f, 0.f, pass ? .25f : .125f);
        glBegin(GL_QUADS); glVertex3f(-w / 2 - 1, -1, 0); glVertex3f(-w / 2 - 1, 8, 0); glVertex3f(w / 2 + 1, 8, 0); glVertex3f(w / 2 + 1, -1, 0); glEnd();
        if (ptex) { rdEnable(GL_TEXTURE_2D); glBindTexture(GL_TEXTURE_2D, ptex); glColor4f(1.f, 1.f, 1.f, pass ? 1.f : .5f);   // patchPlat.1: icone da plataforma 8x8 antes do nick
            glBegin(GL_QUADS); glTexCoord2f(0, 0); glVertex3f(-w / 2, 0, 0); glTexCoord2f(0, 1); glVertex3f(-w / 2, 8, 0); glTexCoord2f(1, 1); glVertex3f(-w / 2 + 8, 8, 0); glTexCoord2f(1, 0); glVertex3f(-w / 2 + 8, 0, 0); glEnd(); }
        text(-w / 2 + iw, 0.f, 1.f, nm.c_str(), cr, cg, cb, -1.f, pass ? 1.f : .5f);
        if (pass == 0) rdEnable(GL_DEPTH_TEST);
    }
    rdPopMatrix();
}
static void netDrawTags(float pt) {
    if (!gNetTagOn) return;
    NetTagState gl;
    for (int pass = 0; pass < 2; pass++) for (auto& kv : (pass ? remotesX : remotes)) {
        const RemotePl& r = kv.second; if (r.dim != gDim) continue;
        const double x = r.px + (r.x - r.px) * pt, y = r.py + (r.y - r.py) * pt, z = r.pz + (r.z - r.pz) * pt;
        if (!netTagVisible(r, x - gCamW[0], y - gCamW[1], z - gCamW[2])) continue;
        netTagOne(netLabel(kv.first) + (gNetTyping.count(kv.first) && SDL_GetTicks() - gNetTyping[kv.first] < 60000 ? " ..." : ""), x, y, z, teamRgbOf(netBaseId(kv.first)), true, platOf(kv.first));
    }
}
static void netDrawTagLocal(const std::string& nm, double x, double y, double z, bool sneak, bool dead) {   // split: nick do OUTRO jogador local acima do corpo (mesma regra das remotas)
    if (!gNetTagOn || sneak || dead) return;
    const double dx = x - gCamW[0], dy = y - gCamW[1], dz = z - gCamW[2]; if (dx * dx + dy * dy + dz * dz > 64.0 * 64.0) return;
    NetTagState gl; netTagOne(nm, x, y, z, 0xFFFFFF, true, BL_PLAT);
}
static int teamColorParse(const std::string& s0) {   // nome em ingles (como o Minecraft), em portugues ou numero 0-15; -1 = invalido
    const std::string s = foldAscii(s0.c_str());
    for (int i = 0; i < 16; i++) if (s == TEAM_COLOR[i]) return i;
    static const struct { const char* n; int c; } PT[] = {{"preto", 0}, {"azul_escuro", 1}, {"verde_escuro", 2}, {"ciano_escuro", 3}, {"vermelho_escuro", 4}, {"roxo", 5}, {"ouro", 6}, {"dourado", 6}, {"cinza", 7}, {"cinza_escuro", 8}, {"azul", 9}, {"verde", 10}, {"ciano", 11}, {"vermelho", 12}, {"rosa", 13}, {"amarelo", 14}, {"branco", 15}};
    for (const auto& p : PT) if (s == p.n) return p.c;
    if (!s.empty() && s.size() <= 2 && s.find_first_not_of("0123456789") == std::string::npos && atoi(s.c_str()) < 16) return atoi(s.c_str());
    return -1;
}
// /team add|remove|color|join|leave|list. Devolve linhas separadas por '\n'; comeco '!' = erro (chat_debug.inc)
static std::string cmdTeam(const std::vector<std::string>& a) {
    const std::string sub = a.empty() ? "list" : foldAscii(a[0].c_str());
    if (sub == "list" || sub == "lista") {
        if (gTeams.empty()) return "Não há times. Use /team add <nome> [cor]";
        std::string r; for (const TeamDef& t : gTeams) { std::string m; for (const auto& kv : gTeamOfId) if (nickEq(kv.second, t.name)) m += (m.empty() ? "" : ", ") + netLabel(kv.first); r += "Time " + t.name + " (" + TEAM_COLOR[t.col & 15] + "): " + (m.empty() ? "sem membros" : m) + "\n"; }
        return r;
    }
    if (netOn && !netHost) return "!Só o host pode criar e alterar times.";
    const std::string usage = "!Uso: /team add <nome> [cor] | remove <nome> | color <nome> <cor> | join <nome> [nick] | leave [nick] | list";
    std::string cores; for (int i = 0; i < 16; i++) cores += (i ? ", " : "") + std::string(TEAM_COLOR[i]);
    auto done = [&](const std::string& m) { teamRebuild(); netRosterSend(); return m; };
    if (sub == "add") {
        if (a.size() < 2 || a.size() > 3) return usage;
        if (!nickValid(a[1])) return "!Nome de time inválido (1 a 16 caracteres: A-Z a-z 0-9 _)";
        if (teamFind(a[1]) >= 0) return "!Já existe um time chamado " + a[1];
        if (gTeams.size() >= 16) return "!Limite de 16 times";
        int col = 15; if (a.size() == 3) { col = teamColorParse(a[2]); if (col < 0) return "!Cor desconhecida: " + a[2] + "  (" + cores + ")"; }
        gTeams.push_back({a[1], col}); return done("Time " + a[1] + " criado");
    }
    if (sub == "remove" || sub == "remover") {
        if (a.size() != 2) return usage; const int t = teamFind(a[1]); if (t < 0) return "!Time inexistente: " + a[1];
        const std::string n = gTeams[t].name; gTeams.erase(gTeams.begin() + t);
        for (auto it = gTeamOfNick.begin(); it != gTeamOfNick.end();) it = nickEq(it->second, n) ? gTeamOfNick.erase(it) : std::next(it);
        return done("Time " + n + " removido");
    }
    if (sub == "color" || sub == "cor") {
        if (a.size() != 3) return usage; const int t = teamFind(a[1]); if (t < 0) return "!Time inexistente: " + a[1];
        const int col = teamColorParse(a[2]); if (col < 0) return "!Cor desconhecida: " + a[2] + "  (" + cores + ")";
        gTeams[t].col = col; return done("Cor do time " + gTeams[t].name + ": " + TEAM_COLOR[col]);
    }
    if (sub == "join" || sub == "entrar" || sub == "leave" || sub == "sair") {
        const bool join = sub == "join" || sub == "entrar"; const size_t need = join ? 2 : 1;
        if (a.size() < need || a.size() > need + 1) return usage;
        int t = -1; if (join) { t = teamFind(a[1]); if (t < 0) return "!Time inexistente: " + a[1]; }
        std::string nick = a.size() == need + 1 ? a[need] : netName(); bool found = false;
        for (const std::string& n : cmdPlayerList()) if (nickEq(n, nick)) { nick = n; found = true; }
        if (!found) return "!Jogador não encontrado: " + nick;
        if (join) { gTeamOfNick[teamKey(nick)] = gTeams[t].name; return done(nick + " entrou no time " + gTeams[t].name); }
        if (!gTeamOfNick.erase(teamKey(nick))) return "!" + nick + " não está em nenhum time";
        return done(nick + " saiu do time");
    }
    return usage;
}
static const char* netInit(int argc, char** argv, SDL_Window* win) {   // a rede NAO abre sozinha: so por --join/--host ou pelo menu
    const char* skin = "skin.png"; bool skinSet = false; netWin = win;
    for (int i = 1; i < argc; i++) {
        const std::string a = argv[i];
        if (a == "--join" && i + 1 < argc) gCliJoin = argv[++i];
        else if (a == "--host") gCliHost = true;
        else if (a == "--port" && i + 1 < argc) { const int pp = atoi(argv[++i]); if (pp >= 1 && pp <= 65535) gNetPort = pp; else fprintf(stderr, "--port invalido (%d): usando %d\n", pp, gNetPort); }
        else if (a.rfind("--", 0) != 0 && !skinSet) { skin = argv[i]; skinSet = true; }
    }
    return skin;
}
static void netClose() { netStop(); }

static void netSendMobSpawn(int type, double x, double y, double z, float yaw, bool baby = false) { if (!netOn || netHost) return; NBuf b = netMk(NP_MOBSPAWN); b.put<uint8_t>((uint8_t)type); b.put<double>(x); b.put<double>(y); b.put<double>(z); b.put<float>(yaw); b.put<uint8_t>((uint8_t)gDim); b.put<uint8_t>(baby ? 1 : 0); netBroadcast(b);   /* patchBabyEgg.1: byte extra = filhote (get<> devolve 0 se faltar: compativel com versao antiga) */ }
static void netSendTntReq(int x, int y, int z) { if (!netOn || netHost) return; NBuf b = netMk(NP_TNTREQ); b.put<int32_t>(x); b.put<int32_t>(y); b.put<int32_t>(z); b.put<uint8_t>((uint8_t)gDim); netBroadcast(b); }
static void netSendTyping(bool on) { if (!netOn) return; NBuf b = netMk(NP_TYPING); b.put<uint8_t>(on ? 1 : 0); netBroadcast(b); }
static void netResRecordId(int id) {   // host: guarda dimensao e posicao do convidado ao sair (ou periodicamente), para ele voltar de onde parou
    if (!netHost || id == 0) return; auto it = remotes.find(id); if (it == remotes.end() || !it->second.init) return;
    const std::string nm = netLabel(id); if (nm.empty() || nm.rfind("Jogador ", 0) == 0) return;
    mpResRecord(nm, it->second.dim, it->second.x, it->second.y, it->second.z);
}
