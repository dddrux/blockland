#!/usr/bin/env python3
# Gera src/modules/jvm/aot/mcshim_auto.h com stubs para as chamadas faltantes.
# Usa TABELAS de strings + um handler por tipo de retorno (poucos lambdas -> compila com pouca RAM).
# Fluxo: tools/mod_hooks.sh && python3 tools/gen_shim.py
import os, re
root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
src = os.path.join(root, 'mods', 'HOOKS_FALTANDO.txt')
dst = os.path.join(root, 'src', 'modules', 'jvm', 'aot', 'mcshim_auto.h')
groups = {'V': [], 'Z': [], 'I': [], 'J': [], 'D': [], 'O': []}
for line in open(src, encoding='utf-8'):
    m = re.match(r'^\s*\d+\s+(\S+)$', line.rstrip())
    if not m: continue
    s = m.group(1)
    mr = re.search(r'\)([^)]+)$', s)
    r = mr.group(1) if mr else 'V'
    k = r if r in groups else 'O'
    groups[k].append(s)
def esc(s): return s.replace('\\', '\\\\').replace('"', '\\"')
out = ['// GERADO por tools/gen_shim.py a partir de mods/HOOKS_FALTANDO.txt. NAO editar a mao.',
       '// Stubs genericos: o mod nao para por metodo ausente. Substitua por implementacao real em mcshimN.h.',
       'inline void initMcAuto() {']
for k, f in [('V', 'V()'), ('Z', 'vi(0)'), ('I', 'vi(0)'), ('J', 'vj(0)'), ('D', 'vd(0)'), ('O', 'V()')]:
    arr = groups[k]
    if not arr: continue
    out.append('  static const char* S%s[] = {' % k)
    out.append('    ' + ', '.join('"%s"' % esc(s) for s in arr))
    out.append('  };')
    if k == 'V': out.append('  for (auto s : S%s) nop(s);' % k)
    else: out.append('  for (auto s : S%s) N_(s, [](V*) { return %s; });' % (k, f))
out.append('}')
open(dst, 'w', encoding='utf-8').write('\n'.join(out) + '\n')
print('mcshim_auto.h: %d stubs (%d V, %d Z, %d I, %d J, %d D, %d obj)' % (sum(len(v) for v in groups.values()), len(groups['V']), len(groups['Z']), len(groups['I']), len(groups['J']), len(groups['D']), len(groups['O'])))
