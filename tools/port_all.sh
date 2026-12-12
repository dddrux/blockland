#!/usr/bin/env bash
# Pipe completo de portabilidade dos mods 1.12.2 (retomavel):
#   converte JARs -> agrega ganchos -> gera stubs -> gera pack/abas -> valida -> compila
# Uso: tools/port_all.sh [android64|android32|linux64|all]
set -e
cd "$(dirname "$0")/.."
T="${1:-all}"
echo "== 1/5: converter JARs =="
tools/batch_mods.sh logs/modconv.log | tail -2
echo "== 2/5: ganchos faltantes =="
tools/mod_hooks.sh
echo "== 3/5: stubs automaticos =="
python3 tools/gen_shim.py
echo "== 4/5: pack mesclado + abas por mod =="
python3 tools/mod_assets.py
echo "== 5/5: validar e compilar ($T) =="
bash tools/t.sh syntax
case "$T" in
  linux64) bash build/linux.sh 64;;
  android64) ANDROID_HOME="${ANDROID_HOME:-$HOME/Android/Sdk}" bash build/android.sh 64;;
  android32) ANDROID_HOME="${ANDROID_HOME:-$HOME/Android/Sdk}" bash build/android.sh 32;;
  all) bash build/linux.sh 64; ANDROID_HOME="${ANDROID_HOME:-$HOME/Android/Sdk}" bash build/android.sh 64; ANDROID_HOME="${ANDROID_HOME:-$HOME/Android/Sdk}" bash build/android.sh 32;;
  *) echo "alvo desconhecido: $T" >&2; exit 1;;
esac
echo "PORT ALL CONCLUIDO"
