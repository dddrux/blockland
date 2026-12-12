#!/usr/bin/env bash
# Porta UM mod 1.12.2: converte o JAR para AOT, gera checklist de ganchos e scaffold de modulo.
# Uso: tools/port_mod.sh mods/MeuMod-1.12.2.jar
set -e
cd "$(dirname "$0")/.."
J="${1:?uso: tools/port_mod.sh mods/<modo>.jar}"
[ -f "$J" ] || { echo "nao existe: $J" >&2; exit 1; }
M="$(basename "$J" .jar)"; D="mods/$M"; mkdir -p "$D"

echo "== 1/3: convertendo $J =="
tools/aot_mod.sh "$J"

echo "== 2/3: checklist de ganchos =="
C="$D/aot_cobertura.txt"
{
  echo "# Ganchos que faltam para $M"
  echo
  echo "Gerado por tools/port_mod.sh. Cada linha abaixo e uma chamada que o runtime AOT"
  echo "ainda nao implementa em src/modules/jvm/aot/mcshim*.h."
  echo
  grep -E '^ *[0-9]+ ' "$C" 2>/dev/null | sort -k1,1nr | head -60 || true
  echo
  echo "## Como ligar"
  echo "1) Implemente a chamada em src/modules/jvm/aot/mcshimN.h com N_(\"classe.metodo(sig)\", lambda)."
  echo "2) Chame initMcN() em mcshim.h e adicione o #include."
  echo "3) Se precisar do mundo/jogo, use rt::host() (aot_bridge.inc)."
  echo "4) tools/t.sh syntax && build/build.sh --linux64"
} > "$D/HOOKS.md"

echo "== 3/3: scaffold do modulo =="
if [ ! -f "$D/mod.inc" ]; then
cat > "$D/mod.inc" <<EOF
// Mod gerado por tools/port_mod.sh a partir de $M.jar
// Descomente o include em src/modules/modules_list.inc para ativar.
// Ganhos AOT: $D/aot/  |  checklist: $D/HOOKS.md
namespace mod_${M//[^a-zA-Z0-9]/_} {
    static void onInit() {
        // rt::host().modId = "$M";
        // rt::loadMods(...) ja e chamado pelo aot_bridge; registre aqui seus hooks de jogo.
    }
}
GAME_MODULE_REGISTER(${M//[^a-zA-Z0-9]/_}, "$M", mod_${M//[^a-zA-Z0-9]/_}::onInit, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr);
EOF
fi

echo "PRONTO: $D/ (aot/, HOOKS.md, mod.inc)"
echo "Proximo: abrir $D/HOOKS.md e implementar os ganchos."
