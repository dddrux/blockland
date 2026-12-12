// ---------- mini-APIs para modulos (patchMod.1) ----------
// Fachada FINA e estavel sobre o jogo: um modulo novo usa so api::* e nao precisa ler world.inc/chat_debug.inc/etc.
// Nada aqui muda o comportamento do jogo: so chama funcoes que ja existem. Ver src/modules/README.md.
//   api::blk   blocos        api::chat  mensagens        api::hud   desenho 2D        api::item  itens
//   api::mob   mobs          api::arg   argumentos de /comando   api::Cmd  tabela de comandos   api::Cfg  config propria
namespace api {
    // ---- blocos (multiplayer sincronizado) ----
    namespace blk {
        static inline int get(int x, int y, int z)  { return getB(x, y, z); }
        static inline int meta(int x, int y, int z) { return getM(x, y, z); }
        static inline void set(int x, int y, int z, int id, int meta = 0) { setBM(x, y, z, id, meta); netSendBlock(x, y, z, id, meta); }   // local + rede
        static inline void setLocal(int x, int y, int z, int id, int meta = 0) { setBM(x, y, z, id, meta); }                              // so neste cliente
        static inline bool isAir(int x, int y, int z) { return getB(x, y, z) == AIR; }
        // ---- areas (patchApi.7): caixa entre dois cantos (qualquer ordem). Colunas de chunk NAO carregadas sao puladas; y fica em 0..CH-1 ----
        static inline bool loaded(int x, int z) { return getC(fdiv(x, CW), fdiv(z, CW)) != nullptr; }
        struct Box { int x1, y1, z1, x2, y2, z2; };
        static inline Box box(int ax, int ay, int az, int bx, int by, int bz) { return { std::min(ax, bx), std::max(0, std::min(ay, by)), std::min(az, bz), std::max(ax, bx), std::min(CH - 1, std::max(ay, by)), std::max(az, bz) }; }
        // each: chama fn(x, y, z) em cada bloco da caixa (ate maxN visitados); devolve quantos visitou. Ex.: api::blk::each(a, b, c, d, e, f, [&](int x, int y, int z) { ... });
        template <class F> static inline int each(int ax, int ay, int az, int bx, int by, int bz, F fn, int maxN = 32768) {
            const Box b = box(ax, ay, az, bx, by, bz); int n = 0;
            for (int y = b.y1; y <= b.y2; ++y) for (int z = b.z1; z <= b.z2; ++z) for (int x = b.x1; x <= b.x2; ++x) { if (n >= maxN) return n; if (!loaded(x, z)) continue; fn(x, y, z); ++n; }
            return n; }
        // fill: poe id/meta em toda a caixa e devolve quantos blocos MUDARAM. fill = local + rede (limite 1024 mudancas: cada bloco e 1 pacote); fillLocal = so neste cliente (limite 32768)
        static inline int fillImpl(int ax, int ay, int az, int bx, int by, int bz, int id, int meta, int maxChanged, bool net) {
            int n = 0; each(ax, ay, az, bx, by, bz, [&](int x, int y, int z) { if (n >= maxChanged || (getB(x, y, z) == id && getM(x, y, z) == meta)) return; if (net) set(x, y, z, id, meta); else setLocal(x, y, z, id, meta); ++n; }, 1 << 30);
            return n; }
        static inline int fill(int ax, int ay, int az, int bx, int by, int bz, int id, int meta = 0, int maxChanged = 1024) { return fillImpl(ax, ay, az, bx, by, bz, id, meta, maxChanged, true); }
        static inline int fillLocal(int ax, int ay, int az, int bx, int by, int bz, int id, int meta = 0, int maxChanged = 32768) { return fillImpl(ax, ay, az, bx, by, bz, id, meta, maxChanged, false); }
        // count: quantos blocos da caixa tem esse id
        static inline int count(int ax, int ay, int az, int bx, int by, int bz, int id) { int n = 0; each(ax, ay, az, bx, by, bz, [&](int x, int y, int z) { if (getB(x, y, z) == id) ++n; }, 1 << 30); return n; }
    }
    // ---- chat ----
    namespace chat {
        static inline void say(const std::string& s, unsigned rgb = 0xFFFFFF) { chatAdd(s, rgb); }
        static inline void ok(const std::string& s)  { chatAdd(s, 0x55FF55); }
        static inline void err(const std::string& s) { chatAdd(s, 0xFF5555); }
    }
    // ---- jogador local (patchApi.2): estado sem mexer em globais do jogo ----
    namespace player {
        static inline int hp()   { return gHP; }                      // 0..20 (meios-coracoes)
        static inline int food() { return gFood; }                    // 0..20
        static inline int gamemode() { return gGm; }                  // 0 sobrevivencia, 1 criativo, 2 aventura, 3 espectador
        static inline bool isCreative() { return creative; }          // true em criativo e espectador
        static inline int level() { return xpLevel(gXpTot); }
        static inline int heldSlot() { return gModHeldSel; }          // slot da hotbar (0..8)
        static inline Slot& held() { return inv[gModHeldSel]; }       // item na mao (id 0 = vazio)
        static inline int heldId() { return inv[gModHeldSel].id; }
        static inline bool hurt(int n, const char* why = "mod") { return survDamage(n, why, false); }   // com armadura/invulnerabilidade; so sobrevivencia
        static inline void heal(int n) { gHP = std::max(0, std::min(20, gHP + n)); }
        static inline void feed(int n) { gFood = std::max(0, std::min(20, gFood + n)); }
        static inline int bx(const Phys& P) { return (int)std::floor(P.x); }   // bloco dos pes
        static inline int by(const Phys& P) { return (int)std::floor(P.y); }
        static inline int bz(const Phys& P) { return (int)std::floor(P.z); }
        static inline int below(const Phys& P) { return getB(bx(P), (int)std::floor(P.y - 0.01), bz(P)); }   // id do bloco sob os pes
    }
    // ---- HUD 2D (chame hud::begin/end dentro de onDrawHud) ----
    namespace hud {
        static inline void begin(int w, int h) { uiOrtho(w, h); rdDisable(GL_TEXTURE_2D); }
        static inline void end() { uiEnd(); }
        static inline void rect(float x, float y, float w, float h, unsigned rgb, float a = 1.f) { flat(x, y, w, h, ((rgb >> 16) & 255) / 255.f, ((rgb >> 8) & 255) / 255.f, (rgb & 255) / 255.f, a); }
        static inline void text(float x, float y, float sc, const std::string& s, unsigned rgb = 0xFFFFFF) {
            rdEnable(GL_TEXTURE_2D); ::text(x, y, sc, s.c_str(), ((rgb >> 16) & 255) / 255.f, ((rgb >> 8) & 255) / 255.f, (rgb & 255) / 255.f, sc); rdDisable(GL_TEXTURE_2D); }
        static inline float width(const std::string& s, float sc) { return textWidth(s.c_str(), sc); }
    }
    // ---- mundo: hora e clima (patchApi.3) ----
    namespace world {
        static inline long long time() { return gWorldTime; }                        // ticks totais (24000 = 1 dia)
        static inline int timeOfDay() { return (int)(gWorldTime % 24000); }          // 0 amanhecer, 6000 meio-dia, 12000 por do sol, 18000 meia-noite
        static inline long long day() { return gWorldTime / 24000; }                 // numero do dia (0 = primeiro)
        static inline bool isNight() { const int t = timeOfDay(); return t >= 13000 && t < 23000; }
        static inline bool isDay() { return !isNight(); }
        static inline void setTimeOfDay(int t) { gWorldTime = gWorldTime - timeOfDay() + ((t % 24000) + 24000) % 24000; netTimePush(); }   // mantem o dia; sincroniza na rede
        static inline int weather() { return gWeather; }                             // 0 limpo, 1 chuva, 2 tempestade
        static inline bool isRaining() { return gWeather >= 1; }
        static inline bool isThunder() { return gWeather == 2; }
        static inline void setWeather(int w, int seconds = 600) { gWeather = std::max(0, std::min(2, w)); gWxLeft = std::max(1, seconds) * 20; netTimePush(); }
        static inline int dim() { return gDim; }                                     // 0 superficie, 1 nether, 2 fim, 3 rubra
    }
    // ---- rede para modulos (patchApi.4): mensagens por CANAL, sem mexer em net.inc ----
    //   api::net::on("meu_canal", [](int sender, api::net::Msg& m) { int x = m.get<int32_t>(); std::string s = m.str(); ... });   // registre em onInit
    //   api::net::Msg m; m.put<int32_t>(5); m.str("oi"); api::net::all("meu_canal", m);   // todos (inclusive voce) | api::net::send = so os outros
    // O host repassa tudo aos convidados. Solo/sem rede: all() entrega so local; send() nao faz nada. O campo `sender` NAO e verificado (confie so em jogo entre amigos).
    namespace net {
        struct Msg {
            std::string d; size_t r = 0; bool bad = false;   // bad = leu alem do fim (patchApiNet.1)
            template <class T> void put(T v) { d.append((const char*)&v, sizeof v); }
            template <class T> T get() { T v{}; if (r + sizeof v <= d.size()) { memcpy(&v, d.data() + r, sizeof v); r += sizeof v; } else bad = true; return v; }
            void str(const std::string& s) { const size_t l = std::min<size_t>(s.size(), 1000); put<uint16_t>((uint16_t)l); d.append(s, 0, l); }
            std::string str() { const size_t l = get<uint16_t>(); if (r + l > d.size()) { bad = true; return ""; } std::string s = d.substr(r, l); r += l; return s; }
            bool eof() const { return r >= d.size(); }
            bool ok() const { return !bad; }                          // use depois de ler: false = mensagem curta/corrompida
            size_t size() const { return d.size(); }                  // limite por mensagem: 1200 bytes
            // estilo fluxo: m << 5 << 1.5f << "texto";   int x; std::string s; m >> x >> s;
            template <class T> Msg& operator<<(const T& v) { put<T>(v); return *this; }
            Msg& operator<<(const std::string& s) { str(s); return *this; }
            Msg& operator<<(const char* s) { str(s); return *this; }
            template <class T> Msg& operator>>(T& v) { v = get<T>(); return *this; }
            Msg& operator>>(std::string& s) { s = str(); return *this; }
        };
        typedef std::function<void(int sender, Msg& m)> Handler;   // aceita lambda COM captura (antes: so ponteiro de funcao)
        struct Stats { unsigned sent = 0, recv = 0, bytesOut = 0, bytesIn = 0; bool debug = false; };
        static inline Stats& stats() { static Stats s; return s; }
        static inline bool fits(const Msg& m) { if (m.d.size() <= 1200) return true; logWarn("[modnet] mensagem de %d bytes passa do limite de 1200: nao enviada", (int)m.d.size()); return false; }
        static inline std::vector<std::pair<std::string, Handler>>& handlers() { static std::vector<std::pair<std::string, Handler>> v; return v; }
        static inline void on(const std::string& chan, Handler h) { handlers().push_back({chan.substr(0, 32), h}); }
        static inline bool isOn() { return ::netOn; }
        static inline bool isHost() { return !::netOn || ::netHost; }   // solo conta como host (autoridade local)
        static inline int self() { return ::netSelf; }                  // id de rede (0 = host)
        static inline void deliver(const std::string& chan, int sender, const std::string& data) {
            stats().recv++; stats().bytesIn += (unsigned)data.size(); if (stats().debug) logInfo("[modnet] recv '%s' de %d (%d bytes)", chan.c_str(), sender, (int)data.size());
            auto& hs = handlers(); for (size_t i = 0; i < hs.size(); ++i) if (hs[i].first == chan) { Handler h = hs[i].second; Msg m; m.d = data; h(sender, m); } }
        static inline NBuf pack(const std::string& chan, const Msg& m) {
            NBuf b = netMk(NP_MODMSG); const size_t cl = std::min<size_t>(chan.size(), 32), dl = std::min<size_t>(m.d.size(), 1200);
            b.put<uint8_t>((uint8_t)cl); for (size_t i = 0; i < cl; ++i) b.put<uint8_t>((uint8_t)chan[i]);
            b.put<uint16_t>((uint16_t)dl); memcpy(b.d + b.n, m.d.data(), dl); b.n += (int)dl; return b; }
        static inline bool send(const std::string& chan, const Msg& m) { if (!::netOn || !fits(m)) return false; stats().sent++; stats().bytesOut += (unsigned)m.d.size(); if (stats().debug) logInfo("[modnet] send '%s' (%d bytes)", chan.c_str(), (int)m.d.size()); netBroadcast(pack(chan, m)); return true; }   // so os OUTROS
        static inline void all(const std::string& chan, const Msg& m) { send(chan, m); deliver(chan, ::netSelf, m.d); }                            // outros + voce
        // patchApi.5: estado para quem entra depois. No HOST, onJoin roda quando um convidado terminou de carregar o mundo: mande o estado atual com sendTo.
        //   api::net::onJoin([](int id) { api::net::Msg m; m.put<int32_t>(meuEstado); api::net::sendTo(id, "meu_canal", m); });
        typedef std::function<void(int id)> JoinHandler;
        static inline std::vector<JoinHandler>& joiners() { static std::vector<JoinHandler> v; return v; }
        static inline void onJoin(JoinHandler h) { joiners().push_back(h); }
        static inline bool sendTo(int id, const std::string& chan, const Msg& m) {   // so o host; entra na fila do convidado (enviada aos poucos)
            if (!::netOn || !::netHost || !fits(m)) return false;
            for (auto& p : ::peers) if (p.id == id) { stats().sent++; stats().bytesOut += (unsigned)m.d.size(); p.q.push_back(pack(chan, m)); return true; }
            return false; }
        // ---- patchApiNet.1: conveniencias ----
        static inline void onHost(const std::string& chan, std::function<void(int, Msg&)> fn) { on(chan, [fn](int s, Msg& m) { if (isHost()) fn(s, m); }); }   // so o host trata (ex.: pedidos de convidados)
        static inline bool toHost(const std::string& chan, const Msg& m) { if (isHost()) { deliver(chan, self(), m.d); return true; } return send(chan, m); }   // convidado -> host (use onHost no receptor)
        struct Player { int id; std::string name; int ping; bool self; };   // ping em ms, -1 = desconhecido
        static inline std::vector<Player> players() {
            std::vector<int> ids; ids.push_back(::netOn ? ::netSelf : 0);
            auto add = [&](int id) { if (id < 1000 && std::find(ids.begin(), ids.end(), id) == ids.end()) ids.push_back(id); };
            if (::netOn) { add(0); for (auto& p : ::peers) add(p.id); for (auto& kv : ::gNetNames) add(kv.first); }
            std::sort(ids.begin(), ids.end()); std::vector<Player> v;
            for (int id : ids) { auto it = ::gNetPing.find(id); v.push_back({id, ::netLabel(id), it == ::gNetPing.end() ? -1 : it->second, id == (::netOn ? ::netSelf : 0)}); }
            return v; }
        static inline int count() { return (int)players().size(); }
        static inline std::string name(int id) { return ::netLabel(id); }
        typedef std::function<void(int id)> LeaveHandler;
        static inline std::vector<LeaveHandler>& leavers() { static std::vector<LeaveHandler> v; return v; }
        static inline void onLeave(LeaveHandler h) { leavers().push_back(h); }   // roda no HOST quando um convidado sai/cai (limpe o estado dele)
        static inline void debug(bool on) { stats().debug = on; }   // loga cada mensagem em logs/ ([modnet])
        // Variavel replicada, dona = host. Convidado que chama set() pede ao host; todos recebem o valor; quem entra depois recebe o atual (onJoin automatico).
        //   static api::net::Var<int> placar("meu_placar", 0);  placar.onChange = [](const int& v) { ... };  placar.set(placar.get() + 1);
        template <class T> struct Var {
            std::string chan; T v{}; std::function<void(const T&)> onChange;
            Var(const Var&) = delete; Var& operator=(const Var&) = delete;
            Var(const std::string& c, T init = T()) : chan(c.substr(0, 30)), v(init) {
                on(chan, [this](int, Msg& m) { T n = m.get<T>(); if (!m.ok()) return; v = n; if (onChange) onChange(v); });
                on(chan + "?", [this](int, Msg& m) { if (!isHost()) return; T n = m.get<T>(); if (m.ok()) set(n); });
                onJoin([this](int id) { Msg m; m.put<T>(v); sendTo(id, chan, m); }); }
            const T& get() const { return v; }
            void set(const T& n) { Msg m; m.put<T>(n); if (isHost()) { v = n; if (onChange) onChange(v); send(chan, m); } else send(chan + "?", m); }
        };
    }
    // ---- itens ----
    namespace item {
        static inline const char* name(int id) { return itemName(id); }
        static inline int give(int id, int n) { return addItem(id, n); }   // devolve o que NAO coube
    }
    // ---- mobs ----
    namespace mob {
        static inline void spawn(int type, double x, double y, double z, float yaw = 0.f) { spawnMob(type, x, y, z, yaw); }   // type = M_* (mobs.inc)
    }
    // ---- argumentos de /comando (puros, sem estado) ----
    namespace arg {
        static inline std::string str(const std::vector<std::string>& a, size_t i, const std::string& def = "") { return i < a.size() ? a[i] : def; }
        static inline int num(const std::vector<std::string>& a, size_t i, int def = 0) { if (i >= a.size()) return def; char* e = nullptr; const long v = strtol(a[i].c_str(), &e, 10); return e && e != a[i].c_str() && !*e ? (int)v : def; }
        static inline double flt(const std::vector<std::string>& a, size_t i, double def = 0) { if (i >= a.size()) return def; char* e = nullptr; const double v = strtod(a[i].c_str(), &e); return e && e != a[i].c_str() && !*e ? v : def; }
        static inline bool has(const std::vector<std::string>& a, size_t n) { return a.size() >= n; }
        static inline std::string join(const std::vector<std::string>& a, size_t from = 0, const std::string& sep = " ") { std::string r; for (size_t i = from; i < a.size(); ++i) { if (i > from) r += sep; r += a[i]; } return r; }   // patchApi.1: "resto da linha" (ex.: mensagem com espacos)
    }
    // ---- tabela de comandos: um modulo com varios /comandos vira uma lista ----
    //   static const api::Cmd CMDS[] = { {"meu_a", "/meu_a <n>", [](const std::vector<std::string>& a, Phys& P) { ...; return true; }}, ... };
    //   onCommand: return api::dispatch(CMDS, sizeof CMDS / sizeof *CMDS, cmd, args, P);   (retorna false se o nome nao for do modulo)
    struct Cmd { const char* name; const char* usage; bool (*fn)(const std::vector<std::string>& args, Phys& P); };   // fn devolve false = uso errado (mostra usage)
    static inline bool dispatch(const Cmd* t, size_t n, const std::string& cmd, const std::vector<std::string>& args, Phys& P) {
        for (size_t i = 0; i < n; ++i) if (cmd == t[i].name) { if (!t[i].fn(args, P)) chat::err(std::string("Uso: ") + t[i].usage); return true; }
        return false;
    }
    // ---- config propria do modulo: arquivo modulo_<nome>.cfg (chave=valor), sem colidir com options.cfg ----
    struct Cfg {
        struct FilePath { std::string p; };   // patchApi.8: Cfg num caminho qualquer (ex.: dentro de saves/<mundo>/)
        std::string path; std::vector<std::pair<std::string, std::string>> kv;
        explicit Cfg(const std::string& modName) : path("modulo_" + modName + ".cfg") { load(); }
        explicit Cfg(const FilePath& f) : path(f.p) { load(); }
        void load() { kv.clear(); FILE* f = fopen(path.c_str(), "rb"); if (!f) return; char ln[512];
            while (fgets(ln, sizeof ln, f)) { std::string s(ln); while (!s.empty() && (s.back() == '\n' || s.back() == '\r')) s.pop_back(); const size_t q = s.find('='); if (q != std::string::npos && q) kv.push_back({s.substr(0, q), s.substr(q + 1)}); }
            fclose(f); }
        bool save() const { FILE* f = fopen(path.c_str(), "wb"); if (!f) return false; for (auto& p : kv) fprintf(f, "%s=%s\n", p.first.c_str(), p.second.c_str()); fclose(f); return true; }
        std::string get(const std::string& k, const std::string& def = "") const { for (auto& p : kv) if (p.first == k) return p.second; return def; }
        int getInt(const std::string& k, int def = 0) const { const std::string v = get(k); if (v.empty()) return def; char* e = nullptr; const long r = strtol(v.c_str(), &e, 10); return e && e != v.c_str() ? (int)r : def; }
        void set(const std::string& k, const std::string& v) { for (auto& p : kv) if (p.first == k) { p.second = v; return; } kv.push_back({k, v}); }
        void setInt(const std::string& k, int v) { set(k, std::to_string(v)); }
        // patchApi.1: leitura/escrita tipada extra
        bool has(const std::string& k) const { for (auto& p : kv) if (p.first == k) return true; return false; }
        double getFlt(const std::string& k, double def = 0) const { const std::string v = get(k); if (v.empty()) return def; char* e = nullptr; const double r = strtod(v.c_str(), &e); return e && e != v.c_str() ? r : def; }
        bool getBool(const std::string& k, bool def = false) const { const std::string v = get(k); if (v == "1" || v == "true" || v == "on" || v == "sim") return true; if (v == "0" || v == "false" || v == "off" || v == "nao") return false; return def; }
        void setBool(const std::string& k, bool v) { set(k, v ? "1" : "0"); }
        void erase(const std::string& k) { for (size_t i = 0; i < kv.size(); ++i) if (kv[i].first == k) { kv.erase(kv.begin() + i); return; } }
    };
    // ---- salvar no mundo (patchApi.8): o modulo grava/le chave=valor em saves/<mundo>/modsave_<nome>.cfg, sem tratar ganchos de mundo ----
    //   api::save::bind("meumod", [](api::Cfg& c) { c.setInt("n", n); }, [](api::Cfg& c) { n = c.getInt("n", 0); }, []() { n = 0; });   // registre em onInit (ou no escopo do arquivo)
    // onSave roda ao salvar (so host/solo); se nao gravar nada o arquivo e apagado. onLoad roda ao carregar (Cfg vazio se nao ha arquivo). onReset roda ao sair do mundo.
    namespace save {
        struct Entry { std::string name; void (*onSave)(Cfg&); void (*onLoad)(Cfg&); void (*onReset)(); };
        static inline std::vector<Entry>& entries() { static std::vector<Entry> v; return v; }
        static inline void bind(const std::string& name, void (*onSave)(Cfg&), void (*onLoad)(Cfg&), void (*onReset)() = nullptr) { entries().push_back({name, onSave, onLoad, onReset}); }
        static inline std::string path(const std::string& dir, const std::string& name) { return "saves/" + dir + "/modsave_" + name + ".cfg"; }
        static inline void doSave(const std::string& dir) {
            for (auto& e : entries()) { if (!e.onSave) continue; Cfg c(Cfg::FilePath{path(dir, e.name)}); c.kv.clear(); e.onSave(c); if (c.kv.empty()) remove(c.path.c_str()); else c.save(); } }
        static inline void doLoad(const std::string& dir) { for (auto& e : entries()) if (e.onLoad) { Cfg c(Cfg::FilePath{path(dir, e.name)}); e.onLoad(c); } }
        static inline void doReset() { for (auto& e : entries()) if (e.onReset) e.onReset(); }
        static inline GameModule mk() { GameModule m; m.name = "api_save"; m.onWorldSave = doSave; m.onWorldLoad = doLoad; m.onWorldReset = doReset; return m; }
    }
}
// patchApi.4: recepcao de NP_MODMSG (chamada por net.inc): [canal u8+bytes][tamanho u16][dados]
static void modNetRecv(NBuf& b, int sender) {
    const int cl = b.get<uint8_t>(); if (b.r + cl > b.n) return; std::string chan((const char*)b.d + b.r, cl); b.r += cl;
    const int dl = b.get<uint16_t>(); if (b.r + dl > b.n) return; api::net::deliver(chan, sender, std::string((const char*)b.d + b.r, dl));
}
static void modNetLeave(int id) { auto v = api::net::leavers(); for (auto& h : v) h(id); }   // patchApiNet.1 (chamada por net.inc)
static void modNetJoin(int id) { for (auto h : api::net::joiners()) h(id); }   // patchApi.5 (chamada por netSyncPeer)
GAME_MODULE_REGISTER_FN(api_save, api::save::mk);   // patchApi.8: liga api::save aos ganchos de mundo
