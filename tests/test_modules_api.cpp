// patchMod.1: mini-APIs de modulos (api::arg, api::Cmd/dispatch, api::Cfg, api::chat) + gancho onEvent.
#include <unistd.h>
#define main game_main
#include "../src/main.cpp"
#include "../src/modules/exemplo/exemplo.inc"
#undef main
void* SDL_GL_GetProcAddress(const char*) { return nullptr; }
Uint32 SDL_GetTicks(void) { return 0; }
SDL_mutex* SDL_CreateMutex() { return (SDL_mutex*)1; } int SDL_LockMutex(SDL_mutex*) { return 0; } int SDL_UnlockMutex(SDL_mutex*) { return 0; }
static int fails = 0, checks = 0;
#define CHECK(c) do { ++checks; if (!(c)) { ++fails; printf("  FALHOU linha %d: %s\n", __LINE__, #c); } } while (0)
#define SECTION(n) printf("[%s]\n", n)
static int gHits = 0;
int main() {
    Phys P; memset(&P, 0, sizeof P);
    SECTION("A1 api::arg");
    const std::vector<std::string> a = {"12", "x", "3.5", "-7"};
    CHECK(api::arg::num(a, 0) == 12 && api::arg::num(a, 1, 99) == 99 && api::arg::num(a, 9, 5) == 5 && api::arg::num(a, 3) == -7);
    CHECK(api::arg::flt(a, 2) == 3.5 && api::arg::flt(a, 1, 1.5) == 1.5);
    CHECK(api::arg::str(a, 1) == "x" && api::arg::str(a, 8, "d") == "d" && api::arg::has(a, 4) && !api::arg::has(a, 5));

    SECTION("A2 api::dispatch + Cmd");
    static const api::Cmd T[] = { {"zz_ok", "/zz_ok", [](const std::vector<std::string>&, Phys&) { ++gHits; return true; }},
                                  {"zz_uso", "/zz_uso <n>", [](const std::vector<std::string>& v, Phys&) { return !v.empty(); }} };
    CHECK(api::dispatch(T, 2, "zz_ok", {}, P) && gHits == 1);
    CHECK(!api::dispatch(T, 2, "outro", {}, P));
    const size_t c0 = chatLog.size(); CHECK(api::dispatch(T, 2, "zz_uso", {}, P) && chatLog.size() == c0 + 1);   // uso errado: trata e mostra "Uso:"
    const size_t c1 = chatLog.size(); CHECK(api::dispatch(T, 2, "zz_uso", {"1"}, P) && chatLog.size() == c1);
    SECTION("A3 api::Cfg ida e volta");
    { api::Cfg c("zz_teste"); c.set("nome", "abc"); c.setInt("n", 42); c.set("nome", "xyz"); CHECK(c.save()); }
    { api::Cfg c("zz_teste"); CHECK(c.get("nome") == "xyz" && c.getInt("n") == 42 && c.getInt("falta", 7) == 7 && c.get("falta", "d") == "d"); }
    remove("modulo_zz_teste.cfg");
    SECTION("A3b patchApi.1: Cfg tipado + arg::join");
    { api::Cfg c("zz_t2"); c.set("f", "2.5"); c.set("b", "on"); c.set("n", "nao"); c.setBool("z", true);
      CHECK(c.has("f") && !c.has("x") && c.getFlt("f") == 2.5 && c.getFlt("x", 1.5) == 1.5 && c.getBool("b") && !c.getBool("n", true) && c.getBool("x", true) && c.getBool("z"));
      c.erase("f"); CHECK(!c.has("f") && c.has("b")); }
    CHECK(api::arg::join({"a", "b", "c"}, 1) == "b c" && api::arg::join({"a", "b"}, 0, ",") == "a,b" && api::arg::join({"a"}, 5) == "");
    SECTION("A3c patchApi.2: api::player");
    gHP = 10; gFood = 12; gGm = 0; creative = false; gXpTot = 0; gModHeldSel = 2; inv[2].id = 7; inv[2].n = 1;
    CHECK(api::player::hp() == 10 && api::player::food() == 12 && api::player::gamemode() == 0 && !api::player::isCreative() && api::player::level() == 0);
    CHECK(api::player::heldSlot() == 2 && api::player::heldId() == 7 && &api::player::held() == &inv[2]);
    api::player::heal(50); api::player::feed(-50); CHECK(api::player::hp() == 20 && api::player::food() == 0);
    P.x = 3.7; P.y = 64.0; P.z = -0.2; CHECK(api::player::bx(P) == 3 && api::player::by(P) == 64 && api::player::bz(P) == -1);
    inv[2].id = 0; inv[2].n = 0; gHP = 20; gFood = 20; gGm = 1; creative = true;
    SECTION("A3d patchApi.3: api::world");
    gWorldTime = 24000 * 3 + 6000; CHECK(api::world::day() == 3 && api::world::timeOfDay() == 6000 && api::world::isDay() && !api::world::isNight());
    gWorldTime = 24000 * 3 + 18000; CHECK(api::world::isNight());
    api::world::setTimeOfDay(1000); CHECK(api::world::day() == 3 && api::world::timeOfDay() == 1000 && api::world::time() == 73000);
    api::world::setWeather(2, 5); CHECK(api::world::weather() == 2 && api::world::isRaining() && api::world::isThunder() && gWxLeft == 100);
    api::world::setWeather(9); CHECK(api::world::weather() == 2); api::world::setWeather(-1); CHECK(!api::world::isRaining());
    gWorldTime = 0; gWeather = 0;
    SECTION("A3e patchApi.4: api::net (canais)");
    static int nGot = 0, nSender = -9, nX = 0; static std::string nS;
    api::net::on("zz_c", [](int s, api::net::Msg& m) { ++nGot; nSender = s; nX = m.get<int32_t>(); nS = m.str(); });
    api::net::on("zz_outro", [](int, api::net::Msg&) { nGot += 100; });
    { api::net::Msg m; m.put<int32_t>(-42); m.str("ola mundo"); NBuf b = api::net::pack("zz_c", m); b.r = 2; modNetRecv(b, 3);
      CHECK(nGot == 1 && nSender == 3 && nX == -42 && nS == "ola mundo"); }
    { api::net::Msg m; m.put<int32_t>(7); m.str("x"); api::net::all("zz_c", m); CHECK(nGot == 2 && nSender == netSelf && nX == 7 && !api::net::send("zz_c", m)); }   // sem rede: all so local, send nao faz nada
    { NBuf b = netMk(NP_MODMSG); b.put<uint8_t>(200); b.put<uint8_t>(1); b.r = 2; modNetRecv(b, 1); CHECK(nGot == 2); }   // pacote truncado: ignorado
    { api::net::Msg m; m.put<uint8_t>(1); CHECK(m.get<int32_t>() == 0 && m.str() == ""); }   // leitura alem do fim: zero
    CHECK(api::net::isHost() && !api::net::isOn());
    SECTION("A3f patchApi.5: onJoin + sendTo");
    static int nJoin = -1; api::net::onJoin([](int id) { nJoin = id; });
    modNetJoin(5); CHECK(nJoin == 5);
    { api::net::Msg m; m.put<int32_t>(1); CHECK(!api::net::sendTo(1, "zz_c", m)); }   // sem rede: nao faz nada
    { const bool o = netOn, h = netHost; netOn = true; netHost = true; NetPeer np; memset(&np.a, 0, sizeof np.a); np.id = 7; peers.push_back(np);
      api::net::Msg m; m.put<int32_t>(9); m.str("e"); CHECK(api::net::sendTo(7, "zz_c", m) && !api::net::sendTo(8, "zz_c", m) && peers.back().q.size() == 1);
      NBuf b = peers.back().q.front(); b.r = 2; modNetRecv(b, 0); CHECK(nX == 9 && nS == "e");
      netHost = false; CHECK(!api::net::sendTo(7, "zz_c", m));
      peers.pop_back(); netOn = o; netHost = h; }
    SECTION("A3g patchApi.7: api::blk areas");
    { Chunk* ch = new Chunk(); memset(ch->b, 0, sizeof ch->b); memset(ch->m, 0, sizeof ch->m); W[key(0, 0)] = ch; getCReset();
      CHECK(api::blk::loaded(3, 3) && !api::blk::loaded(40, 40));
      int vis = 0; CHECK(api::blk::each(2, 5, 2, 0, 4, 1, [&](int, int, int) { ++vis; }) == 12 && vis == 12);   // cantos fora de ordem: 3x2x2
      CHECK(api::blk::each(0, 0, 0, 40, 0, 0, [&](int, int, int) {}) == 16);   // x 16..40 esta em chunk nao carregado: pulado
      CHECK(api::blk::each(0, 0, 0, 3, 3, 3, [&](int, int, int) {}, 10) == 10);   // maxN
      CHECK(api::blk::fillLocal(0, 10, 0, 3, 11, 3, STONE) == 32 && api::blk::count(0, 10, 0, 3, 11, 3, STONE) == 32 && getB(2, 11, 2) == STONE);
      CHECK(api::blk::fillLocal(0, 10, 0, 3, 11, 3, STONE) == 0);   // ja estava: nada muda
      CHECK(api::blk::fillLocal(0, 10, 0, 3, 11, 3, AIR, 0, 5) == 5 && api::blk::count(0, 10, 0, 3, 11, 3, STONE) == 27);   // limite de mudancas
      CHECK(api::blk::fill(0, 12, 0, 15, 12, 15, STONE, 0, 100) == 100);   // sem rede: so local, mas respeita o limite
      CHECK(api::blk::count(0, -5, 0, 0, 9999, 0, STONE) >= 1);   // y fora do mundo: ajustado
      W.erase(key(0, 0)); getCReset(); delete ch; }
    SECTION("A3h patchApi.8: api::save");
    { static int sv = 0, ld = -1, rs = 0; sv = 77; if (system("mkdir -p saves/zz_dir")) {}
      api::save::bind("zz", [](api::Cfg& c) { c.setInt("n", sv); c.set("s", "abc"); }, [](api::Cfg& c) { ld = c.getInt("n", -5); }, []() { ++rs; });
      api::save::bind("zz_vazio", [](api::Cfg&) {}, nullptr, nullptr);
      modulesWorldSave("zz_dir"); { api::Cfg c(api::Cfg::FilePath{"saves/zz_dir/modsave_zz.cfg"}); CHECK(c.getInt("n") == 77 && c.get("s") == "abc"); }
      CHECK(access("saves/zz_dir/modsave_zz_vazio.cfg", 0) != 0);   // nada gravado: sem arquivo
      modulesWorldLoad("zz_dir"); CHECK(ld == 77);
      modulesWorldLoad("zz_nao_existe"); CHECK(ld == -5);   // sem arquivo: Cfg vazio, usa o padrao
      modulesWorldReset(); CHECK(rs == 1);
      remove("saves/zz_dir/modsave_zz.cfg"); if (system("rmdir saves/zz_dir")) {} api::save::entries().clear(); }
    SECTION("A4 api::chat e exemplo via execCommand");
    const size_t c2 = chatLog.size(); api::chat::ok("a"); api::chat::err("b"); api::chat::say("c"); CHECK(chatLog.size() == c2 + 3);
    const size_t c3 = chatLog.size(); execCommand("/exemplo", P); CHECK(chatLog.size() == c3 + 1);
    SECTION("A5 gancho onEvent: consumir e repassar");
    static GameModule M; M.name = "ev"; M.onEvent = [](const SDL_Event& e) { ++gHits; return e.type == SDL_KEYDOWN; }; ModuleReg r(M);
    SDL_Event e; memset(&e, 0, sizeof e); e.type = SDL_KEYDOWN; const int h0 = gHits;
    CHECK(modulesEvent(e) && gHits == h0 + 1 + 0);   // o exemplo devolve false e o "ev" consome: ambos chamados, resultado true
    e.type = SDL_MOUSEMOTION; CHECK(!modulesEvent(e));
    SECTION("A6 ganchos de bloco: placeBlock real dispara onBlockPlace (e so quando coloca)");
    static int pl = 0, plx, ply, plz, plid, plmeta; static GameModule B; B.name = "blk"; B.onBlockPlace = [](int x, int y, int z, int id, int meta) { ++pl; plx = x; ply = y; plz = z; plid = id; plmeta = meta; }; ModuleReg rb(B);
    const int AY = 150; for (int cz = -1; cz <= 1; cz++) for (int cx = -1; cx <= 1; cx++) if (!getC(cx, cz)) gen(cx, cz);
    for (int z = -8; z < 24; z++) for (int x = -8; x < 24; x++) { setB(x, AY - 1, z, STONE); for (int y = AY; y < AY + 4; y++) setB(x, y, z, AIR); }
    PlaceCtx c{}; c.hx = 4; c.hy = AY - 1; c.hz = 4; c.face = 3; c.fx = .5; c.fy = 1; c.fz = .5; c.px = 40; c.py = AY; c.pz = 40;
    CHECK(placeBlock(STONE, c) && pl == 1 && plx == 4 && ply == AY && plz == 4 && plid == STONE && plmeta == 0);
    CHECK(!placeBlock(STONE, c) && pl == 1);   // celula ocupada: nao coloca, nao avisa
    SECTION("A7 ganchos de mundo + REGISTER_FN (so os campos usados)");
    static std::string lastLoad, lastSave; static int resets = 0;
    struct W { static GameModule mk() { GameModule m; m.name = "wld"; m.onWorldLoad = [](const std::string& d) { lastLoad = d; }; m.onWorldSave = [](const std::string& d) { lastSave = d; }; m.onWorldReset = [] { ++resets; }; return m; } };
    ModuleReg rw(W::mk());
    modulesWorldLoad("w1"); modulesWorldSave("w2"); modulesWorldReset(); modulesWorldReset();
    CHECK(lastLoad == "w1" && lastSave == "w2" && resets == 2);
    printf("\n%d verificacoes, %d falhas\n", checks, fails); return fails ? 1 : 0;
}
