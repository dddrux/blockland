#!/usr/bin/env python3
# Gera assets/resourcepacks/mods-classic.zip = classic.zip + texturas de mods/*.jar.
# Tambem gera src/pack/mod_tabs.inc: aba por mod, aba agregada e armaduras genericas.
import os, re, shutil, zipfile, io, sys
from PIL import Image
root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
rp = os.path.join(root, 'assets', 'resourcepacks')
tmp = '/tmp/opencode/modpack'
shutil.rmtree(tmp, ignore_errors=True)
os.makedirs(tmp, exist_ok=True)
base = os.path.join(rp, 'classic.zip')
if not os.path.exists(base):
    sys.exit('sem classic.zip')
with zipfile.ZipFile(base) as z:
    for n in z.namelist():
        if n.endswith('/'): continue
        d = os.path.join(tmp, n)
        os.makedirs(os.path.dirname(d), exist_ok=True)
        with open(d, 'wb') as f: f.write(z.read(n))
out = {}
mods_info = {}
for j in sorted(os.listdir(os.path.join(root, 'mods'))):
    if not j.endswith('.jar'): continue
    mid = re.sub(r'[^a-z0-9_]', '_', os.path.splitext(j)[0].lower())[:24]
    mods_info[mid] = os.path.splitext(j)[0]
    try:
        z = zipfile.ZipFile(os.path.join(root, 'mods', j))
    except Exception:
        continue
    for n in z.namelist():
        if not n.lower().endswith('.png'): continue
        m = re.search(r'/textures/(blocks?|items?)/([^/]+)\.png$', n, re.I)
        if not m: continue
        folder = 'block' if m.group(1).lower().startswith('block') else 'item'
        name = m.group(2)
        dst = 'assets/minecraft/textures/%s/%s_%s.png' % (folder, mid, name)
        if dst in out: continue
        try:
            im = Image.open(io.BytesIO(z.read(n))).convert('RGBA')
            if im.size != (16, 16): im = im.resize((16, 16), Image.NEAREST)
            b = io.BytesIO(); im.save(b, 'PNG')
            out[dst] = b.getvalue()
        except Exception:
            pass
    z.close()
# Texturas de entidade do vanilla de referencia (o classic.zip traz cavalos 64x64 reduzidos).
ref = os.path.join(root, 'referencia', 'source', 'assets')
if os.path.isdir(ref):
    for d, _, fs in os.walk(ref):
        for f in fs:
            if not f.endswith('.png'): continue
            src = os.path.join(d, f)
            rel = 'assets/' + os.path.relpath(src, ref).replace('\\', '/')
            dst = os.path.join(tmp, rel)
            os.makedirs(os.path.dirname(dst), exist_ok=True)
            with open(src, 'rb') as fi, open(dst, 'wb') as fo: fo.write(fi.read())
for dst, data in out.items():
    p = os.path.join(tmp, dst); os.makedirs(os.path.dirname(p), exist_ok=True)
    with open(p, 'wb') as f: f.write(data)
dest = os.path.join(rp, 'mods-classic.zip')
with zipfile.ZipFile(dest, 'w', zipfile.ZIP_DEFLATED) as z:
    for d, _, fs in os.walk(tmp):
        for f in fs:
            p = os.path.join(d, f)
            z.write(p, os.path.relpath(p, tmp))
cfg = os.path.join(rp, 'pack.cfg')
lines = []
if os.path.exists(cfg):
    lines = [l for l in open(cfg, encoding='utf-8') if not l.strip().startswith('pack=')]
with open(cfg, 'w', encoding='utf-8') as f:
    f.write('pack=mods-classic.zip\n'); f.writelines(lines)

# --- codigo C++ gerado ---
tab = os.path.join(root, 'src', 'pack', 'mod_tabs.inc')
t = ['// GERADO por tools/mod_assets.py. NAO editar a mao.',
     '// Cada mod com texturas ganha uma aba; blocos genericos sao colocaveis.',
     'static void registerModTabs() {',
     '  struct MT { const char* pre; const char* name; };',
     '  static const MT MTAB[] = {']
for mid, name in sorted(mods_info.items()):
    t.append('    {"%s_", "%s"},' % (mid, name.replace('"', '\\"')))
t += ['  };',
      '  { ModDef all; all.name = "Mods 1.12.2";',
      '    for (int i = 0; i < (int)PK.size(); i++) {',
      '      const std::string& f = PK[i].file;',
      '      const size_t sl = f.find(\'/\'); if (sl == std::string::npos) continue;',
      '      bool mod = false;',
      '      for (const MT& mt : MTAB) if (f.compare(sl + 1, strlen(mt.pre), mt.pre) == 0) { mod = true; break; }',
      '      if (!mod) continue;',
      '      if (f.find("helmet") != std::string::npos || f.find("chestplate") != std::string::npos || f.find("leggings") != std::string::npos || f.find("boots") != std::string::npos) PK[i].stack = 1;',
      '      all.ids.push_back(PK0 + i);',
      '    }',
      '    if (!all.ids.empty()) { TABS.push_back({"Mods 1.12.2", all.ids[0], false, false, -1}); MODS.push_back(all); }',
      '  }',
      '  for (const MT& mt : MTAB) {',
      '    ModDef d; d.name = mt.name; int icon = 0;',
      '    for (int i = 0; i < (int)PK.size(); i++) {',
      '      const std::string& f = PK[i].file;',
      '      const size_t sl = f.find(\'/\'); if (sl == std::string::npos) continue;',
      '      if (f.compare(sl + 1, strlen(mt.pre), mt.pre) != 0) continue;',
      '      if (f.compare(0, 6, "block/") == 0) { PK[i].cube = true; PK[i].ft[0] = PK[i].ft[1] = PK[i].ft[2] = PK[i].tile; }',
      '      if (!icon) icon = PK0 + i;',
      '      d.ids.push_back(PK0 + i);',
      '    }',
      '    if (d.ids.empty()) continue;',
      '    TABS.push_back({mt.name, icon, false, false, -1});',
      '    MODS.push_back(d);',
      '  }',
      '  logInfo("ModTabs: %d abas de mods", (int)TABS.size() - 13);',
      '}',
      'static int modArmorSlot(int id) {',
      '  if (!isPk(id)) return -1;',
      '  const std::string& f = PK[id - PK0].file;',
      '  if (f.find("helmet") != std::string::npos) return 0;',
      '  if (f.find("chestplate") != std::string::npos) return 1;',
      '  if (f.find("leggings") != std::string::npos) return 2;',
      '  if (f.find("boots") != std::string::npos) return 3;',
      '  return -1;',
      '}',
      'static int modArmorPts(int id) { const int s = modArmorSlot(id); return s < 0 ? 0 : (s == 1 ? 8 : s == 2 ? 6 : 3); }']
open(tab, 'w', encoding='utf-8').write('\n'.join(t) + '\n')
print('mods-classic.zip: %d texturas; mod_tabs.inc: %d mods' % (len(out), len(mods_info)))
