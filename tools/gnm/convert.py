"""Makes src/world/gnmhead.bin, the game's one head, from Google's GNM Head (Apache 2.0, docs/Models-CREDITS.md).

    python tools/gnm/convert.py old.txt

old.txt: the hand-built head this one replaced, written by `lanyfaces old.txt old` (tools/gnm/old.txt is kept): its expressions are
carried over from it, and the hair and hats made for it are refitted by how far the two skulls differ.
The game's frame: metres about the middle of the head, x east, y up, looking along -z (the head's own left is -x).
"""
import array
import math
import operator
import os
import random
import struct
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
sys.path.insert(0, HERE)
import npz

MODEL = os.path.join(ROOT, 'docs/Models/GNM/gnm_head.npz')
SAMPLER = os.path.join(ROOT, 'docs/Models/GNM/sampler/identity_decoder_model.npz')
OUT = os.path.join(ROOT, 'src/world/gnmhead.bin')
N_LIKENESS = 12
NECK_EDITS = False      # off: the neck exactly as GNM made it (no drawing in, filling, smoothing, neck shapes)
N_IDENTITY, N_EXPRESSION, N_MARK = 52 + N_LIKENESS, 33, 22
EYE_Y, EYE_Z = 0.0095, -0.0652

_, tpl = npz.load(MODEL, 'template_vertex_positions')
shape_b, basis = npz.load(MODEL, 'vertex_identity_basis')
_, joint = npz.load(MODEL, 'template_joint_positions')
_, jbasis = npz.load(MODEL, 'joint_identity_basis')
_, tris = npz.load(MODEL, 'triangles')
_, gnames = npz.load(MODEL, 'vertex_group_names')
_, groups = npz.load(MODEL, 'vertex_groups')
_, mirror = npz.load(MODEL, 'mirror_indices')
NV, NB = len(tpl) // 3, shape_b[0]


def group(name):
    k = gnames.index(name)
    return groups[k * NV:(k + 1) * NV]


def smooth(a, b, x):
    t = min(1.0, max(0.0, (x - a) / (b - a)))
    return t * t * (3.0 - 2.0 * t)


# ---- who: the sampler's numbers for a sex, and the head they give ----
def identity(sex, origin=2):
    """the middle one of its group (no scatter): sex 0 female, 1 male; origin 2 White"""
    v = [0.0] * 64 + [float(sex == 0), float(sex == 1)] + [float(origin == k) for k in range(4)]
    _, acts = npz.load(SAMPLER, 'activations')
    for i, act in enumerate(acts):
        (rows, cols), kernel = npz.load(SAMPLER, f'kernel_{i}')
        _, bias = npz.load(SAMPLER, f'bias_{i}')
        v = [bias[c] + sum(v[r] * kernel[r * cols + c] for r in range(rows)) for c in range(cols)]
        if act == 'relu':
            v = [x if x > 0.0 else 0.0 for x in v]
    return v


def head(co):
    """every corner of GNM for these numbers, in the game's frame, its eyes where the game's are"""
    v, j = list(tpl), list(joint)
    for k, c in enumerate(co):
        row = basis[k * NV * 3:(k + 1) * NV * 3]
        v = [a + c * b for a, b in zip(v, row)]
        j = [a + c * b for a, b in zip(j, jbasis[k * 12:(k + 1) * 12])]
    ey, ez = (j[7] + j[10]) / 2, (j[8] + j[11]) / 2
    eyes = [(-j[6], EYE_Y, -(j[8] - ez) + EYE_Z), (-j[9], EYE_Y, -(j[11] - ez) + EYE_Z)]
    eyes.sort()
    return [(-v[3 * i], v[3 * i + 1] - ey + EYE_Y, -(v[3 * i + 2] - ez) + EYE_Z) for i in range(NV)], eyes


man_co, woman_co = identity(1), identity(0)
full, eyes_man = head(man_co)          # the young man: what every other is measured from
full_w, eyes_woman = head(woman_co)

# ---- which corners the game takes: the skin and what is in the mouth; the balls of the eyes are its own ----
g_skin, g_sock, g_teeth, g_tongue, g_gums = (group(n) for n in ('skin', 'mouth_sock', 'teeth', 'tongue', 'gums'))
g_leye, g_reye = group('left_eye'), group('right_eye')
g_ears, g_socket, g_ulip, g_llip = (group(n) for n in ('ears', 'eye_sockets', 'upper_lip', 'lower_lip'))
g_ext, g_lteeth = group('skin_exterior'), group('lower_teeth_and_gums')
take = [(g_skin[i] > 0.5 or g_sock[i] > 0.5 or g_teeth[i] > 0.5 or g_tongue[i] > 0.5 or g_gums[i] > 0.5) and g_leye[i] <= 0.5 and g_reye[i] <= 0.5 for i in range(NV)]
kept_tris = []
for t in range(0, len(tris), 3):
    a, b, c = tris[t:t + 3]
    if take[a] and take[b] and take[c] and min(full[a][1], full[b][1], full[c][1]) > (-0.160 if (full[a][2] + full[b][2] + full[c][2]) / 3 > 0.035 else -0.176):      # (cut above the lip the template turns in at its foot)
        kept_tris.append((a, b, c))
of = sorted({i for t in kept_tris for i in t})
new = {i: k for k, i in enumerate(of)}
n = len(of)
T = [(new[a], new[b], new[c]) for a, b, c in kept_tris]
base = [full[i] for i in of]
ring = [set() for _ in range(n)]
for a, b, c in T:
    ring[a] |= {b, c}
    ring[b] |= {a, c}
    ring[c] |= {a, b}
twin = [new.get(mirror[i], new[i]) for i in of]

skin = [g_skin[i] > 0.5 for i in of]
outer = [g_ext[i] > 0.5 for i in of]
ear = [g_ears[i] > 0.5 for i in of]
teeth = [g_teeth[i] > 0.5 for i in of]
within = [(g_sock[i] > 0.5 or g_tongue[i] > 0.5 or g_gums[i] > 0.5) and not teeth[new[i]] for i in of]
socket = [g_socket[i] > 0.5 for i in of]
ulip = [g_ulip[i] > 0.5 for i in of]
llip = [g_llip[i] > 0.5 for i in of]
lower_mouth = [g_lteeth[i] > 0.5 or g_tongue[i] > 0.5 for i in of]
hard = [g_tongue[i] > 0.5 or g_gums[i] > 0.5 for i in of]
_names = ('BlinkL BlinkR SquintL SquintR WidenL WidenR LidsDown BrowUpL BrowUpR BrowDownL BrowDownR BrowInner BrowKnit NoseWrinkle SmileL SmileR FrownL FrownR '
          'CornerOutL CornerOutR Open Close UpperUp LowerDown Press Pucker CheekUpL CheekUpR Puff Suck JawOpen JawLeft JawRight').split()
assert len(_names) == N_EXPRESSION
JAWS = [_names.index(x) for x in ('Open', 'JawOpen', 'JawLeft', 'JawRight')]

# the edge of each lid: the outer skin where it meets the socket behind
margin = [k for k in range(n) if not socket[k] and any(socket[q] for q in ring[k]) and abs(base[k][1] - EYE_Y) < 0.020]
assert len(margin) > 20, len(margin)


def side_of(k):
    return 0 if base[k][0] < 0 else 1


ends = []
for s in range(2):
    m = [k for k in margin if side_of(k) == s]
    inner = min(m, key=lambda k: abs(base[k][0]))
    outer_ = max(m, key=lambda k: abs(base[k][0]))
    ends.append((inner, outer_))


# GNM's openings are short for a human eye: the corners are drawn out, the inner one most
for s in range(2):
    way = -1.0 if s == 0 else 1.0
    for corner_, by in ((ends[s][0], -0.0020), (ends[s][1], 0.0008)):
        q = base[corner_]
        for k in range(n):
            w = math.exp(-(math.dist(base[k], q) / 0.0065) ** 2) if skin[k] else 0.0
            if w > 0.01 and base[k][0] * way > 0:
                base[k] = (base[k][0] + way * by * w, base[k][1], base[k][2])
nrm = None


# GNM's head ends in shoulders; the game's body has its own: below the chin the neck is drawn in to what that body was made about
def between(y, table):
    if y >= table[0][0]:
        return table[0][1]
    for (a, va), (b, vb) in zip(table, table[1:]):
        if y >= b:
            return va + (vb - va) * (a - y) / (a - b)
    return table[-1][1]


neck_fit = []
for k in range(n):
    x, y, z = base[k]
    sx = between(y, ((-0.110, 1.0), (-0.125, 0.91), (-0.140, 0.68), (-0.155, 0.55)))
    sz = between(y, ((-0.110, 1.0), (-0.125, 0.87), (-0.140, 0.80), (-0.155, 0.77))) if z > 0.02 else 1.0
    neck_fit.append((sx, sz))
    if not NECK_EDITS:
        neck_fit[k] = (1.0, 1.0)
        continue
    base[k] = (x * sx, y, 0.02 + (z - 0.02) * sz if z > 0.02 else z)
    # the neck is filled out about its own middle, evenly from under the ears to its foot; the chin and jaw stay as they are
    fill = smooth(-0.078, -0.108, y) * smooth(-0.185, -0.160, y) * smooth(-0.066, -0.040, z)
    fore = 1.0 + 0.07 * fill * smooth(0.025, -0.005, z)
    neck_fit[k] = (sx * (1.0 + 0.13 * fill), sz * fore)
    base[k] = (base[k][0] * (1.0 + 0.13 * fill), y, 0.02 + (base[k][2] - 0.02) * fore)


def above(k, p=None):
    """is a corner of an eye's parts above the line between its two ends"""
    inner, out = ends[side_of(k)]
    a, b = base[inner], base[out]
    p = p or base[k]
    t = (abs(p[0]) - abs(a[0])) / (abs(b[0]) - abs(a[0]))
    return p[1] > a[1] + (b[1] - a[1]) * min(1.0, max(0.0, t))


# ---- named places (the game's Landmark order; L is its own left, -x) ----
def nearest(x, y, z=None, among=None):
    best, d = 0, 1e9
    for k in (among if among is not None else range(n)):
        if among is None and not (skin[k] and outer[k]):
            continue
        p = base[k]
        q = (p[0] - x) ** 2 + (p[1] - y) ** 2 + (0.0 if z is None else (p[2] - z) ** 2)
        if z is None:
            q += max(0.0, p[2] + 0.04) ** 2          # the front of the head
        if q < d:
            best, d = k, q
    return best


mid = [k for k in range(n) if abs(base[k][0]) < 0.0006 and skin[k] and outer[k] and base[k][2] < -0.05]
tip = min((k for k in mid if -0.045 < base[k][1] < -0.005), key=lambda k: base[k][2])
ulips = [k for k in range(n) if ulip[k]]
llips = [k for k in range(n) if llip[k]]
chin_y = -0.1070
EYES = n      # the middles of the two eyes are corners of their own, at the end
mark = [EYES, EYES + 1,
        ends[0][0], ends[1][0], ends[0][1], ends[1][1],
        nearest(-0.031, 0.030), nearest(0.031, 0.030),
        min(mid, key=lambda k: abs(base[k][1] - 0.012)), tip, min(mid, key=lambda k: abs(base[k][1] - (base[tip][1] - 0.017))),
        min(ulips + llips, key=lambda k: base[k][0]), max(ulips + llips, key=lambda k: base[k][0]),
        max((k for k in ulips if abs(base[k][0]) < 0.001 and base[k][2] < -0.095), key=lambda k: base[k][1]),
        min((k for k in llips if abs(base[k][0]) < 0.001 and base[k][2] < -0.095), key=lambda k: base[k][1]),
        min(mid, key=lambda k: abs(base[k][1] - chin_y)),
        max((k for k in range(n) if skin[k] and outer[k] and -0.084 < base[k][1] < -0.076 and -0.035 < base[k][2] < -0.005 and base[k][0] < 0), key=lambda k: -base[k][0]),
        max((k for k in range(n) if skin[k] and outer[k] and -0.084 < base[k][1] < -0.076 and -0.035 < base[k][2] < -0.005 and base[k][0] > 0), key=lambda k: base[k][0]),
        max((k for k in range(n) if skin[k] and outer[k] and -0.020 < base[k][1] < -0.008 and -0.075 < base[k][2] < -0.045 and base[k][0] < 0), key=lambda k: -base[k][0]),
        max((k for k in range(n) if skin[k] and outer[k] and -0.020 < base[k][1] < -0.008 and -0.075 < base[k][2] < -0.045 and base[k][0] > 0), key=lambda k: base[k][0]),
        min((k for k in range(n) if ear[k]), key=lambda k: base[k][0]), max((k for k in range(n) if ear[k]), key=lambda k: base[k][0])]
assert len(mark) == N_MARK


def normals(p):
    out = [[0.0, 0.0, 0.0] for _ in range(n)]
    for a, b, c in T:
        u = [p[b][i] - p[a][i] for i in range(3)]
        v = [p[c][i] - p[a][i] for i in range(3)]
        x = (u[1] * v[2] - u[2] * v[1], u[2] * v[0] - u[0] * v[2], u[0] * v[1] - u[1] * v[0])
        for k in (a, b, c):
            for i in range(3):
                out[k][i] += x[i]
    for q in out:
        l = math.sqrt(q[0] ** 2 + q[1] ** 2 + q[2] ** 2) or 1.0
        q[0] /= l
        q[1] /= l
        q[2] /= l
    return out


nrm = normals(base)
# the lips rest against each other, not through: their meeting faces stand a little apart
for k in range(n):
    if (ulip[k] or llip[k]) and abs(base[k][0]) < 0.028:
        facing = -nrm[k][1] if ulip[k] else nrm[k][1]
        by = 0.00035 * smooth(0.45, 0.85, facing) * smooth(0.028, 0.020, abs(base[k][0]))
        base[k] = (base[k][0], base[k][1] + (by if ulip[k] else -by), base[k][2])
nrm = normals(base)


def bump(k, x, y, rx, ry):
    p = base[k]
    a, b = (abs(p[0]) - x) / rx, (p[1] - y) / ry
    return math.exp(-a * a - b * b) * smooth(-0.020, -0.050, p[2]) if skin[k] else 0.0


# ---- shapes: our own where GNM has nothing to say ----
def along_normal(f):
    return [tuple(nrm[k][i] * f(k) for i in range(3)) for k in range(n)]


def child_delta():
    """shorter below the eyes, a small nose and chin, a rounder and relatively bigger skull, full cheeks, all of it smaller"""
    out = []
    for k, (x, y, z) in enumerate(base):
        low = smooth(0.012, -0.020, y)
        y2 = EYE_Y + (y - EYE_Y) * (1.0 - 0.21 * low)
        front = smooth(-0.040, -0.085, z) * low
        z2 = z + (-0.055 - z) * 0.19 * front
        x2 = x * (1.0 - 0.055 * smooth(-0.030, -0.075, y)) * (1.0 + 0.03 * smooth(0.010, 0.060, y))
        cheek = 0.0022 * bump(k, 0.036, -0.034, 0.020, 0.020)
        kk = 0.915
        out.append((x2 * kk + nrm[k][0] * cheek - x, EYE_Y + (y2 - EYE_Y) * kk - y + nrm[k][1] * cheek, -0.02 + (z2 + 0.02) * kk - z + nrm[k][2] * cheek))
    return out


def old_delta(she):
    """what the years let down: bags under the eyes, hollow cheeks, jowls, thin lips, a longer nose and ears"""
    out = []
    mouth_y = (base[mark[13]][1] + base[mark[14]][1]) / 2
    for k, (x, y, z) in enumerate(base):
        d = [nrm[k][i] * (-0.0022 * bump(k, 0.040, -0.045, 0.018, 0.022) - 0.0008 * bump(k, 0.050, 0.035, 0.012, 0.016)
                          + 0.0011 * bump(k, 0.031, -0.0035, 0.012, 0.0040) - 0.0009 * bump(k, 0.031, -0.0090, 0.013, 0.0030)
                          + (0.0018 if she else 0.0026) * bump(k, 0.036, -0.088, 0.013, 0.012) - 0.0006 * bump(k, 0.031, 0.0185, 0.016, 0.004)) for i in range(3)]
        d[1] -= 0.0030 * bump(k, 0.038, -0.082, 0.016, 0.016) + 0.0014 * bump(k, 0.033, 0.0170, 0.018, 0.006) + 0.0012 * bump(k, 0.022, -0.064, 0.010, 0.010)
        if ulip[k] or llip[k]:
            d[1] += (mouth_y - y) * 0.20
            d[2] += 0.0012
        nose = bump(k, 0.0, base[tip][1], 0.016, 0.012) if z < -0.095 else 0.0
        d[1] -= 0.0022 * nose
        if ear[k]:
            d[1] -= 0.006 * smooth(-0.015, -0.050, y)
        if NECK_EDITS and skin[k] and y < -0.118:          # the neck grows lean and corded
            d = [d[i] - nrm[k][i] * 0.0006 * smooth(-0.118, -0.140, y) for i in range(3)]
        out.append(tuple(d))
    return out


# ---- shapes: the named measures, out of GNM's own spread of heads ----
def patch(x, y, z=None, r=0.006):
    c = base[nearest(x, y, z)]
    return [k for k in range(n) if skin[k] and outer[k] and math.dist(base[k], c) < r] or [nearest(x, y, z)]


def both(x, y, z=None, r=0.006):
    return patch(-x, y, z, r), patch(x, y, z, r)


def at(k):
    return [k]


def width(x, y, z=None, r=0.006, w=1.0):
    l, rr = both(x, y, z, r)
    return [(rr, 0, w), (l, 0, -w)]


def move(x, y, axis, z=None, r=0.006, w=1.0, sym=True):
    if sym and x != 0.0:
        l, rr = both(x, y, z, r)
        return [(l, axis, w / 2), (rr, axis, w / 2)]
    return [(patch(x, y, z, r), axis, w)]


def diff(a, b):
    return a + [(s, ax, -w) for s, ax, w in b]


def M(i, axis, w=1.0):
    return [(at(mark[i]), axis, w)]


def pair(i, axis, w=1.0):      # both of a left and right place
    return [(at(mark[i]), axis, w / 2), (at(mark[i + 1]), axis, w / 2)]


ty = base[tip][1]
uy, ly = base[mark[13]][1], base[mark[14]][1]
lid = [[k for k in margin if abs(abs(base[k][0]) - 0.031) < 0.004 and above(k) == up] for up in (True, False)]
MEASURES = [      # (in the order of IdentityTarget from IHeadWide, what it moves, how far at 1 in metres)
    ('head wide', width(0.075, 0.035, -0.005), 0.009),
    ('head high', diff(move(0.0, 0.112, 1, -0.01, 0.012), pair(0, 1)), 0.008),
    ('head deep', diff(move(0.0, 0.030, 2, 0.125, 0.012), move(0.0, 0.040, 2)), 0.009),
    ('forehead high', diff(move(0.0, 0.080, 1), move(0.0, 0.035, 1)), 0.007),
    ('forehead wide', width(0.050, 0.055), 0.007),
    ('temples', width(0.062, 0.022), 0.006),
    ('face long', diff(M(8, 1), M(15, 1)), 0.008),
    ('midface long', diff(M(8, 1), M(10, 1)), 0.005),
    ('cheekbone wide', [(at(mark[19]), 0, 1.0), (at(mark[18]), 0, -1.0)], 0.007),
    ('cheekbone out', move(0.045, -0.012, 2, w=-1.0), 0.0035),
    ('cheek full', move(0.040, -0.035, 2, w=-1.0, r=0.012), 0.0040),
    ('low cheek full', width(0.045, -0.062, r=0.010), 0.008),
    ('jaw wide', [(at(mark[17]), 0, 1.0), (at(mark[16]), 0, -1.0)], 0.009),
    ('jaw angle', width(0.052, -0.080, -0.020), 0.008),
    ('chin wide', width(0.018, -0.103), 0.005),
    ('chin high', diff(M(14, 1), M(15, 1)), 0.0045),
    ('chin out', diff(M(15, 2, -1.0), M(8, 2, -1.0)), 0.005),
    ('eye size', diff(M(4, 0, -0.5), M(2, 0, -0.5)) + diff(M(5, 0, 0.5), M(3, 0, 0.5)), 0.0022),
    ('eyes apart', [(at(mark[3]), 0, 0.5), (at(mark[2]), 0, -0.5), (at(mark[5]), 0, 0.5), (at(mark[4]), 0, -0.5)], 0.0030),
    ('eye deep', diff(move(0.031, 0.026, 2), pair(2, 2)), 0.0030),
    ('eye slant', diff(pair(4, 1), pair(2, 1)), 0.0018),
    ('socket deep', diff(move(0.031, 0.0180, 2), move(0.031, 0.031, 2)), 0.0028),
    ('upper lid', diff([(lid[0], 1, -1.0)], pair(2, 1, -1.0)), 0.0012),
    ('lower lid', diff([(lid[1], 1, 1.0)], pair(2, 1)), 0.0010),
    ('brow ridge', diff(move(0.022, 0.030, 2, w=-1.0), move(0.022, 0.065, 2, w=-1.0)), 0.0028),
    ('brow high', diff(pair(6, 1), pair(2, 1)), 0.0035),
    ('nose long', diff(M(8, 1), M(9, 1)), 0.0050),
    ('nose wide', width(0.016, ty - 0.004, r=0.004), 0.0045),
    ('bridge high', diff(move(0.0, -0.002, 2, w=-1.0), move(0.020, -0.002, 2, w=-1.0)), 0.0028),
    ('bridge curve', diff(move(0.0, -0.008, 2, w=-1.0), move(0.0, 0.008, 2, w=-0.5) + move(0.0, ty, 2, w=-0.5)), 0.0025),
    ('tip out', diff(M(9, 2, -1.0), M(10, 2, -1.0)), 0.0038),
    ('tip wide', width(0.006, ty, r=0.003), 0.0030),
    ('tip up', diff(M(9, 1), M(10, 1)), 0.0026),
    ('nostril wide', width(0.012, ty - 0.008, r=0.003), 0.0028),
    ('mouth wide', [(at(mark[12]), 0, 1.0), (at(mark[11]), 0, -1.0)], 0.0055),
    ('upper lip', diff(M(13, 1), move(0.0, uy - 0.008, 1, w=1.0)), 0.0018),
    ('lower lip', diff(move(0.0, ly + 0.008, 1), M(14, 1)), 0.0022),
    ('cupid', diff(move(0.0050, uy + 0.0005, 1, r=0.002), M(13, 1)), 0.0010),
    ('mouth out', diff(M(13, 2, -0.5) + M(14, 2, -0.5), move(0.0, ty, 2, w=-0.0) + M(8, 2, -1.0)), 0.0040),
    ('philtrum', diff(M(10, 1), M(13, 1)), 0.0028),
    ('mouth curve', diff(pair(11, 1), M(13, 1, 0.5) + M(14, 1, 0.5)), 0.0018),
    ('ear size', diff(move(0.085, -0.000, 1, 0.015, 0.012), move(0.075, -0.045, 1, 0.000, 0.010)), 0.0060),
    ('ear out', [(at(mark[21]), 0, 1.0), (at(mark[20]), 0, -1.0)], 0.0075),
    ('ear angle', diff(move(0.085, 0.000, 2, 0.025, 0.010), move(0.075, -0.045, 2, 0.000, 0.010)), 0.0045),
    ('lobe', diff(move(0.075, -0.035, 1, 0.005, 0.006), move(0.075, -0.052, 1, 0.000, 0.006)), 0.0030),
]
assert len(MEASURES) == 45


TRAITS = []


def measure_deltas():
    global COLS
    COLS = cols = [None] * NB      # every basis shape, at the game's corners, in the game's frame, eyes held still
    for c in range(NB):
        ey = (jbasis[c * 12 + 7] + jbasis[c * 12 + 10]) / 2
        ez = (jbasis[c * 12 + 8] + jbasis[c * 12 + 11]) / 2
        row = c * NV * 3
        xs = array.array('f', [-basis[row + 3 * i] for i in of])
        ys = array.array('f', [basis[row + 3 * i + 1] - ey for i in of])
        zs = array.array('f', [-(basis[row + 3 * i + 2] - ez) for i in of])
        cols[c] = (xs, ys, zs)
    out = []

    def change(of_):
        return [sum(w * sum(cols[c][ax][k] for k in sel) / len(sel) for sel, ax, w in of_ if sel != [EYES] and sel != [EYES + 1]) for c in range(NB)]

    traits = ('bridge high', 'socket deep', 'upper lid', 'cheekbone out', 'cheekbone wide', 'eye slant')
    TRAITS.clear()
    TRAITS.extend((t, change(what)) for t, what, _ in MEASURES if t in traits)
    for name, what, far in MEASURES:
        jac = change(what)
        # what is not asked for stays: the eyes' spacing and the mouth's width (GNM's likeliest way to a wider head moves both)
        held = []
        if name not in ('eyes apart', 'eye size', 'eye slant'):
            held += [change([([mark[3]], 0, 1.0), ([mark[2]], 0, -1.0)]), change([([mark[5]], 0, 1.0), ([mark[4]], 0, -1.0)])]
        if name != 'mouth wide':
            held.append(change([([mark[12]], 0, 1.0), ([mark[11]], 0, -1.0)]))
        held += [row for t, row in TRAITS if t != name]
        rows = [jac] + held
        m = [[sum(a * b for a, b in zip(p, q)) for q in rows] + [far if i == 0 else 0.0] for i, p in enumerate(rows)]
        for i in range(len(rows)):
            m[i][i] *= 1.000001
            for j in range(len(rows)):
                if j != i:
                    t = m[j][i] / m[i][i]
                    m[j] = [a - t * b for a, b in zip(m[j], m[i])]
        d = [sum(m[i][-1] / m[i][i] * rows[i][c] for i in range(len(rows))) for c in range(NB)]
        size = math.sqrt(sum(v * v for v in d))
        if size > 3.5:          # past this it is no likely head
            d = [v * 3.5 / size for v in d]
        acc = [[0.0] * n, [0.0] * n, [0.0] * n]
        for c in range(NB):
            if d[c] == 0.0:
                continue
            for ax in range(3):
                acc[ax] = [a + d[c] * b for a, b in zip(acc[ax], cols[c][ax])]
        print('  %-16s asks %.1f mm, gets %.1f, size %.2f' % (name, far * 1000, sum(j * v for j, v in zip(jac, d)) * 1000, min(size, 3.5)), flush=True)
        out.append(list(zip(*acc)))
    return out


def identity_deltas():
    out = []
    out.append([tuple(full_w[i][a] - full[i][a] for a in range(3)) for i in of])
    out.append(child_delta())
    out.append(old_delta(False))
    out.append(old_delta(True))
    out += measure_deltas()
    out.append(along_normal(lambda k: -0.0016 * math.exp(-((base_line(k)) / 0.0030) ** 2) * smooth(-0.030, -0.048, base[k][1]) * smooth(-0.078, -0.062, base[k][1]) if skin[k] and base[k][2] < -0.06 else 0.0))      # folds
    out.append(along_normal(lambda k: -0.0022 * bump(k, 0.0, -0.103, 0.0040, 0.0060)))      # chin dimple
    neck = []
    for k, (x, y, z) in enumerate(base):
        w = smooth(-0.105, -0.135, y) * smooth(-0.060, -0.030, z) if skin[k] else 0.0
        w = w if NECK_EDITS else 0.0
        neck.append((nrm[k][0] * 0.008 * w, 0.0, nrm[k][2] * 0.007 * w))
    out.append(neck)
    out += likeness_deltas()
    assert len(out) == N_IDENTITY, len(out)
    # the foot of the neck stays where the collar is, whatever the head is like: no shape moves it
    held = [smooth(-0.182, -0.104, base[k][1]) if NECK_EDITS else smooth(-0.176, -0.118, base[k][1]) for k in range(len(base))]      # (or a face's shape drags the chest about and turns it over)
    out = [[(p[0] * neck_fit[k][0] * held[k], p[1] * held[k], p[2] * neck_fit[k][1] * held[k]) for k, p in enumerate(d)] for d in out]
    return out


# ---- shapes: whole likenesses, the ways in which GNM's own people differ most ----
def likeness_deltas():
    """the principal ways of 400 people the sampler draws (White, half of each sex, the sex's own middle taken out), at 2.2 standard deviations"""
    _, acts = npz.load(SAMPLER, 'activations')
    layers = []
    for i in range(len(acts)):
        (rows, cols), kernel = npz.load(SAMPLER, f'kernel_{i}')
        _, bias = npz.load(SAMPLER, f'bias_{i}')
        layers.append(([kernel[c::cols] for c in range(cols)], list(bias), acts[i]))

    def draw(v):
        for columns, bias, act in layers:
            v = [b + sum(map(operator.mul, v, col)) for col, b in zip(columns, bias)]
            if act == 'relu':
                v = [x if x > 0.0 else 0.0 for x in v]
        return v

    dice = random.Random(1900)
    people = []
    for sex in (0, 1):
        got = [draw([dice.gauss(0.0, 1.0) for _ in range(64)] + [float(sex == 0), float(sex == 1), 0.0, 0.0, 1.0, 0.0]) for _ in range(200)]
        mean = [sum(col) / len(got) for col in zip(*got)]
        people += [[a - m for a, m in zip(p, mean)] for p in got]
    columns = list(zip(*people))
    found = []
    for _ in range(N_LIKENESS):
        v = [dice.gauss(0.0, 1.0) for _ in range(NB)]
        for _ in range(40):
            along = [sum(map(operator.mul, p, v)) for p in people]
            v = [sum(map(operator.mul, col, along)) / len(people) for col in columns]
            for _, w in found:
                d = sum(map(operator.mul, v, w))
                v = [a - d * b for a, b in zip(v, w)]
            size = math.sqrt(sum(a * a for a in v))
            v = [a / size for a in v]
        spread = math.sqrt(sum(sum(map(operator.mul, p, v)) ** 2 for p in people) / len(people))
        found.append((spread, v))
    # an orthogonal footing for the held traits, and each likeness with them taken out
    footing = []
    for _, row in TRAITS:
        r = list(row)
        for q in footing:
            d = sum(map(operator.mul, r, q))
            r = [a - d * b for a, b in zip(r, q)]
        size = math.sqrt(sum(a * a for a in r))
        footing.append([a / size for a in r])
    out = []
    for spread, v in found:
        for q in footing:
            d = sum(map(operator.mul, v, q))
            v = [a - d * b for a, b in zip(v, q)]
        print('  likeness, spread %.2f' % spread, flush=True)
        acc = [[0.0] * n, [0.0] * n, [0.0] * n]
        for c in range(NB):
            w = 2.2 * spread * v[c]
            for ax in range(3):
                acc[ax] = [a + w * b for a, b in zip(acc[ax], COLS[c][ax])]
        out.append(list(zip(*acc)))
    return out


# ---- shapes: the neck (world/neck.hpp moves them). Placed by height and by the angle about the neck's own middle, 0 in front, pi behind.
def neck_deltas():
    normal = normals(base)
    names = ('width', 'depth', 'foot', 'side muscles', 'larynx', 'trapezius', 'under the chin', 'nape', 'slack', 'unevenness', 'curve', 'fill')
    out = [[(0.0, 0.0, 0.0)] * n for _ in names]
    def g(v, s):
        return math.exp(-(v / s) ** 2)
    def path(y, table):
        if y >= table[0][0]:
            return table[0][1]
        for (a, va), (b, vb) in zip(table, table[1:]):
            if y >= b:
                return va + (vb - va) * (a - y) / (a - b)
        return table[-1][1]
    for k, (x, y, z) in enumerate(base):
        if not skin[k] or y > 0.020:      # (above that every mask here is nothing; a lower limit cut the narrowing off in a crease at the nape)
            continue
        # not the chin nor the jaw; nothing at the very foot of the mesh, which lies inside the clothes
        m = smooth(-0.082, -0.112, y) * smooth(-0.072, -0.050, z) * smooth(-0.187, -0.170, y)
        low = 1.0 - 0.65 * smooth(-0.150, -0.172, y)      # (at the collar's height little may stand out)
        r = math.hypot(x, z - 0.02) or 1e-6
        ox, oz = x / r, (z - 0.02) / r                    # straight out from the middle
        th = math.atan2(abs(x), -(z - 0.02))
        nx, ny, nz = normal[k]

        near = 1.0 - smooth(0.068, 0.125, r)      # (the neck only: out on the flat of the shoulders a shape turned the skin over)

        def put(i, d):
            out[i][k] = (out[i][k][0] + d[0] * near, out[i][k][1] + d[1] * near, out[i][k][2] + d[2] * near)

        def along(i, h):
            put(i, (nx * h, ny * h, nz * h))
        # (width and depth: everything below a line from under the jaw to the nape, coming in and dying away over long stretches, or a slim
        # neck stands on a ledge and folds under the chin)
        reach = 0.034 + 0.028 * smooth(0.0, 0.06, z)      # (longer still at the back, where the nape meets the skull)
        slim = (1.0 - smooth(-reach, reach, y - (-0.100 + 0.55 * z))) * smooth(-0.200, -0.135, y)
        put(0, (x * 0.20 * slim, 0.0, 0.0))
        put(1, (0.0, 0.0, (z - 0.02) * 0.18 * slim))
        f = 0.014 * smooth(-0.132, -0.165, y) * m * low
        put(2, (ox * f, 0.0, oz * f))
        # the sternocleidomastoid: from behind the ear forward and down to meet its fellow at the pit of the throat, and the lesser head to the collar bone
        high = smooth(-0.070, -0.092, y) * smooth(-0.187, -0.172, y) * smooth(-0.072, -0.050, z)
        d = (th - math.radians(path(y, ((-0.072, 108), (-0.100, 82), (-0.125, 54), (-0.148, 30), (-0.170, 13), (-0.182, 9))))) * r
        cord = (0.0026 * g(d, 0.0125) - 0.0005 * g(d + 0.020, 0.0120)) * high
        head2 = 0.0006 * g((th - math.radians(42)) * r, 0.007) * smooth(-0.138, -0.155, y) * smooth(-0.187, -0.172, y)
        pit = -0.0026 * g(y + 0.170, 0.012) * g(th, 0.15)
        furrow = -0.0010 * g(math.pi - th, 0.15) * smooth(-0.085, -0.105, y) * smooth(-0.165, -0.140, y)      # the groove down the nape
        along(3, cord + head2 + pit + furrow)
        along(4, (0.0058 * g(y + 0.134, 0.011) * g(th, 0.28) - 0.0016 * g(y + 0.117, 0.008) * g(th, 0.45)) * m)
        t = 0.017 * g(th - 2.30, 0.55) * smooth(-0.128, -0.170, y) * smooth(-0.187, -0.176, y)
        put(5, (ox * t, 0.25 * t, oz * t))
        under = g(y + 0.119, 0.014) * g(th, 0.80) * smooth(-0.078, -0.055, z)
        put(6, (0.0, -0.0085 * under, -0.0050 * under))
        nape = 0.0085 * g(math.pi - th, 0.75) * g(y + 0.140, 0.030) * m
        put(7, (ox * nape, 0.0, oz * nape))
        band = (0.0030 * g(th - 0.34, 0.11) - 0.0012 * g(th, 0.15)) * smooth(-0.108, -0.125, y) * smooth(-0.182, -0.160, y) * smooth(-0.072, -0.050, z)
        along(8, band)
        put(8, (0.0, -0.0065 * under, -0.0015 * under))
        along(9, cord * (0.6 if x > 0 else -0.6))
        put(9, (0.0022 * m * g(y + 0.140, 0.032), 0.0, 0.0))
        put(10, (0.0, 0.0, -0.0065 * g(y + 0.132, 0.035) * slim))
        fill = 0.0075 * slim * (1.0 - 0.6 * smooth(-0.140, -0.180, y))
        put(11, (ox * fill, -0.003 * under, oz * fill - 0.003 * under))
    return out


# No set of the neck shapes may turn the skin over on itself: the worst cases the game can ask for, and how many triangles under the jaw each
# one turns by more than a right angle (printed when the head is converted; docs/NECK.md).
def folds(necks):
    # in the order of the shapes: width, depth, foot, side muscles, larynx, trapezius, under the chin, nape, slack, unevenness, curve, fill
    worst = {'slim woman': (-1.0, -1.0, -0.6, 0.2, 0.0, -0.4, -0.3, -0.3, 0.0, 0.3, -0.6, -0.8),
             'small child': (-0.9, -0.85, -0.6, 0.0, -0.1, -0.4, 0.3, 0.0, 0.0, 0.1, 0.0, -0.1),
             'heavy man': (1.0, 1.0, 1.0, 0.0, 0.4, 0.8, 1.0, 1.0, 0.3, 0.6, 0.6, 1.0),
             'old and lean': (-0.5, -0.5, -0.3, 0.6, 1.0, -0.4, -0.6, -0.5, 1.0, -0.6, 0.6, -1.0)}

    def facing(p, a, b, c):
        u, v = [p[b][i] - p[a][i] for i in range(3)], [p[c][i] - p[a][i] for i in range(3)]
        return (u[1] * v[2] - u[2] * v[1], u[2] * v[0] - u[0] * v[2], u[0] * v[1] - u[1] * v[0])
    for name, much in worst.items():
        moved = [tuple(base[k][i] + sum(w * d[k][i] for w, d in zip(much, necks)) for i in range(3)) for k in range(n)]
        turned = 0
        for a, b, c in T:
            if not (skin[a] and skin[b] and skin[c]) or not -0.19 < base[a][1] < -0.07:
                continue
            was, now = facing(base, a, b, c), facing(moved, a, b, c)
            turned += sum(x * y for x, y in zip(was, now)) < 0.0
        print('  folded triangles,', name, turned)


# A neck at rest is smooth: the source head's cords and the rings left by drawing it in are ironed out (in and out by turns, so it keeps its girth).
def relax_neck():
    # first its cross-sections, height by height, to those of a neck at rest: the throat falls almost straight from under the chin, the nape hollows
    # a little, and low down it spreads toward the shoulders. (height, half width, front, back)
    want = ((-0.110, 0.0690, -0.0880, 0.0870), (-0.122, 0.0655, -0.0680, 0.0845), (-0.134, 0.0635, -0.0560, 0.0830), (-0.146, 0.0645, -0.0515, 0.0845),
            (-0.158, 0.0690, -0.0500, 0.0885), (-0.170, 0.0765, -0.0505, 0.0945), (-0.188, 0.0850, -0.0520, 0.1020))

    def at_height(table, y, i):
        if y >= table[0][0]:
            return table[0][i]
        for a, b in zip(table, table[1:]):
            if y >= b[0]:
                return a[i] + (b[i] - a[i]) * (a[0] - y) / (a[0] - b[0])
        return table[-1][i]
    have = []
    for j in range(17):
        y = -0.107 - 0.005 * j
        band = [base[k] for k in range(n) if skin[k] and abs(base[k][1] - y) < 0.0045]
        middle = [q[2] for q in band if abs(q[0]) < 0.012]
        have.append((y, max(abs(q[0]) for q in band), min(middle), max(q[2] for q in band if abs(q[0]) < 0.02)))
    for k, (x, y, z) in enumerate(base):
        w = smooth(-0.108, -0.128, y) if skin[k] else 0.0
        if not w:
            continue
        zc = 0.02
        wide = at_height(want, y, 1) / at_height(have, y, 1)
        side, goal, ref = (2, at_height(want, y, 2), at_height(have, y, 2)) if z < zc else (3, at_height(want, y, 3), at_height(have, y, 3))
        deep = min(2.0, max(0.6, (goal - zc) / (ref - zc)))
        wide = min(1.6, max(0.6, wide))
        base[k] = (x * (1.0 + (wide - 1.0) * w), y, zc + (z - zc) * (1.0 + (deep - 1.0) * w))
    much = [smooth(-0.098, -0.125, y) * smooth(-0.072, -0.045, z) * smooth(-0.188, -0.176, y) if skin[k] else 0.0 for k, (x, y, z) in enumerate(base)]
    for _ in range(60):
        for step in (0.60, -0.62):
            to = []
            for k, p in enumerate(base):
                w = much[k] * step
                if w and ring[k]:
                    m = [sum(base[q][a] for q in ring[k]) / len(ring[k]) for a in range(3)]
                    p = tuple(p[a] + (m[a] - p[a]) * w for a in range(3))
                to.append(p)
            base[:] = to


# A face's own shape reaches down the neck: what it does there is spread evenly, or a heavy face ends in a ledge halfway down.
def calm(d):
    much = [smooth(-0.100, -0.122, y) * smooth(-0.072, -0.045, z) if skin[k] else 0.0 for k, (x, y, z) in enumerate(base)]
    at_ = [k for k in range(n) if much[k] > 0.01 and ring[k]]
    d = list(d)
    for _ in range(45):
        to = []
        for k in at_:
            w, r = 0.6 * much[k], ring[k]
            to.append(tuple(d[k][a] + (sum(d[q][a] for q in r) / len(r) - d[k][a]) * w for a in range(3)))
        for k, v in zip(at_, to):
            d[k] = v
    return d


def base_line(k):
    """how far a corner is from the line from the wing of the nose to past the mouth's corner"""
    x, y = abs(base[k][0]), base[k][1]
    ax, ay, bx, by = 0.0190, ty - 0.008, 0.0330, -0.070
    t = min(1.0, max(0.0, ((x - ax) * (bx - ax) + (y - ay) * (by - ay)) / ((bx - ax) ** 2 + (by - ay) ** 2)))
    return math.hypot(x - ax - (bx - ax) * t, y - ay - (by - ay) * t)


# ---- what passes over it ----
old_v, old_e, old_m = [], [dict() for _ in range(N_EXPRESSION)], {}
with open(sys.argv[1]) as f:
    for line in f:
        p = line.split()
        if p[0] == 'v':
            old_v.append((float(p[1]), float(p[2]), float(p[3]), int(p[4])))
        elif p[0] == 'e':
            old_e[int(p[1])][int(p[2])] = (float(p[3]), float(p[4]), float(p[5]))
        else:
            old_m[int(p[1])] = (float(p[2]), float(p[3]), float(p[4]))

EBLINK, ESQUINT, EWIDEN, ELIDSDOWN = 0, 2, 4, 6


def lid_deltas():
    """the lids turn about the ball of the eye: blink (each side), squint, widen, lids down"""
    centre = eyes_man
    height = []      # the opening at each place across it, at rest
    edges = []
    for s in range(2):
        up = sorted((abs(base[k][0]), base[k][1], base[k][2]) for k in margin if side_of(k) == s and above(k))
        dn = sorted((abs(base[k][0]), base[k][1], base[k][2]) for k in margin if side_of(k) == s and not above(k))
        ic, oc = ends[s]
        for seq in (up, dn):
            seq.insert(0, (abs(base[ic][0]), base[ic][1], base[ic][2]))
            seq.append((abs(base[oc][0]), base[oc][1], base[oc][2]))
            seq.sort()
        edges.append((up, dn))

    def line(seq, x):
        if x <= seq[0][0]:
            return seq[0][1], seq[0][2]
        for a, b in zip(seq, seq[1:]):
            if x <= b[0]:
                t = (x - a[0]) / max(b[0] - a[0], 1e-9)
                return a[1] + (b[1] - a[1]) * t, a[2] + (b[2] - a[2]) * t
        return seq[-1][1], seq[-1][2]

    def move_(part_up, part_dn, sides):
        """part_up: how much of the opening the upper lid comes down (negative: lifts), part_dn: the lower lid up"""
        out = [(0.0, 0.0, 0.0)] * n
        for k, (x, y, z) in enumerate(base):
            s = side_of(k)
            if s not in sides or not skin[k]:
                continue
            up, dn = edges[s]
            ax = abs(x)
            x0, x1 = up[0][0], up[-1][0]
            across = smooth(x0 - 0.004, x0 + 0.002, ax) * smooth(x1 + 0.006, x1 - 0.002, ax)
            if across == 0.0:
                continue
            uy_, uz_ = line(up, ax)
            dy_, dz_ = line(dn, ax)
            gap = max(uy_ - dy_, 0.0)
            is_up = above(k)
            away = (y - uy_) if is_up else (dy_ - y)
            if z > uz_ + 0.012:
                continue
            w = smooth(0.0125 if is_up else 0.0085, 0.0, away) * across
            if socket[k]:
                w = smooth(0.006, 0.0, abs(away)) * across
            if w <= 0.0:
                continue
            # where the two edges meet: a fifth up from the lower one
            meet = dy_ + 0.18 * gap
            want = (meet - uy_ - 0.0013 * smooth(0.9, 1.0, part_up)) * part_up if is_up else (meet - dy_ + 0.0009 * smooth(0.9, 1.0, part_up)) * part_dn
            d = want * w
            # about the ball: keep as far from its middle
            cx, cy, cz = centre[s]
            ry, rz = y - cy, z - cz
            r = math.hypot(ry, rz)
            a = math.atan2(ry, -rz) + d / max(r, 0.008)
            out[k] = (0.0, r * math.sin(a) - ry, -r * math.cos(a) - rz)
        return out

    return {0: move_(1.0, 1.0, (0,)), 1: move_(1.0, 1.0, (1,)), 2: move_(0.22, 0.55, (0,)), 3: move_(0.22, 0.55, (1,)),
            4: move_(-0.28, -0.10, (0,)), 5: move_(-0.28, -0.10, (1,)), 6: move_(0.40, 0.05, (0, 1))}


def carried():
    """each corner takes what the old head did at the same place of the face (the named places brought together, the two lips apart)"""
    pairs = [(tuple((base[mark[i]] if mark[i] < n else eyes_man[mark[i] - n])[a] for a in range(3)), old_m[i]) for i in range(N_MARK)]
    om = (old_m[13][1] + old_m[14][1]) / 2
    nm = (base[mark[13]][1] + base[mark[14]][1]) / 2
    cells = {}
    for i, (x, y, z, part) in enumerate(old_v):
        cells.setdefault((int(x // 0.008), int(y // 0.008), int(z // 0.008)), []).append(i)

    def near4(q, ok):
        cx, cy, cz = int(q[0] // 0.008), int(q[1] // 0.008), int(q[2] // 0.008)
        found = []
        for r in range(1, 6):
            found = []
            for i in range(cx - r, cx + r + 1):
                for j in range(cy - r, cy + r + 1):
                    for k in range(cz - r, cz + r + 1):
                        for v in cells.get((i, j, k), ()):
                            o = old_v[v]
                            if ok(o):
                                found.append(((o[0] - q[0]) ** 2 + (o[1] - q[1]) ** 2 + (o[2] - q[2]) ** 2, v))
            if len(found) >= 6:
                break
        found.sort()
        return found[:6]

    take_ = []
    for k, p in enumerate(base):
        sw, off = 0.0, [0.0, 0.0, 0.0]
        for new_, old_ in pairs:
            d2 = sum((p[a] - new_[a]) ** 2 for a in range(3))
            w = math.exp(-d2 / 0.018 ** 2)
            sw += w
            for a in range(3):
                off[a] += w * (old_[a] - new_[a])
        q = [p[a] + off[a] / (sw + 0.15) for a in range(3)]
        low = lower_mouth[k] or llip[k] or (not ulip[k] and p[1] < nm)
        front_mouth = abs(p[0]) < 0.030 and abs(p[1] - nm) < 0.016 and p[2] < -0.07
        if front_mouth or ulip[k] or llip[k]:
            q[1] = om + (q[1] - om if (q[1] < om) == low else (om - q[1]))
            ok = (lambda o, low=low: o[3] != 3 and (o[1] < om) == low)
        elif teeth[k]:
            ok = (lambda o, low=low: o[3] == 3 and (o[1] < om) == low)
        else:
            ok = (lambda o: o[3] != 3)
        got = near4(q, ok) or near4(q, lambda o: True)
        ws = [(1.0 / (d2 + 1e-6), v) for d2, v in got]
        total = sum(w for w, _ in ws)
        take_.append([(w / total, v) for w, v in ws])
    lids = lid_deltas()
    out = []
    for t in range(N_EXPRESSION):
        if t in lids:
            out.append(lids[t])
            continue
        src = old_e[t]
        d = []
        for k in range(n):
            x = y = z = 0.0
            for w, v in take_[k]:
                e = src.get(v)
                if e:
                    x += w * e[0]
                    y += w * e[1]
                    z += w * e[2]
            d.append((x, y, z))
        # a little evened, but never across the parting of the lips
        for _ in range(3):
            e = list(d)
            for k in range(n):
                around = [q for q in ring[k] if not ((ulip[k] and llip[q]) or (llip[k] and ulip[q]))]
                if around and not teeth[k]:
                    e[k] = tuple(0.5 * d[k][a] + 0.5 * sum(d[q][a] for q in around) / len(around) for a in range(3))
            d = e
        # teeth, gums and tongue are stiff: the upper ones stay with the skull, the lower ones turn with the jaw as one
        chin = mark[15]
        hinge = (-0.022, -0.012)      # y, z of the joint the jaw turns about
        ry, rz = base[chin][1] - hinge[0], base[chin][2] - hinge[1]
        turn = 0.0
        if t in JAWS:
            turn = math.atan2(ry + d[chin][1], -(rz + d[chin][2])) - math.atan2(ry, -rz)
        aside = d[chin][0] if t in JAWS else 0.0
        for k in range(n):
            if not (teeth[k] or hard[k]):
                continue
            if not lower_mouth[k]:
                d[k] = (0.0, 0.0, 0.0)
                continue
            y, z = base[k][1] - hinge[0], base[k][2] - hinge[1]
            r, a = math.hypot(y, z), math.atan2(y, -z) + turn
            d[k] = (aside, r * math.sin(a) - y, -r * math.cos(a) - z)
        out.append(d)
    return out


# ---- the fewer corners for far off: edges drawn together, a corner onto its neighbour, least harm first ----
def fewer(targets):
    import heapq
    faces = [list(t) for t in T if not any(teeth[k] or within[k] for k in t)]
    P = base
    inc = [set() for _ in range(n)]
    Q = [[0.0] * 10 for _ in range(n)]

    def plane(f):
        a, b, c = (P[k] for k in f)
        u = [b[i] - a[i] for i in range(3)]
        v = [c[i] - a[i] for i in range(3)]
        x = [u[1] * v[2] - u[2] * v[1], u[2] * v[0] - u[0] * v[2], u[0] * v[1] - u[1] * v[0]]
        l = math.sqrt(sum(i * i for i in x))
        return (None, 0.0) if l < 1e-15 else ([i / l for i in x], l)

    for f, t in enumerate(faces):
        nn, area = plane(t)
        for k in t:
            inc[k].add(f)
        if nn:
            d = -sum(nn[i] * P[t[0]][i] for i in range(3))
            p = nn + [d]
            q = [p[i] * p[j] * area for i in range(4) for j in range(i, 4)]
            for k in t:
                Q[k] = [a + b for a, b in zip(Q[k], q)]

    def cost(a, b):      # a onto b
        x, y, z = P[b]
        v = (x, y, z, 1.0)
        c, m = 0.0, 0
        for i in range(4):
            for j in range(i, 4):
                c += (Q[a][m] + Q[b][m]) * v[i] * v[j] * (1.0 if i == j else 2.0)
                m += 1
        return max(c, 0.0) + 1e-9 * math.dist(P[a], P[b]) ** 2

    heap = []
    stamp = [0] * n

    def push(a):
        for f in inc[a]:
            for b in faces[f]:
                if b != a:
                    heapq.heappush(heap, (cost(a, b), a, b, stamp[a], stamp[b]))

    for k in range(n):
        push(k)
    alive = sum(1 for _ in faces)
    out = []
    for target in targets:
        while alive > target and heap:
            c, a, b, sa, sb = heapq.heappop(heap)
            if sa != stamp[a] or sb != stamp[b] or not inc[a] or not inc[b]:
                continue
            shared = inc[a] & inc[b]
            if not shared or len(shared) > 2:
                continue
            na = {k for f in inc[a] for k in faces[f]} - {a}
            nb = {k for f in inc[b] for k in faces[f]} - {b}
            if len((na & nb)) != len(shared):
                continue
            turned = False
            for f in inc[a] - shared:
                before, _ = plane(faces[f])
                after, _ = plane([b if k == a else k for k in faces[f]])
                if before and (not after or sum(x * y for x, y in zip(before, after)) < 0.3):
                    turned = True
                    break
            if turned:
                continue
            for f in shared:
                for k in faces[f]:
                    inc[k].discard(f)
                faces[f] = None
                alive -= 1
            for f in list(inc[a]):
                faces[f] = [b if k == a else k for k in faces[f]]
                inc[b].add(f)
            inc[a] = set()
            Q[b] = [x + y for x, y in zip(Q[a], Q[b])]
            stamp[a] += 1
            stamp[b] += 1
            for k in {k for f in inc[b] for k in faces[f]}:
                stamp[k] += 1
            for k in {k for f in inc[b] for k in faces[f]}:
                push(k)
        out.append([tuple(f) for f in faces if f])
    return out


# ---- how far this skull is from the old one, by direction: for the hair and hats made on that one ----
def warp_table():
    centre = (0.0, 0.010, 0.005)
    W, H = 48, 24

    def radii(points):
        best = [[0.0] * W for _ in range(H)]
        for x, y, z in points:
            d = (x - centre[0], y - centre[1], z - centre[2])
            r = math.sqrt(sum(v * v for v in d))
            a = int((math.atan2(d[0], -d[2]) / (2 * math.pi) + 0.5) * W) % W
            b = min(H - 1, max(0, int((math.asin(max(-1.0, min(1.0, d[1] / r))) / math.pi + 0.5) * H)))
            best[b][a] = max(best[b][a], r)
        return best

    oy = (old_m[9][1], old_m[0][1])
    new_r = radii([p for k, p in enumerate(base) if skin[k] and outer[k] and not ear[k]])
    old_r = radii([(x, y, z) for x, y, z, part in old_v if part == 0])
    ratio = [[(new_r[b][a] / old_r[b][a]) if new_r[b][a] > 0 and old_r[b][a] > 0 else 0.0 for a in range(W)] for b in range(H)]
    for _ in range(40):      # fill what has nothing from its neighbours
        e = [row[:] for row in ratio]
        for b in range(H):
            for a in range(W):
                if ratio[b][a] == 0.0:
                    near = [ratio[bb][aa % W] for bb in (b - 1, b, b + 1) if 0 <= bb < H for aa in (a - 1, a, a + 1) if ratio[bb][aa % W] > 0]
                    if near:
                        e[b][a] = sum(near) / len(near)
        ratio = e
    for _ in range(2):
        ratio = [[sum(ratio[bb][aa % W] for bb in (max(b - 1, 0), b, min(b + 1, H - 1)) for aa in (a - 1, a, a + 1)) / 9.0 for a in range(W)] for b in range(H)]
    return [min(1.12, max(0.88, ratio[b][a] or 1.0)) for b in range(H) for a in range(W)]


# ---- the upper chest: GNM's head stops at the foot of the neck. It is carried on here from its own lower rim: the slope of the shoulders, the two
# collarbones, the pit of the throat between their ends, the breastbone. Clothed, the shader keeps all of it inside the shirt.
BUST_RINGS = 34


def bust():
    """(new corners, the rim corner and how far down for each, new triangles)"""
    once = {}
    for a, b, c in T:
        for p, q in ((a, b), (b, c), (c, a)):
            if (q, p) in once:
                del once[(q, p)]
            else:
                once[(p, q)] = True
    edges = [(p, q) for p, q in once if base[p][1] < -0.140 and base[q][1] < -0.140]
    rim = sorted({k for e in edges for k in e})
    assert len(rim) > 20, len(rim)
    at, of_, index = [], [], {}
    for k in rim:
        x, y, z = base[k]
        th = math.atan2(x, -(z - 0.02))
        side = math.sin(th) ** 2
        r0 = math.hypot(x, z - 0.02)
        ex, ez = 0.195 * math.sin(th), 0.02 - (0.108 if math.cos(th) > 0 else 0.098) * math.cos(th)
        previous = k
        for j in range(1, BUST_RINGS + 1):
            t = (j / BUST_RINGS) ** 1.25
            out = t ** (1.0 / (1.0 + 0.9 * side))
            down = t ** (1.0 + 1.3 * side)
            px = x + (ex - x) * out
            pz = z + (ez - z) * out
            py = y + (-0.305 - y) * down
            index[(k, j)] = n + len(at)
            at.append((px, py, pz))
            of_.append((k, t))
    tris_ = []
    for p, q in edges:
        for j in range(1, BUST_RINGS + 1):
            a, b = (p, q) if j == 1 else (index[(p, j - 1)], index[(q, j - 1)])
            c, d = index[(p, j)], index[(q, j)]
            tris_ += [(b, a, c), (b, c, d)]
    # eased, the rim held: the corner where the head's own slope ran out is rounded off
    near_ = [set() for _ in at]
    for t_ in tris_:
        for a in t_:
            if a >= n:
                near_[a - n] |= set(t_) - {a}
    for _ in range(60):
        was = base + at
        at = [tuple(was[n + i][c] + 0.5 * (sum(was[q][c] for q in near_[i]) / len(near_[i]) - was[n + i][c]) for c in range(3)) if of_[i][1] < 0.97 else at[i] for i in range(len(at))]
    # and the step where the two meet is ironed out on both sides of the rim
    round_ = [set(ring[k]) for k in range(n)] + near_
    for i, (k, _) in enumerate(of_):
        if of_[i][1] < 0.06:
            round_[k].add(n + i)
    for _ in range(140):
        for step in (0.62, -0.64):
            was = base + at
            for k in range(n + len(at)):
                x, y, z = was[k]
                behind = smooth(0.02, 0.05, z)
                much = smooth(-0.148 + 0.020 * behind, -0.166 + 0.012 * behind, y) * smooth(0.045, 0.085, math.hypot(x, z - 0.02)) * smooth(-0.262, -0.228, y)
                if much > 0.001 and round_[k]:
                    to = tuple(was[k][c] + step * much * (sum(was[q][c] for q in round_[k]) / len(round_[k]) - was[k][c]) for c in range(3))
                    if k < n:
                        base[k] = to
                    else:
                        at[k - n] = to
    # what stands on it: the collarbones from beside the pit out to the shoulders, bowed like a long S, the hollows over and under them,
    # the pit of the throat between their inner ends, the faint line of the breastbone
    shaped = []
    for px, py, pz in at:
        front = smooth(0.0, -0.030, pz - 0.02)
        u = min(1.0, max(0.0, (abs(px) - 0.016) / 0.140))
        line = -0.197 + 0.017 * u + 0.004 * math.sin(u * math.pi * 2.0)
        along = smooth(0.006, 0.024, abs(px)) * smooth(0.180, 0.135, abs(px))
        bone = 0.0036 * math.exp(-((py - line) / 0.0135) ** 2) - 0.0018 * math.exp(-((py - line - 0.022) / 0.014) ** 2) - 0.0010 * math.exp(-((py - line + 0.026) / 0.017) ** 2)
        pit = -0.0055 * math.exp(-(px / 0.015) ** 2 - ((py + 0.190) / 0.014) ** 2)
        stern = -0.0010 * math.exp(-(px / 0.010) ** 2) * smooth(-0.205, -0.235, py)
        shaped.append((px, py, pz - (bone * along + pit + stern) * front))
    return shaped, of_, tris_


def main():
    print('corners', n, 'triangles', len(T), 'lid edge', len(margin))
    if NECK_EDITS:
        relax_neck()
    ident = [calm(d) if NECK_EDITS else d for d in identity_deltas()]
    print('expressions')
    expr = carried()
    print('neck')
    necks = neck_deltas()
    folds(necks)
    lod1, lod2 = fewer([7000, 1800])
    print('far forms', len(lod1), len(lod2))
    low, low_of, low_tris = bust()
    more = len(low)
    pos = base + low + eyes_man
    byte = lambda v: int(round(255 * min(1.0, max(0.0, v))))
    attr = []
    mouth_y = (base[mark[13]][1] + base[mark[14]][1]) / 2
    on_margin = set(margin)
    for k, (x, y, z) in enumerate(base):
        part = 3 if teeth[k] else 2 if within[k] else 4 if ear[k] else 1 if (socket[k] or k in on_margin) else 0
        lip = 0.0
        if ulip[k] or llip[k]:
            inside = sum(1 for q in ring[k] if ulip[q] or llip[q]) / max(len(ring[k]), 1)
            lip = 0.35 + 0.65 * smooth(0.45, 1.0, inside)
        if k in on_margin:
            lip = 0.25          # (the lashes grow from these)
        front = smooth(-0.030, -0.060, z)
        blush = max(bump(k, 0.038, -0.030, 0.018, 0.016), 0.7 * bump(k, 0.0, ty, 0.012, 0.010), 0.5 * ear[k])
        beard = smooth(ty - 0.010, ty - 0.020, y) * smooth(-0.145, -0.115, y) * smooth(-0.015, -0.050, z) * (0.0 if ulip[k] or llip[k] else 1.0) * (1.0 if part == 0 and skin[k] else 0.0)
        thin = 1.0 if ear[k] else 0.6 * bump(k, 0.012, ty - 0.004, 0.007, 0.007) + (0.5 if part == 1 else 0.0)
        shade = 1.0
        if part == 2:
            shade = 0.45 + 0.4 * smooth(-0.075, -0.095, z)
        elif part == 3:
            shade = 0.75 * smooth(-0.055, -0.090, z) + 0.2
        elif socket[k]:
            shade = 0.62
        attr.append((part, byte(lip), byte(blush), byte(beard), byte(thin), byte(shade)))
    for _ in range(2):
        lips_ = [a[1] for a in attr]
        for k in range(n):
            if k not in on_margin and attr[k][0] == 0 and ring[k]:
                v = int(round(0.5 * lips_[k] + 0.5 * sum(lips_[q] if q not in on_margin else 0 for q in ring[k]) / len(ring[k])))
                attr[k] = (attr[k][0], v) + attr[k][2:]
    attr += [(0, 0, 0, 0, 0, 255)] * more
    attr += [(1, 0, 0, 0, 0, 255)] * 2
    where = {}
    for i, (x, y, z) in enumerate(low):
        where.setdefault((round(x, 4), round(y, 4), round(z, 4)), n + i)
    tw_low = []
    for i, (x, y, z) in enumerate(low):
        k = where.get((round(-x, 4), round(y, 4), round(z, 4)))
        if k is None:
            k = n + min(range(more), key=lambda q: (low[q][0] + x) ** 2 + (low[q][1] - y) ** 2 + (low[q][2] - z) ** 2)
        tw_low.append(k)
    tw = twin + tw_low + [n + more + 1, n + more]
    with open(OUT, 'wb') as f:
        total = n + more + 2
        near = T + low_tris
        f.write(struct.pack('<4sIIIII', b'GNMH', total, n + more, len(near), len(lod1), len(lod2)))
        f.write(array.array('f', [c for p in pos for c in p]).tobytes())
        f.write(bytes(v for a in attr for v in a))
        f.write(b'\0' * (-total * 6 % 4))
        f.write(array.array('i', tw).tobytes())
        for t in (near, lod1, lod2):
            f.write(array.array('I', [i for tri in t for i in tri]).tobytes())
        f.write(array.array('i', [k + more if k >= n else k for k in mark]).tobytes())      # (the eyes' middles stand after the chest's corners)
        for t, d in enumerate(ident + expr + necks):
            # the two eye middles go with their ends
            s = t
            woman_eyes = [tuple(eyes_woman[e][a] - eyes_man[e][a] for a in range(3)) for e in range(2)]
            ex = woman_eyes if s == 0 else [tuple((d[mark[2 + e]][a] + d[mark[4 + e]][a]) / 2 if s < N_IDENTITY else 0.0 for a in range(3)) for e in range(2)]
            if s == 1:
                ex = [tuple((EYE_Y + (eyes_man[e][1] - EYE_Y) * 0.915 if a == 1 else eyes_man[e][a] * 0.915 if a == 0 else -0.02 + (eyes_man[e][2] + 0.02) * 0.915) - eyes_man[e][a] for a in range(3)) for e in range(2)]
            whole = list(d) + [tuple(d[k][a] * max(0.0, 1.0 - 2.2 * t_) ** 2 for a in range(3)) for k, t_ in low_of] + ex
            span = max(max(abs(c) for c in p) for p in whole) or 1e-6
            f.write(struct.pack('<f', span))
            f.write(array.array('h', [int(round(c / span * 32767)) for p in whole for c in p]).tobytes())
        f.write(array.array('f', warp_table()).tobytes())
    print('wrote', OUT, os.path.getsize(OUT))


main()
