#!/usr/bin/env bash
# Agrega os ganchos que o runtime AOT ainda nao tem, a partir dos relatorios de cobertura.
# Uso: tools/mod_hooks.sh [saida]  (padrao: mods/HOOKS_FALTANDO.txt)
cd "$(dirname "$0")/.." || exit 1
OUT="${1:-mods/HOOKS_FALTANDO.txt}"
cat mods/*/aot_cobertura.txt 2>/dev/null \
  | grep -E '^ *[0-9]+ (net/minecraft|net/minecraftforge|java/|javax/)' \
  | sed -E 's/^ *([0-9]+) /\1 /' \
  | awk '{n=$1; $1=""; sub(/^ /,""); print}' \
  | sort | uniq -c | sort -rn > "$OUT"
echo "relatorio: $OUT ($(wc -l < "$OUT") chamadas distintas)" >&2
