#!/usr/bin/env bash
# Passada manual em lotes de 10 mods, ordenada por complexidade (chamadas faltando).
# Uso: tools/lote.sh 1        (lote 1 = 10 mods mais simples)
set -e
cd "$(dirname "$0")/.."
N="${1:-1}"; START=$(( (N - 1) * 10 ))
python3 - "$START" > /tmp/opencode/lote-$N.txt <<'PY'
import glob,re,os,sys
start=int(sys.argv[1]); rows=[]
for p in glob.glob('mods/*/aot_cobertura.txt'):
    t=open(p,encoding='utf-8',errors='ignore').read()
    def g(k):
        m=re.search(k+r'\s+(\d+)',t); return int(m.group(1)) if m else 0
    rows.append((g('jdk_falta')+g('forge'), g('minecraft'), os.path.basename(os.path.dirname(p))))
rows.sort(); print('\n'.join(r[2] for r in rows[start:start+10]))
PY
echo "=== LOTE $N ==="
echo "Mods: $(wc -l < /tmp/opencode/lote-$N.txt)"
mkdir -p "mods/lote_$N"
{
  echo "# Lote $N - passada manual"
  echo
  echo "Ordem por complexidade (menos chamadas faltando primeiro)."
  echo
} > "mods/lote_$N/RELATORIO.md"
while read -r M; do
  [ -z "$M" ] && continue
  J="mods/$M.jar"; [ -f "$J" ] || continue
  echo "--- $M ---"
  tools/port_mod.sh "$J" > /dev/null 2>&1 || true
  echo "## $M" >> "mods/lote_$N/RELATORIO.md"
  echo >> "mods/lote_$N/RELATORIO.md"
  echo '```' >> "mods/lote_$N/RELATORIO.md"
  grep -E '^ *[0-9]+ ' "mods/$M/HOOKS.md" 2>/dev/null >> "mods/lote_$N/RELATORIO.md" || true
  echo '```' >> "mods/lote_$N/RELATORIO.md"
  echo >> "mods/lote_$N/RELATORIO.md"
done < /tmp/opencode/lote-$N.txt
echo "Relatorio: mods/lote_$N/RELATORIO.md"
