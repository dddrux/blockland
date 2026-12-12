#!/usr/bin/env python3
"""tools/deps.py (B2) - grafo de dependencias entre os .inc da unidade unica (main.cpp).
Aproximacao por identificadores: o arquivo F depende de G se usa um nome DEFINIDO em G (funcao/struct/variavel/macro/enum em coluna 0) e nao definido em F.
Saida: doc/BUILD_SPLIT.md (camadas topologicas: camada 0 = nao depende de nenhum outro .inc -> pode virar .cpp/lib independente e testar em ~1 s).
Uso: tools/deps.py [--print]"""
import re, os, sys, glob
root = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')
S = os.path.join(root, 'src')
files = sorted(f for f in glob.glob(S + '/**/*.inc', recursive=True) if '.bak' not in f)
rel = lambda f: os.path.relpath(f, S)
def strip(t):
    t = re.sub(r'/\*.*?\*/', ' ', t, flags=re.S); t = re.sub(r'//[^\n]*', ' ', t); t = re.sub(r'"(\\.|[^"\\\n])*"', '""', t); return t
ID = re.compile(r'[A-Za-z_]\w*')
DEF = [re.compile(p, re.M) for p in (
    r'^(?:static\s+|inline\s+|constexpr\s+|extern\s+|BL_TLS\s+|const\s+|unsigned\s+|template\s*<[^>]*>\s*)*[\w:<>,\*&\s]+?[\s\*&](\w+)\s*\([^;{}]*\)\s*(?:const\s*)?(?:\{|;)',   # funcao
    r'^(?:static\s+|inline\s+|constexpr\s+|extern\s+|BL_TLS\s+|const\s+)+[\w:<>,\*&\s]+?[\s\*&](\w+)\s*(?:=|;|\[|\{)',                                                    # variavel
    r'^(?:struct|class|enum(?:\s+class)?|union)\s+(\w+)', r'^typedef\s+[^;]*?\b(\w+)\s*;', r'^using\s+(\w+)\s*=', r'^\s*#\s*define\s+(\w+)')]
defs, toks, loc, multi = {}, {}, {}, set()
def good(n): return len(n) >= 4 and (any(c.isupper() for c in n) or '_' in n or len(n) >= 8)   # so identificadores 'do projeto' (evita size/data/count)
for f in files:
    raw = open(f, errors='replace').read(); t = strip(raw); loc[f] = raw.count('\n') + 1
    mine = set()
    for rx in DEF:
        for m in rx.finditer(t):
            n = m.group(1)
            if n not in ('if', 'for', 'while', 'switch', 'return', 'sizeof', 'else'): mine.add(n)
    for m in re.finditer(r'^\s*(?:static\s+)?(?:const\s+)?(?:int|float|double|bool|uint\d+_t|char|size_t)\s+(\w+)\s*(?:=|;)', t, re.M): mine.add(m.group(1))
    for n in mine:
        if not good(n): continue
        if n in defs and defs[n] != f: multi.add(n)
        defs.setdefault(n, f)
    toks[f] = (set(ID.findall(t)), mine)
dep = {}
for f in files:
    used, mine = toks[f]
    dep[f] = {defs[n] for n in used - mine if n in defs and n not in multi and defs[n] != f}
# camadas (ciclos viram uma ultima camada "ciclo")
layer, left, L = {}, set(files), 0
while left:
    ready = [f for f in left if all(d in layer for d in dep[f])]
    if not ready: break
    for f in ready: layer[f] = L
    left -= set(ready); L += 1
cyc = sorted(left)
out = ['# Dependências entre os .inc (gerado por tools/deps.py — não editar à mão)', '',
       f'{len(files)} arquivos .inc, {sum(loc.values())} linhas. Aproximação por identificadores (pode errar para nomes comuns).', '']
roots = [f for f in files if layer.get(f) == 0]
out += [f'## Camada 0: não dependem de nenhum outro .inc ({len(roots)} arquivos, {sum(loc[f] for f in roots)} linhas) — candidatos a lib/.cpp independente', '']
out += [f'- `{rel(f)}` ({loc[f]} linhas)' for f in sorted(roots, key=lambda f: -loc[f])]
for k in range(1, 4):
    fs = [f for f in files if layer.get(f) == k]
    if fs: out += ['', f'## Camada {k}: dependem só das camadas anteriores ({len(fs)} arquivos, {sum(loc[f] for f in fs)} linhas)', ''] + [f'- `{rel(f)}` ({loc[f]}; usa {len(dep[f])})' for f in sorted(fs, key=lambda f: -loc[f])[:25]]
rest = [f for f in files if layer.get(f, 99) > 3 and f not in cyc]
out += ['', f'## Camadas 4+ ({len(rest)} arquivos) e ciclos ({len(cyc)} arquivos em ciclo): o núcleo do jogo, acoplado', '']
n_in = {f: sum(1 for g in files if f in dep[g]) for f in files}
out += ['## Mais usados (quem mais depende deles — o "miolo" que trava a quebra)', ''] + [f'- `{rel(f)}`: usado por {n_in[f]} arquivos' for f in sorted(files, key=lambda f: -n_in[f])[:15]]
open(os.path.join(root, 'doc', 'BUILD_SPLIT.md'), 'w').write('\n'.join(out) + '\n')
print(f'{len(files)} .inc | camada0 {len(roots)} ({sum(loc[f] for f in roots)} linhas) | em ciclo {len(cyc)} | doc/BUILD_SPLIT.md')
if '--print' in sys.argv: print('\n'.join(out[:60]))
