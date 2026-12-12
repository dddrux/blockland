#define main game_main
#include "../src/main.cpp"
#undef main
void* SDL_GL_GetProcAddress(const char*) { return nullptr; }
static int swapInterval = -1;
int SDL_GL_SetSwapInterval(int interval) { swapInterval = interval; return 0; }
static int fails = 0, checks = 0;
#define CHECK(c) do { ++checks; if (!(c)) { ++fails; printf("  FALHOU linha %d: %s\n", __LINE__, #c); } } while (0)
int main() {
    gVsyncOn = true; swapInterval = -1;
    gfxVideoSync();
    CHECK(swapInterval == 0); CHECK(!gVsyncOn);

    gSt["v9"] = 2;
    gfxVideoSync();
    CHECK(swapInterval == 1); CHECK(gVsyncOn);

    gSt["v9"] = 1;
    gfxVideoSync();
    CHECK(swapInterval == 0); CHECK(!gVsyncOn);

    printf("%s (%d/%d)\n", fails ? "FALHOU" : "OK", checks - fails, checks);
    return fails != 0;
}
