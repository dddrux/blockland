// ---------- lista de modulos ativos ----------
// UNICO arquivo que cada pessoa edita para ligar o proprio modulo: 1 linha por modulo.
// Para juntar os dois projetos: copie a pasta do modulo do seu amigo para src/modules/ e adicione a linha dele aqui.
// A ordem so importa se um modulo depender de outro (os ganchos rodam na ordem desta lista).
//
// #include "modules/exemplo/exemplo.inc"      // modulo de exemplo (/exemplo): copie a pasta como molde
#include "monitor/monitor.inc"   // Monitor Touch (navegador no bloco, sincronizado no PvP)
#include "jvm/aot_bridge.inc"   // patchJVM.5: pseudo Forge (AOT) ligado ao mundo
// P159 (BUILD.1): mods ausentes nao quebram o build; liga sozinho quando mods/jade/jade.inc existir
#if defined(__has_include)
#if __has_include("../../mods/jade/jade.inc")
#include "../../mods/jade/jade.inc"   // Jade (Hwyla): agora um MOD em mods/jade/ (fora do nucleo)
#endif
#endif
#include "treechop/treechop.inc"   // TreeChop: derruba a arvore inteira
#include "trashcans/trashcans.inc"   // Trash Cans (lixeiras)
// P159 (BUILD.1): mods ausentes nao quebram o build; liga sozinho quando mods/itemphysic/itemphysic.inc existir
#if defined(__has_include)
#if __has_include("../../mods/itemphysic/itemphysic.inc")
#include "../../mods/itemphysic/itemphysic.inc"   // ItemPhysic: agora um MOD em mods/itemphysic/ (fora do nucleo)
#endif
#endif
