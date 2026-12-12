#!/usr/bin/env python3
"""tools/mob_audit.py (F4) - compara a tabela MD do jogo (src/mobs/mobs.inc: vida, velocidade, tamanho) com o 1.12.2 (referencia/.../entity/**).
Le setSize(w,h), MAX_HEALTH e MOVEMENT_SPEED subindo a cadeia `extends` (a classe mais derivada vence; padrao do 1.12.2: vida 20, velocidade 0.7).
Uso: tools/mob_audit.py            -> imprime divergencias e grava doc/MOBS_AUDITORIA.md
     tools/mob_audit.py --json     -> imprime so as divergencias em JSON"""
import re, os, sys, json
root = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')
E = os.path.join(root, 'referencia/source/net/minecraft/entity')
def find(cls):
    for d, _, fs in os.walk(E):
        if cls + '.java' in fs: return os.path.join(d, cls + '.java')
def src(cls):
    p = find(cls)
    return re.sub(r'//[^\n]*', '', re.sub(r'/\*.*?\*/', '', open(p, errors='replace').read().replace('\r', ''), flags=re.S)) if p else ''
def chain(cls):
    out = []
    while cls:
        s = src(cls)
        if not s: break
        out.append((cls, s)); m = re.search(r'class\s+%s\s+extends\s+(\w+)' % cls, s); cls = m.group(1) if m else None
    return out
def num(t):
    try: return float(t.rstrip('DdFf'))
    except ValueError: return None
def ref(cls):
    w = h = hp = sp = None
    for c, s in chain(cls):
        if w is None:
            m = re.search(r'setSize\(\s*([-\d\.]+[Ff]?)\s*,\s*([-\d\.]+[Ff]?)\s*\)', s)
            if m: w, h = num(m.group(1)), num(m.group(2))
        if hp is None:
            m = re.search(r'MAX_HEALTH\)\s*\.setBaseValue\(\s*([-\d\.]+[Dd]?)\s*\)', s)
            if m: hp = num(m.group(1))
        if sp is None:
            m = re.search(r'MOVEMENT_SPEED\)\s*\.setBaseValue\(\s*([-\d\.]+[Dd]?)\s*\)', s)
            if m: sp = num(m.group(1))
    return {'w': w, 'h': h, 'hp': 20.0 if hp is None else hp, 'sp': 0.699999988079071 if sp is None else sp, 'hp_def': hp is None, 'sp_def': sp is None}
# nome do jogo (sem acento, prefixo) -> classe do 1.12.2
MAP = [('porco-zumbi', 'EntityPigZombie'), ('porco', 'EntityPig'), ('galinha', 'EntityChicken'), ('vaca-cogumelo', 'EntityMooshroom'), ('vaca', 'EntityCow'), ('ovelha', 'EntitySheep'),
 ('aldeao', 'EntityVillager'), ('fazendeiro', 'EntityVillager'), ('bibliotecario', 'EntityVillager'), ('clerigo', 'EntityVillager'), ('ferreiro', 'EntityVillager'), ('acougueiro', 'EntityVillager'),
 ('zumbi-aldeao', 'EntityZombieVillager'), ('zumbi', 'EntityZombie'), ('esqueleto-wither', 'EntityWitherSkeleton'), ('esqueleto', 'EntitySkeleton'), ('creeper', 'EntityCreeper'), ('blaze', 'EntityBlaze'),
 ('aranha-da-caverna', 'EntityCaveSpider'), ('aranha', 'EntitySpider'), ('husk', 'EntityHusk'), ('enderman', 'EntityEnderman'), ('slime', 'EntitySlime'), ('coelho', 'EntityRabbit'), ('jaguatirica', 'EntityOcelot'),
 ('gato', 'EntityOcelot'), ('lobo', 'EntityWolf'), ('vagante', 'EntityStray'), ('traca', 'EntitySilverfish'), ('endermite', 'EntityEndermite'), ('cubo-de-magma', 'EntityMagmaCube'), ('lula', 'EntitySquid'),
 ('bruxa', 'EntityWitch'), ('vindicador', 'EntityVindicator'), ('evocador', 'EntityEvoker'), ('ilusionista', 'EntityIllusionIllager'), ('golem-de-ferro', 'EntityIronGolem'), ('papagaio', 'EntityParrot'),
 ('ghast', 'EntityGhast'), ('shulker', 'EntityShulker'), ('golem-de-neve', 'EntitySnowman'), ('guardiao-ancestral', 'EntityElderGuardian'), ('guardiao', 'EntityGuardian'), ('morcego', 'EntityBat'),
 ('urso-polar', 'EntityPolarBear'), ('cavalo-zumbi', 'EntityZombieHorse'), ('cavalo-esqueleto', 'EntitySkeletonHorse'), ('cavalo', 'EntityHorse'), ('burro', 'EntityDonkey'), ('mula', 'EntityMule'),
 ('lhama', 'EntityLlama'), ('vex', 'EntityVex'), ('wither', 'EntityWither')]
t = open(os.path.join(root, 'src/mobs/mobs.inc'), errors='replace').read()
a = t.index('static const MobDef MD[M_N] = {'); b = t.index('};', a)
rows = re.findall(r'\{"([\w-]+)",\s*"[^"]*",\s*"[^"]*",\s*([\d\.]+)f,\s*([\d\.]+)f,\s*(\d+),\s*([\d\.]+)f,', t[a:b])
res = []; unk = []
for i, (nome, w, h, hp, sp) in enumerate(rows):
    cls = next((c for pre, c in MAP if nome == pre or nome.startswith(pre + '-')), None)
    if not cls: unk.append(nome); continue
    r = ref(cls); g = {'w': float(w), 'h': float(h), 'hp': float(hp), 'sp': float(sp)}; d = []
    if r['w'] is not None and (abs(g['w'] - r['w']) > 0.011 or abs(g['h'] - r['h']) > 0.011): d.append('tamanho %sx%s (ref %sx%s)' % (w, h, r['w'], r['h']))
    if abs(g['hp'] - r['hp']) > 0.01: d.append('vida %s (ref %g%s)' % (hp, r['hp'], ' padrao' if r['hp_def'] else ''))
    if abs(g['sp'] - r['sp']) > 0.0006: d.append('velocidade %s (ref %.4g%s)' % (sp, r['sp'], ' padrao' if r['sp_def'] else ''))
    res.append({'i': i, 'nome': nome, 'classe': cls, 'ref': r, 'jogo': g, 'div': d})
EXC = {   # divergencias esperadas (nao sao bug): nome -> motivo
 'slime': 'vida=tamanho^2 e velocidade=0.2+0.1*tamanho no Java (o jogo usa o tamanho 4)', 'cubo-de-magma': 'idem slime (vida=tamanho^2)',
 'lobo': 'selvagem tem 8 de vida; 20 so domado (setTamed)', 'lula': 'sem atributo de velocidade no Java (nada custom)', 'ghast': 'voa por moveHelper proprio, sem atributo de velocidade',
 'shulker': 'imovel, sem atributo de velocidade', 'morcego': 'voa, sem atributo de velocidade', 'vex': 'voa, sem atributo de velocidade',
 'guardiao': 'nada: velocidade do guardiao e do GuardianMoveHelper; mapear no sistema de natacao (F4)', 'guardiao-ancestral': 'idem guardiao; tamanho = 0.85*2.35 = 1.9975',
 'wither': 'voa (FlyHelper); velocidade 0.6 so vale voando (F4)'}
for pre in ('cavalo', 'burro', 'mula', 'lhama'): EXC[pre] = 'vida e velocidade aleatorias por indivíduo no Java (AbstractHorse/Llama)'
for n in ('cavalo-preto', 'cavalo-branco', 'cavalo-cinza', 'lhama-marrom', 'lhama-cinza', 'lhama-branca'): EXC[n] = EXC['cavalo' if n.startswith('cavalo') else 'lhama']
bad = [x for x in res if x['div'] and x['nome'] not in EXC]; exp = [x for x in res if x['div'] and x['nome'] in EXC]
if '--json' in sys.argv: print(json.dumps(bad, ensure_ascii=False)); sys.exit(0)
L = ['# Auditoria de mobs: MD (jogo) x 1.12.2 (gerado por tools/mob_audit.py)', '', '%d entradas, %d comparadas, %d com divergencia REAL, %d divergencias esperadas (abaixo), %d sem mapeamento (%s).' % (len(rows), len(res), len(bad), len(exp), len(unk), ', '.join(unk) or '-'), '',
     'Referencia: setSize / MAX_HEALTH / MOVEMENT_SPEED da classe e superclasses (padrao 1.12.2: vida 20, velocidade 0.7). Variaveis (cavalo/lhama/slime) podem aparecer como divergencia falsa.', '',
     '| # | mob | classe | divergencia |', '|---|---|---|---|'] + ['| %d | %s | %s | %s |' % (x['i'], x['nome'], x['classe'], '; '.join(x['div'])) for x in bad]
L += ['', '## Divergencias esperadas (nao sao bug)', '', '| mob | divergencia | motivo |', '|---|---|---|'] + ['| %s | %s | %s |' % (x['nome'], '; '.join(x['div']), EXC[x['nome']]) for x in exp]
open(os.path.join(root, 'doc/MOBS_AUDITORIA.md'), 'w').write('\n'.join(L) + '\n')
print('\n'.join(L[2:3] + [''] + L[6:]))
