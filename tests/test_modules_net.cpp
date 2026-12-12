// patchApiNet.1: api::net (Msg <</>>/ok, handler com captura, onHost/toHost, Var, players, onLeave, limite 1200).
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
    SECTION("N1 Msg");
    api::net::Msg m; m << 5 << 1.5f << "oi" << std::string("tchau");
    int a = 0; float f = 0; std::string s1, s2; m >> a >> f >> s1 >> s2;
    CHECK(a == 5 && f == 1.5f && s1 == "oi" && s2 == "tchau" && m.ok() && m.eof());
    int extra = 0; m >> extra; CHECK(!m.ok());
    api::net::Msg big; big.d.assign(1300, 'x'); CHECK(!api::net::fits(big) && !api::net::send("c", big));
    SECTION("N2 handler com captura / deliver");
    int got = 0; api::net::on("zz_cap", [&got](int sender, api::net::Msg& mm) { got = mm.get<int32_t>() + sender; });
    api::net::Msg r; r.put<int32_t>(40); api::net::deliver("zz_cap", 2, r.d); CHECK(got == 42);
    int nest = 0; api::net::on("zz_nest", [&nest](int, api::net::Msg&) { ++nest; api::net::on("zz_nest2", [](int, api::net::Msg&) {}); });
    api::net::deliver("zz_nest", 0, ""); CHECK(nest == 1);   // handler que registra outro nao quebra o loop
    SECTION("N3 solo: host, toHost, onHost, Var");
    CHECK(api::net::isHost() && api::net::count() == 1 && api::net::players()[0].self);
    int hostGot = 0; api::net::onHost("zz_h", [&hostGot](int, api::net::Msg& mm) { hostGot = mm.get<int32_t>(); });
    api::net::Msg h; h.put<int32_t>(7); CHECK(api::net::toHost("zz_h", h) && hostGot == 7);
    static api::net::Var<int> v("zz_var", 3); int seen = 0; v.onChange = [&seen](const int& x) { seen = x; };
    CHECK(v.get() == 3); v.set(9); CHECK(v.get() == 9 && seen == 9);
    SECTION("N4 onLeave / stats");
    int left = -1; api::net::onLeave([&left](int id) { left = id; }); modNetLeave(5); CHECK(left == 5);
    CHECK(api::net::stats().recv >= 3);
    printf("\n%d verificacoes, %d falhas\n", checks, fails); return fails ? 1 : 0;
}
