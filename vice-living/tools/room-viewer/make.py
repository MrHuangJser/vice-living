#!/usr/bin/env python3
"""make.py [ViceLiving folder] [sizes.txt ...]: the viewer's data out of the scans.

In the game, inside a home: the lab command `homes scan3d` writes scan-PLAN.bin into the ViceLiving folder. This turns every scan there
into rooms/PLAN.js, and the lists of homes and of furniture sizes into rooms/index.js and rooms/pieces.js."""
import base64, glob, json, os, sys

here = os.path.dirname(os.path.abspath(__file__))
out = os.path.join(here, 'rooms')
data = sys.argv[1]
os.makedirs(out, exist_ok=True)

plans = {}
for l in open(os.path.join(data, 'homes.txt'), encoding='utf-8-sig'):
    f = l.rstrip('\n').split('|')
    if l.startswith('#') or len(f) < 17:
        continue
    p = plans.setdefault(f[15], dict(kinds={}, homes=[], m2=f[13], rooms=len(f[16].split(';'))))
    p['kinds'][f[1]] = p['kinds'].get(f[1], 0) + 1
    p['homes'].append(f[2])
index = {}
for plan, p in sorted(plans.items(), key=lambda x: -len(x[1]['homes'])):
    kind = max(p['kinds'], key=p['kinds'].get)
    n = len(p['homes'])
    index[plan] = dict(name=f"{kind}, {p['rooms']} room{'s' * (p['rooms'] != 1)}: {n} home{'s' * (n > 1)} ({p['homes'][0]}{' and more' * (n > 1)})", about=f"{p['m2']} m², {plan}")
have = []
for b in sorted(glob.glob(os.path.join(data, 'scan-*.bin'))):
    plan = os.path.basename(b)[5:-4]
    have.append(plan)
    with open(os.path.join(out, plan + '.js'), 'w', encoding='ascii') as w:
        w.write('ROOM(%s,"%s")\n' % (json.dumps(plan), base64.b64encode(open(b, 'rb').read()).decode()))
index = {k: v for k, v in index.items() if k in have} | {k: dict(name=k, about='') for k in have if k not in index}
open(os.path.join(out, 'index.js'), 'w', encoding='utf-8').write('window.ROOM_PLANS=' + json.dumps(index, ensure_ascii=False, indent=0) + '\n')
seen, lines = set(), []
for s in sys.argv[2:]:
    for l in open(s, encoding='utf-8'):
        m = l.split('|')[0]
        if not l.startswith('#') and m not in seen:
            seen.add(m), lines.append(l.rstrip('\n'))
open(os.path.join(out, 'pieces.js'), 'w', encoding='utf-8').write('window.ROOM_PIECES=' + json.dumps('\n'.join(lines), ensure_ascii=False) + '\n')
print(len(have), 'of', len(plans), 'layouts measured;', len(lines), 'pieces; missing:', ', '.join(p for p in plans if p not in have) or 'none')
