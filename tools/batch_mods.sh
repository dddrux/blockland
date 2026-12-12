#!/usr/bin/env bash
# Converte todos os mods da 1.12.2 em AOT C++ (mods/<mod>/aot/) e grava cobertura.
# Retomavel: se a pasta aot/ ja tem .cpp, o mod e pulado. Uso: tools/batch_mods.sh [logs/modconv.log]
cd "$(dirname "$0")/.." || exit 1
LOG="${1:-logs/modconv.log}"; mkdir -p logs; : > "$LOG"
N=0; OK=0; FAIL=0; SKIP=0
for J in mods/*.jar; do
  M="$(basename "$J" .jar)"; D="mods/$M/aot"
  if compgen -G "$D/*.cpp" > /dev/null; then SKIP=$((SKIP+1)); continue; fi
  N=$((N+1))
  printf '[%s] %d: %s ... ' "$(date '+%H:%M:%S')" "$N" "$M" | tee -a "$LOG"
  if tools/aot_mod.sh "$J" >> "$LOG" 2>&1; then OK=$((OK+1)); echo "OK" | tee -a "$LOG"; else FAIL=$((FAIL+1)); echo "FALHOU" | tee -a "$LOG"; fi
done
printf '[%s] FINAL: %d novos, %d ok, %d falhas, %d ja convertidos\n' "$(date '+%H:%M:%S')" "$N" "$OK" "$FAIL" "$SKIP" | tee -a "$LOG"
