#!/usr/bin/env python3
"""tools/mob_ai_tasks.py (F4.1) - lista as tarefas de IA (EntityAITasks) de cada mob do 1.12.2: initEntityAI/applyEntityAI -> tasks.addTask / targetTasks.addTask,
subindo a cadeia `extends`. Saida: doc/MOBS_IA_TAREFAS.md (o roteiro do que precisa existir para o comportamento ser identico) e contagem de classes de IA usadas."""
import re, os, sys, collections
root = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')
E = os.path.join(root, 'referencia/source/net/minecraft/entity')
def find(c):
    for d, _, fs in os.walk(E):
        if c + '.java' in fs: return os.path.join(d, c + '.java')
def src(c):
    p = find(c)
    return re.sub(r'//[^\n]*', '', re.sub(r'/\*.*?\*/', '', open(p, errors='replace').read().replace('\r', ''), flags=re.S)) if p else ''
def body(s, name):
    m = re.search(r'(?:protected|public|private)\s+void\s+%s\s*\([^)]*\)\s*\{' % name, s)
    if not m: return ''
    d = 0
    for j in range(m.end() - 1, len(s)):
        if s[j] == '{': d += 1
        elif s[j] == '}':
            d -= 1
            if d == 0: return s[m.end():j]
    return ''
def tasks(c, seen=None):
    out = {'tasks': [], 'targets': []}
    chain = []
    while c:
        s = src(c)
        if not s: break
        chain.append((c, s)); m = re.search(r'class\s+%s\s+extends\s+(\w+)' % c, s); c = m.group(1) if m else None
    for cls, s in chain:   # mais derivada primeiro; cada classe adiciona (super.initEntityAI() chamado explicitamente reaproveita a mae)
        for fn in ('initEntityAI', 'applyEntityAI'):
            b = body(s, fn)
            for kind, key in (('tasks', 'tasks'), ('targetTasks', 'targets')):
                for m in re.finditer(r'this\.%s\.addTask\(\s*(-?\d+)\s*,\s*new\s+([\w\.]+)\(' % kind, b): out[key].append((int(m.group(1)), m.group(2), cls))
            if 'super.%s()' % fn not in b and b.strip(): pass
    return out
MOBS = ['EntityPig', 'EntityChicken', 'EntityCow', 'EntityMooshroom', 'EntitySheep', 'EntityVillager', 'EntityRabbit', 'EntityOcelot', 'EntityWolf', 'EntityHorse', 'EntityDonkey', 'EntityMule', 'EntityLlama', 'EntityParrot', 'EntityBat', 'EntitySquid',
        'EntityZombie', 'EntityHusk', 'EntityZombieVillager', 'EntityPigZombie', 'EntitySkeleton', 'EntityStray', 'EntityWitherSkeleton', 'EntityCreeper', 'EntitySpider', 'EntityCaveSpider', 'EntityEnderman', 'EntityEndermite', 'EntitySilverfish',
        'EntitySlime', 'EntityMagmaCube', 'EntityBlaze', 'EntityGhast', 'EntityWitch', 'EntityVindicator', 'EntityEvoker', 'EntityIllusionIllager', 'EntityVex', 'EntityShulker', 'EntityGuardian', 'EntityElderGuardian',
        'EntityIronGolem', 'EntitySnowman', 'EntityPolarBear', 'EntityWither', 'EntityDragon']
use = collections.Counter(); L = ['# IA dos mobs no 1.12.2 (gerado por tools/mob_ai_tasks.py)', '', 'Fonte: `initEntityAI`/`applyEntityAI` da classe e das superclasses em referencia/source/net/minecraft/entity. Formato: prioridade:Classe. Alguns mobs (Wither, Dragon, Ghast, Blaze, Guardian, Shulker, Vex, Bat, Squid) usam IA própria (ver classe).', '']
for m in MOBS:
    t = tasks(m)
    for p, n, c in t['tasks'] + t['targets']: use[n] += 1
    L.append('- **%s** — comportamento: %s | alvos: %s' % (m[6:], ', '.join('%d:%s' % (p, n[8:] if n.startswith('EntityAI') else n) for p, n, c in sorted(t['tasks'])) or '(IA própria)', ', '.join('%d:%s' % (p, n[8:] if n.startswith('EntityAI') else n) for p, n, c in sorted(t['targets'])) or '-'))
L += ['', '## Classes de IA usadas (%d) e em quantos mobs' % len(use), ''] + ['- `%s`: %d' % (n, k) for n, k in use.most_common()]
open(os.path.join(root, 'doc/MOBS_IA_TAREFAS.md'), 'w').write('\n'.join(L) + '\n')
print(len(MOBS), 'mobs |', len(use), 'classes de IA distintas'); print('\n'.join(L[4:12]))
