// test_weapon112: dano de armas conforme o MC 1.12.2 (ItemSword/ItemAxe/ItemPickaxe/ItemSpade da pasta referencia/).
#include <unistd.h>
#define main game_main
#include "../src/main.cpp"
#undef main
void* SDL_GL_GetProcAddress(const char*) { return nullptr; }
static int fails = 0, checks = 0;
#define CHECK(c) do { ++checks; if (!(c)) { ++fails; printf("  FALHOU linha %d: %s\n", __LINE__, #c); } } while (0)
int main() {
    // ordem dos materiais: madeira, pedra, ferro, ouro, diamante
    const int S[5] = {3, 4, 5, 3, 6};     // espada = 3 + attackDamage do material
    const int AX[5] = {6, 8, 8, 6, 8};    // machado = ATTACK_DAMAGES[] do 1.12.2
    const int PK[5] = {1, 2, 3, 1, 4};    // picareta = 1 + material
    const int SH[5] = {1, 2, 3, 1, 4};    // pa = 1,5 + material (piso:HP inteiro)
    CHECK(mobWeaponDmg(0) == 1);          // sem arma
    CHECK(mobWeaponDmg(IT_WSWORD) == S[0]);
    for (int m = 1; m < 5; m++) CHECK(mobWeaponDmg(IT_SSWORD + m - 1) == S[m]);
    for (int m = 0; m < 5; m++) {
        CHECK(mobWeaponDmg(IT_WAXE + m) == AX[m]);
        CHECK(mobWeaponDmg(IT_WSHOVEL + m) == SH[m]);
    }
    CHECK(mobWeaponDmg(IT_WPICK) == PK[0]); CHECK(mobWeaponDmg(IT_SPICK) == PK[1]);
    for (int m = 2; m < 5; m++) CHECK(mobWeaponDmg(IT_IPICK + m - 2) == PK[m]);
    printf("test_weapon112: %d verificacoes, %d falhas\n", checks, fails); return fails ? 1 : 0;
}
