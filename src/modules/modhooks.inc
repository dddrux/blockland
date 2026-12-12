// ---------- patchMod.3: ganchos de UI / baus / ceu / menus / animacao para mods ----------
// Incluido ANTES de sky_cycle.inc e inventory_ui.inc (os despachantes vivem aqui; modules.inc so copia os ponteiros do GameModule).
// Tudo opcional: sem nenhum modulo registrado o jogo se comporta exatamente como antes. Ver src/modules/README.md (secao "API de UI/ceu/animacao/mobs").
struct MobEnt;   // definido em mobs/mobs.inc (os ganchos de mob so recebem referencia)
enum ModScreen { MSCR_INV, MSCR_CREATIVE, MSCR_TABLE, MSCR_CHEST, MSCR_ENDER, MSCR_FURNACE, MSCR_ANVIL, MSCR_BREW, MSCR_TRASH, MSCR_PAUSE, MSCR_TITLE, MSCR_N };
// Contexto de uma GUI de inventario/bau: ox/oy = canto do painel em pixels de tela; gs = escala inteira; pw/ph = tamanho do painel em UNIDADES (1 unidade = gs px); rows = linhas do bau
struct ModGuiCtx { int scr; float ox, oy; int gs; int pw, ph; int w, h; int rows; };
// Parametros do ceu (zerados a cada quadro; o modulo so altera o que quiser)
struct ModSky { float sunScale = 1.f, moonScale = 1.f, sunAlpha = 1.f, moonAlpha = 1.f, starAlpha = 1.f; bool hideSun = false, hideMoon = false, hideStars = false, hideSunrise = false; int moonPhase = -1; };
// Entrada somente-leitura da animacao do jogador (a saida e ModPlayerPose; angulos em RADIANOS, como no ModelBiped)
struct ModAnimIn { float limb, amp, age, atk, hurt; bool sneak, sit, sleep, fly, bow, eat; int held; };
struct ModPlayerPose { float armRx, armLx, armRy, armLy, armRz, armLz, legRx, legLx, bodyX, bodyY, lean, headX, headYaw, headPy, legPy, legPz; };   // headYaw em GRAUS (como o jogo)
// Menus (pausa/titulo): o modulo move/esconde botoes do jogo (w=0 esconde) e acrescenta botoes proprios (id >= 0, devolvido em menuClick)
struct ModRect { int x, y, w, h; };
struct ModMenuBtn { int x, y, w, h; std::string label; int id; bool enabled = true; };
struct ModMenuLayout { int sw, sh; int n; ModRect* r; std::vector<ModMenuBtn> extra; };   // sw/sh = tamanho da tela em unidades de GUI; r[0..n-1] = botoes nativos na ordem do enum do menu

struct ModUiHooks {
    bool (*slotPos)(int scr, int id, int* x, int* y) = nullptr;            // reposiciona um slot (x,y = canto do item 16x16 em unidades do painel); true = tratou
    bool (*panelSize)(int scr, int* pw, int* ph) = nullptr;                // altera o tamanho do painel (unidades); true = alterou
    void (*guiDraw)(const ModGuiCtx& c, bool post) = nullptr;              // post=false: ANTES do painel padrao; post=true: DEPOIS dos slots/itens (desenhe HUD de bau, titulos, botoes)
    bool (*guiClick)(const ModGuiCtx& c, int ux, int uy, int button) = nullptr;   // clique em coordenadas do painel; true = consome
    void (*skyColors)(float* top, float* hor) = nullptr;                   // cor do zenite/horizonte (rgb 0..1), depois do ciclo/clima
    void (*skyParams)(ModSky& s) = nullptr;                                // tamanho/visibilidade de sol, lua, estrelas
    void (*skyDraw)(float pt, bool post) = nullptr;                        // 3D no referencial do ceu (raio ~100): post=false antes do sol, post=true depois da lua/estrelas
    void (*menuLayout)(int scr, ModMenuLayout& L) = nullptr;
    void (*menuDraw)(int scr, int w, int h, bool post) = nullptr;          // 2D no menu (px de tela); post=false: fundo, post=true: por cima
    bool (*menuClick)(int scr, int id) = nullptr;                          // clique num botao extra (id de ModMenuBtn); true = tratou
    void (*playerPose)(const ModAnimIn& in, ModPlayerPose& p) = nullptr;   // ajusta a pose do jogador (local e remotos) antes de desenhar
    void (*mobPart)(const MobEnt& e, int kind, int idx, float* pos, float* rot, float pt) = nullptr;   // por PARTE do modelo: pos[3]=pivo (px de modelo), rot[3]=graus
    void (*mobXform)(const MobEnt& e, float pt) = nullptr;                 // com a matriz do mob ativa (origem = pes): rdScalef/rdRotatef/rdTranslatef
};
static std::vector<ModUiHooks>& gModUi() { static std::vector<ModUiHooks> v; return v; }
static ModSky gModSky; static float gModSkyPt = 0.f;   // gModSkyPt = pt do quadro (para skyDraw)

static bool modSlotPos(int scr, int id, int* x, int* y) { for (auto& h : gModUi()) if (h.slotPos && h.slotPos(scr, id, x, y)) return true; return false; }
static bool modPanelSize(int scr, int* pw, int* ph) { bool a = false; for (auto& h : gModUi()) if (h.panelSize && h.panelSize(scr, pw, ph)) a = true; return a; }
static void modGuiDraw(const ModGuiCtx& c, bool post) { for (auto& h : gModUi()) if (h.guiDraw) h.guiDraw(c, post); }
static bool modGuiClick(const ModGuiCtx& c, int ux, int uy, int b) { for (auto& h : gModUi()) if (h.guiClick && h.guiClick(c, ux, uy, b)) return true; return false; }
static void modSkyColors(float* top, float* hor) { for (auto& h : gModUi()) if (h.skyColors) h.skyColors(top, hor); }
static void modSkyUpdate() { gModSky = ModSky(); for (auto& h : gModUi()) if (h.skyParams) h.skyParams(gModSky); }
static void modSkyDraw(float pt, bool post) { for (auto& h : gModUi()) if (h.skyDraw) h.skyDraw(pt, post); }
static void modMenuLayout(int scr, ModMenuLayout& L) { for (auto& h : gModUi()) if (h.menuLayout) h.menuLayout(scr, L); }
static void modMenuDraw(int scr, int w, int h2, bool post) { for (auto& h : gModUi()) if (h.menuDraw) h.menuDraw(scr, w, h2, post); }
static bool modMenuClick(int scr, int id) { for (auto& h : gModUi()) if (h.menuClick && h.menuClick(scr, id)) return true; return false; }
static void modPlayerPose(const ModAnimIn& in, ModPlayerPose& p) { for (auto& h : gModUi()) if (h.playerPose) h.playerPose(in, p); }
static void modMobPart(const MobEnt& e, int kind, int idx, float* pos, float* rot, float pt) { for (auto& h : gModUi()) if (h.mobPart) h.mobPart(e, kind, idx, pos, rot, pt); }
static void modMobXform(const MobEnt& e, float pt) { for (auto& h : gModUi()) if (h.mobXform) h.mobXform(e, pt); }
// Tela de inventario/bau atual (para os ganchos acima)
static int modScreenNow();   // definida em inventory_ui.inc (depois dos flags gChest/gFurn/...)
