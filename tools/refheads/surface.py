# One face surface averaged from the four young reference heads, said as how far each place of our own young
# woman's face has to move to lie on it. Writes src/world/womansurface.hpp.
#   1. build with an all-nought womansurface.hpp ("python tools/refheads/surface.py zero"), 2. lanyfaces mine.txt dump,
#   3. run.py, 4. surface.py
# The result is derived from share-alike models: see docs/Models-CREDITS.md.
import os, sys, math, pickle
here = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(here)); WORK = os.path.join(ROOT, 'build', 'refheads')
MEN = 'men' in sys.argv
OUT = os.path.join(ROOT, 'src', 'world', 'mansurface.hpp' if MEN else 'womansurface.hpp')
MINE = 'mine_m.txt' if MEN else 'mine.txt'
# men: points picked by eye on 620 px pictures (the same fourteen as fit.py)
MENP = {
 'Man1': ("0,0,0,0.5,0.38,1.9", [(148,282),(245,285),(360,285),(458,280),(305,262),(307,415),(308,440),(258,412),(360,408),(222,502),(395,498),(308,492),(308,540),(308,607)]),
 'Man3Bearded': ("0,0,0,0.49,0.30,2.2", [(165,325),(248,318),(345,312),(428,300),(295,288),(305,395),(308,418),(258,400),(358,393),(242,480),(390,470),(310,462),(313,496),(320,585)]),
 'Man4': ("0,0,0,0.5,0.29,2.2", [(192,287),(268,290),(372,292),(452,292),(325,268),(320,392),(320,418),(263,405),(375,405),(248,490),(400,490),(322,472),(322,508),(325,590)]),
 'Man5': ("0,-90,0,0.5,0.20,3.2", [(198,196),(246,196),(345,190),(392,188),(295,182),(296,285),(297,300),(255,292),(340,290),(222,370),(355,364),(290,345),(292,375),(296,455)]),
}

STEP, HALF, Y0, Y1 = 0.002, 0.064, -0.120, 0.060
NX, NY = int(round(HALF / STEP)) + 1, int(round((Y1 - Y0) / STEP)) + 1

def write(cells):
    with open(OUT, 'w', newline='\n') as f:
        f.write('// Written by tools/refheads/surface.py: how a place (|x|, y) of the young ' + ('man' if MEN else 'woman') + '\'s face moves (metres) to lie on\n'
                '// the averaged surface of the reference heads. DERIVED FROM SHARE-ALIKE MODELS: see docs/Models-CREDITS.md.\n'
                '#pragma once\n\nnamespace lany {\n\n')
        if not MEN:
            f.write('inline constexpr int kSurfaceX = %d, kSurfaceY = %d;\n' % (NX, NY))
            f.write('inline constexpr float kSurfaceStep = %.4ff, kSurfaceLow = %.4ff;\n' % (STEP, Y0))
        f.write('inline constexpr float kManSurface[%d][3] = {\n' % (NX * NY) if MEN else 'inline constexpr float kWomanSurface[%d][3] = {\n' % (NX * NY))
        for i in range(0, len(cells), 6):
            f.write('    ' + ' '.join('{%.5ff,%.5ff,%.5ff},' % c for c in cells[i:i + 6]) + '\n')
        f.write('};\n\n}  // namespace lany\n')

if len(sys.argv) > 1 and sys.argv[1] == 'zero':
    write([(0.0, 0.0, 0.0)] * (NX * NY)); sys.exit()

if MEN:
    os.environ['MINE'] = MINE
    g = {'__file__': os.path.join(here, 'fit.py'), '__name__': 'x', 'sys': sys}
    exec(open(os.path.join(here, 'fit.py'), encoding='utf-8').read(), g)
    g['P'].clear(); g['P'].update(MENP)
    base = g['base']; R = g['fit'](g['mine'](base))
    print('fit residual mm', {n: round(v[3], 1) for n, v in R.items()})
else:
    R, V, parts, T, base = pickle.load(open(os.path.join(WORK, 'fitted.pkl'), 'rb'))
mv, mt = [], []
for l in open(os.path.join(WORK, MINE)):
    a = l.split()
    if a[0] == 'face' and mv: break
    if a[0] == 'v': mv.append(tuple(map(float, a[1:4])))
    elif a[0] == 't': mt.append(tuple(map(int, a[1:4])))

D, GX0, GY0, GX, GY = 0.001, -0.075, -0.140, 151, 221
def depth(P, tri):      # the front-most surface (least z) over a fine grid
    z = [None] * (GX * GY)
    for a, b, c in tri:
        A, B, C = P[a], P[b], P[c]
        if min(A[2], B[2], C[2]) > -0.02: continue
        i0 = max(0, int((min(A[0], B[0], C[0]) - GX0) / D)); i1 = min(GX - 1, int((max(A[0], B[0], C[0]) - GX0) / D) + 1)
        j0 = max(0, int((min(A[1], B[1], C[1]) - GY0) / D)); j1 = min(GY - 1, int((max(A[1], B[1], C[1]) - GY0) / D) + 1)
        if i0 > i1 or j0 > j1: continue
        d = (B[0] - A[0]) * (C[1] - A[1]) - (B[1] - A[1]) * (C[0] - A[0])
        if d == 0: continue
        for j in range(j0, j1 + 1):
            y = GY0 + j * D
            for i in range(i0, i1 + 1):
                x = GX0 + i * D
                u = ((x - A[0]) * (C[1] - A[1]) - (y - A[1]) * (C[0] - A[0])) / d
                v = ((B[0] - A[0]) * (y - A[1]) - (B[1] - A[1]) * (x - A[0])) / d
                if u < -1e-6 or v < -1e-6 or u + v > 1 + 1e-6: continue
                w = A[2] + u * (B[2] - A[2]) + v * (C[2] - A[2]); k = j * GX + i
                if z[k] is None or w < z[k]: z[k] = w
    return z

def sample(z, x, y):
    fx, fy = (x - GX0) / D, (y - GY0) / D
    i, j = int(math.floor(fx)), int(math.floor(fy))
    if i < 0 or j < 0 or i >= GX - 1 or j >= GY - 1: return None
    u, v = fx - i, fy - j
    q = (z[j * GX + i], z[j * GX + i + 1], z[(j + 1) * GX + i], z[(j + 1) * GX + i + 1])
    if any(a is None for a in q): return None
    if max(q) - min(q) > 0.012: return None
    return (q[0] * (1 - u) + q[1] * u) * (1 - v) + (q[2] * (1 - u) + q[3] * u) * v

def solve(M, rhs):
    n = len(rhs)
    A = [row[:] + [r] for row, r in zip(M, rhs)]
    for c in range(n):
        p = max(range(c, n), key=lambda r: abs(A[r][c])); A[c], A[p] = A[p], A[c]
        for r in range(n):
            if r != c and A[r][c]:
                k = A[r][c] / A[c][c]
                for q in range(c, n + 1): A[r][q] -= k * A[c][q]
    return [A[r][n] / A[r][r] for r in range(n)]

def warp(src, dst, soft=1e-5):      # a thin plate through the pairs: where does a place of src go
    n = len(src)
    U = lambda a, b: (lambda r2: r2 * math.log(r2) if r2 > 1e-12 else 0.0)(((a[0] - b[0]) * 20) ** 2 + ((a[1] - b[1]) * 20) ** 2)
    M = [[0.0] * (n + 3) for _ in range(n + 3)]
    for i in range(n):
        for j in range(n): M[i][j] = U(src[i], src[j])
        M[i][i] += soft
        for k, v in enumerate((1.0, src[i][0] * 20, src[i][1] * 20)): M[i][n + k] = M[n + k][i] = v
    W = [solve(M, [dst[i][a] - src[i][a] for i in range(n)] + [0, 0, 0]) for a in range(2)]
    def go(x, y):
        u = [U((x, y), s) for s in src] + [1.0, x * 20, y * 20]
        return (x + sum(a * b for a, b in zip(W[0], u)), y + sum(a * b for a, b in zip(W[1], u)))
    return go

young = tuple(MENP) if MEN else ('Woman2', 'Woman3', 'Woman4', 'Woman5')
pairs = (('outR', 'outL'), ('inR', 'inL'), ('alR', 'alL'), ('moR', 'moL'))
mids = ('root', 'tip', 'base', 'lipU', 'lipL', 'chin')
L = {n: R[n][0] for n in young}
mean = {}
# (which side of ours 'R' is: the sign of its x)
for a, b in pairs:
    x = sum(abs(L[n][a][0]) + abs(L[n][b][0]) for n in young) / 8
    y = sum(L[n][a][1] + L[n][b][1] for n in young) / 8
    sa = 1.0 if L[young[0]][a][0] > 0 else -1.0
    mean[a], mean[b] = (sa * x, y), (-sa * x, y)
for m in mids: mean[m] = (0.0, sum(L[n][m][1] for n in young) / 4)
if MEN: mean['chin'] = (0.0, L['Man1']['chin'][1])      # (the others' chins are under beards)

marks = base      # our young woman's own: indices as in run.py
idx = {'outR': 5, 'inR': 3, 'inL': 2, 'outL': 4, 'root': 8, 'tip': 9, 'base': 10, 'moR': 12, 'moL': 11, 'lipU': 13, 'lipL': 14, 'chin': 15}
ours = {k: (marks[i][0], marks[i][1]) for k, i in idx.items()}
if (ours['outR'][0] > 0) != (mean['outR'][0] > 0):
    for a, b in pairs:
        if a in ours: ours[a], ours[b] = ours[b], ours[a]

# where our marks are to go: the eyes stay (the balls are where they are); nose, mouth and chin take the heads' places
target = {k: (ours[k] if k in ('outR', 'inR', 'inL', 'outL', 'root') else mean[k]) for k in ours}
# (the averaged underside of the nose hangs low and hooked: tip and base are set a little higher)
if not MEN:
    target['tip'] = (target['tip'][0], target['tip'][1] + 0.0030)
    target['base'] = (target['base'][0], target['base'][1] + 0.0018)
anchors = [(s * x, y) for s in (-1, 1) for x, y in ((0.033, 0.033), (0.064, 0.012), (0.066, -0.035), (0.045, 0.055))] + [(0.0, 0.060)]
jaw = [(s * 0.050, -0.078) for s in (-1, 1)]

zmine = depth(mv, mt)
zref = {}
for n in young:
    W, Tr = R[n][1], R[n][2]
    zref[n] = depth(W, [tuple(Tr[i:i + 3]) for i in range(0, len(Tr), 3)])

# how broad the lower face is, theirs against ours: how far out the front reaches forward of a plane
def breadth(z, y, plane):
    x = 0.0
    while x < 0.07:
        a, b = sample(z, x + 0.001, y), sample(z, -x - 0.001, y)
        if a is None or b is None or (a + b) / 2 > plane: break
        x += 0.001
    return x
ratio = []
for y in (-0.070, -0.080, -0.090):
    om = breadth(zmine, y, -0.045)
    th = sorted(breadth(zref[n], y, -0.045) for n in (('Man1',) * 4 if MEN else young))
    if om > 0.01 and th[1] > 0.01: ratio.append((th[1] + th[2]) / 2 / om)
narrow = max(0.86, min(1.08 if MEN else 1.0, sum(ratio) / len(ratio))) if ratio else 1.0
print('lower face, theirs / ours: %.3f' % narrow)

names = [k for k in ours]
src = [ours[k] for k in names] + anchors + jaw
move = warp(src, [target[k] for k in names] + anchors + [(p[0] * narrow, p[1]) for p in jaw])
to = {}
for n in young:
    shared = [k for k in mean if k in L[n]]
    fixed = [(p, p) for p in anchors]
    to[n] = warp([target.get(k, mean[k]) for k in shared] + [p for p, _ in fixed], [(L[n][k][0], L[n][k][1]) for k in shared] + [p for _, p in fixed])

def step(a, b, t):
    t = max(0.0, min(1.0, (t - a) / (b - a)))
    return t * t * (3 - 2 * t)

cells = []
for j in range(NY):
    y = Y0 + j * STEP
    for i in range(NX):
        x = i * STEP
        e = math.hypot((x - 0.0315) / 0.0170, (y - 0.0095) / 0.0105)
        w = step(0.8, 2.4, e) * step(0.064, 0.034, x) * step(0.052, 0.030, y) * step(-0.108, -0.096, y)
        if w <= 0: cells.append((0.0, 0.0, 0.0, 0.0, 0.0)); continue
        dx, dy, dz = 0.0, 0.0, []
        for s in (1, -1):
            tx, ty = move(s * x, y)
            dx += s * (tx - s * x) / 2; dy += (ty - y) / 2
            om = sample(zmine, s * x, y)
            if om is None: continue
            for n in young:
                rx, ry = to[n](tx, ty)
                zr = sample(zref[n], rx, ry)
                if zr is not None and abs(zr - om) < 0.016: dz.append(zr - om)
        if len(dz) >= 3:
            dz.sort(); k = len(dz) // 4; keep = dz[k:len(dz) - k]
            if MEN and y < -0.044: keep = dz[len(dz) // 2:]      # (a beard only adds: the hinder half is nearer the skin)
            z, got = sum(keep) / len(keep), 1.0
        else: z, got = 0.0, 0.0
        if z > 0.0004: z += (0.0004 - z) * step(3.2, 1.5, e)      # (about the eyes it may come forward, never back into the balls)
        cells.append((dx * w, dy * w, z * w, got, w))

# gaps are filled from what is about them, and the whole evened a little
def at(c, i, j): return c[min(NY - 1, max(0, j)) * NX + abs(i) if abs(i) < NX else min(NY - 1, max(0, j)) * NX + NX - 1]
for it in range(12):
    new = []
    for j in range(NY):
        for i in range(NX):
            c = cells[j * NX + i]
            if c[3] or not c[4]: new.append(c); continue
            near = [q for q in (at(cells, i - 1, j), at(cells, i + 1, j), at(cells, i, j - 1), at(cells, i, j + 1)) if q[3]]
            new.append((c[0], c[1], sum(q[2] for q in near) / len(near), 1.0, c[4]) if near else c)
    cells = new
for it in range(40):
    new = []
    for j in range(NY):
        for i in range(NX):
            c = cells[j * NX + i]
            x, y = i * STEP, Y0 + j * STEP
            # nose and mouth are left sharp; cheeks, brow and jaw are evened much more
            if it >= 2 and x < 0.028 and -0.092 < y < 0.014: new.append(c); continue
            z = 0.4 * c[2] + 0.15 * sum(q[2] for q in (at(cells, i - 1, j), at(cells, i + 1, j), at(cells, i, j - 1), at(cells, i, j + 1)))
            new.append((c[0], c[1], z, c[3], c[4]))
    cells = new
out = [(c[0] if k % NX else 0.0, c[1], max(-0.012, min(0.012, c[2]))) for k, c in enumerate(cells)]
write(out)
print('largest move mm: across %.1f, up %.1f, out %.1f' % tuple(1000 * max(abs(c[a]) for c in out) for a in range(3)))
