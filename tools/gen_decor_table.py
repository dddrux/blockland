#!/usr/bin/env python3
"""tools/gen_decor_table.py (F3.3) - gera src/world/decor_table.inc a partir do codigo da 1.12.2 (referencia/source/net/minecraft/world/biome/*.java).
Le BiomeDecorator.java (padroes), Biome.registerBiomes (id, classe, argumentos do construtor) e AVALIA os construtores
(inclusive super(...) e if/else sobre os argumentos: Type.FLOWER, isEdge, ...), produzindo os `this.decorator.X = V` finais de cada bioma.
Uso: tools/gen_decor_table.py [--check]   (--check so imprime a tabela)"""
import re, os, sys
root = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')
B = os.path.join(root, 'referencia/source/net/minecraft/world/biome')
def rd(n): return re.sub(r'//[^\n]*', '', re.sub(r'/\*.*?\*/', '', open(os.path.join(B, n), errors='replace').read().replace('\r', ''), flags=re.S))
def balanced(s, i, o, c):   # s[i]==o -> indice logo apos o fechamento
    d = 0
    for j in range(i, len(s)):
        if s[j] == o: d += 1
        elif s[j] == c:
            d -= 1
            if d == 0: return j + 1
    raise ValueError('desbalanceado')
def split_top(s):
    out, d, cur = [], 0, ''
    for ch in s:
        if ch in '([{': d += 1
        if ch in ')]}': d -= 1
        if ch == ',' and d == 0: out.append(cur.strip()); cur = ''
        else: cur += ch
    if cur.strip(): out.append(cur.strip())
    return out
# ---- padroes do BiomeDecorator ----
dsrc = rd('BiomeDecorator.java'); FIELDS = []; DEF = {}
for m in re.finditer(r'protected\s+(int|float)\s+(\w+)\s*(?:=\s*([-\w\.]+))?\s*;', dsrc):
    t, n, v = m.groups()
    if n.endswith('PerChunk') or n == 'extraTreeChance': FIELDS.append(n); DEF[n] = float(v.rstrip('Ff')) if v else 0.0
# ---- avaliador de construtores ----
def val(tok, env):
    tok = tok.strip()
    if tok in env: return env[tok]
    if tok in ('true', 'false'): return tok == 'true'
    m = re.fullmatch(r'(?:[\w\.]*\.)?(?:Type\.)?([A-Z][A-Z_0-9]+)', tok)
    if m: return m.group(1)
    m = re.fullmatch(r'-?\d+(\.\d+)?[Ff]?', tok)
    if m: return float(tok.rstrip('Ff')) if ('.' in tok or tok[-1] in 'Ff') else int(tok)
    raise KeyError(tok)
def cond(expr, env):
    py = expr.replace('&&', ' and ').replace('||', ' or ')
    py = re.sub(r'!(?!=)', ' not ', py)
    def sub(m):
        t = m.group(0)
        if t in ('and', 'or', 'not'): return t
        return repr(val(t, env))
    py = re.sub(r'[A-Za-z_][\w\.]*', sub, py)
    return bool(eval(py, {'__builtins__': {}}, {}))
def run_block(s, env, out, cls):
    i = 0
    while i < len(s):
        while i < len(s) and s[i].isspace(): i += 1
        if i >= len(s): break
        if s.startswith('if', i) and re.match(r'if\s*\(', s[i:]):
            p = s.index('(', i); e = balanced(s, p, '(', ')'); c = s[p + 1:e - 1]; i = e
            while s[i].isspace(): i += 1
            if s[i] == '{': e = balanced(s, i, '{', '}'); blk = s[i + 1:e - 1]; i = e
            else: e = s.index(';', i) + 1; blk = s[i:e]; i = e
            j = i
            while j < len(s) and s[j].isspace(): j += 1
            els = None
            if s.startswith('else', j):
                j += 4
                while s[j].isspace(): j += 1
                if s[j] == '{': e = balanced(s, j, '{', '}'); els = s[j + 1:e - 1]; i = e
                elif s.startswith('if', j):   # else if: consome o if seguinte (e seu else) como bloco
                    k = j; p2 = s.index('(', k); e2 = balanced(s, p2, '(', ')'); k = e2
                    while s[k].isspace(): k += 1
                    k = balanced(s, k, '{', '}') if s[k] == '{' else s.index(';', k) + 1
                    kk = k
                    while kk < len(s) and s[kk].isspace(): kk += 1
                    if s.startswith('else', kk):
                        kk += 4
                        while s[kk].isspace(): kk += 1
                        k = balanced(s, kk, '{', '}')
                    els = s[j:k]; i = k
                else: e = s.index(';', j) + 1; els = s[j:e]; i = e
            try: ok = cond(c, env)
            except (KeyError, SyntaxError, NameError):
                if 'decorator.' in blk + (els or ''): raise   # condicao que afeta o decorador e nao sabemos avaliar: falha alto (nao chuta)
                continue   # condicao so de spawn/altura etc.: nao afeta a tabela
            if ok: run_block(blk, env, out, cls)
            elif els is not None: run_block(els, env, out, cls)
            continue
        d, e = 0, i
        while e < len(s):
            if s[e] in '({[': d += 1
            elif s[e] in ')}]': d -= 1
            elif s[e] == ';' and d == 0: break
            e += 1
        st = s[i:e].strip(); i = e + 1
        m = re.fullmatch(r'this\.decorator\.(\w+)\s*=\s*(.+)', st, re.S)
        if m and m.group(1) in FIELDS: out[m.group(1)] = float(val(m.group(2), env)); continue
        m = re.fullmatch(r'this\.(\w+)\s*=\s*([\w\.]+)', st)
        if m:
            try: env['this.' + m.group(1)] = val(m.group(2), env)
            except KeyError: pass
CACHE = {}
def eval_class(cls, args, out):
    if cls not in CACHE:
        if not os.path.exists(os.path.join(B, cls + '.java')): CACHE[cls] = None
        else: CACHE[cls] = rd(cls + '.java')
    src = CACHE[cls]
    if src is None: return
    m = re.search(r'class\s+%s\s+extends\s+(\w+)' % cls, src); sup = m.group(1) if m else None
    m = re.search(r'(?:public|protected|private)\s+%s\s*\(([^)]*)\)\s*\{' % cls, src)
    if not m: return
    names = [p.split()[-1] for p in split_top(m.group(1))]; kinds = [p.split()[-2] if len(p.split()) > 1 else '' for p in split_top(m.group(1))]
    env = {}
    for n, k, a in zip(names, kinds, args):
        if 'BiomeProperties' not in k: env[n] = a
    b0 = m.end() - 1; body = src[b0 + 1:balanced(src, b0, '{', '}') - 1]
    ms = re.match(r'\s*super\s*\(([^;]*)\)\s*;', body)
    if ms and sup:
        sargs = [val(a, env) for a in split_top(ms.group(1)) if 'properties' not in a and 'BiomeProperties' not in a]
        eval_class(sup, sargs, out)
        body = body[ms.end():]
    run_block(body, env, out, cls)
# ---- registro ----
bsrc = rd('Biome.java'); rows = []
for m in re.finditer(r'registerBiome\((\d+),\s*"(\w+)",\s*new\s+(\w+)\(', bsrc):
    p = m.end() - 1; e = balanced(bsrc, p, '(', ')'); args = [a for a in split_top(bsrc[p + 1:e - 1]) if 'BiomeProperties' not in a]
    out = dict(DEF)
    try: eval_class(m.group(3), [val(a, {}) for a in args], out)
    except Exception as ex: raise SystemExit('FALHA em %s (%s): %r' % (m.group(2), m.group(3), ex))
    rows.append((int(m.group(1)), m.group(2), m.group(3), out))
rows.sort()
KIND = {8: 1, 9: 2, 127: 3}   # 1 = BiomeHellDecorator, 2 = BiomeEndDecorator, 3 = BiomeVoidDecorator (decoradores proprios; os numeros abaixo nao valem)
OVR = sorted(f[:-5] for f in os.listdir(B) if f.endswith('.java') and 'public void decorate(' in rd(f) and 'Decorator' not in f and f != 'Biome.java')
hdr = ['// decor_table.inc - GERADO por tools/gen_decor_table.py a partir de referencia/.../world/biome/*.java (1.12.2). NAO EDITAR A MAO.',
       '// Uma linha por bioma registrado (id do Minecraft). Campos = BiomeDecorator.*PerChunk apos os construtores (inclui super e if/else por tipo).',
       '// kind: 0 = BiomeDecorator padrao, 1 = Hell, 2 = End, 3 = Void (decorador proprio: ignorar os numeros).',
       '// Classes com decorate() proprio (features extras alem destes numeros): ' + ', '.join(OVR) + '.',
       '#ifndef BL_DECOR_TABLE_INC', '#define BL_DECOR_TABLE_INC',
       'struct DecorRow { int id; const char* name; int kind; int trees; float extraTree; int flowers, grass, deadBush, waterlily, mushrooms, reeds, cacti, bigMush, sand, gravel, clay; };',
       'static const DecorRow DECOR_TABLE[] = {']
body = []
for id_, name, cls, o in rows:
    g = lambda k: int(o[k])
    body.append('    {%d, "%s", %d, %d, %.2ff, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d},   // %s' % (id_, name, KIND.get(id_, 0), g('treesPerChunk'), o['extraTreeChance'], g('flowersPerChunk'), g('grassPerChunk'), g('deadBushPerChunk'), g('waterlilyPerChunk'), g('mushroomsPerChunk'), g('reedsPerChunk'), g('cactiPerChunk'), g('bigMushroomsPerChunk'), g('sandPatchesPerChunk'), g('gravelPatchesPerChunk'), g('clayPerChunk'), cls))
tail = ['};', 'static const int DECOR_N = (int)(sizeof(DECOR_TABLE) / sizeof(DECOR_TABLE[0]));',
        'static const DecorRow* decorRow(int mcId) { for (int i = 0; i < DECOR_N; i++) if (DECOR_TABLE[i].id == mcId) return &DECOR_TABLE[i]; return nullptr; }', '#endif']
if '--check' in sys.argv: print('\n'.join(body))
else: open(os.path.join(root, 'src/world/decor_table.inc'), 'w').write('\n'.join(hdr + body + tail) + '\n')
print('%d biomas | campos: %s' % (len(rows), ', '.join(FIELDS)), file=sys.stderr)
