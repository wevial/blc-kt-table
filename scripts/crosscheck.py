"""Independent cross-check of blc_enum.c's reducer on random programs.
Textbook de Bruijn shift/substitution (Pierce, TAPL ch. 6), normal order,
no free-variable shortcut, written separately from the C code.
Compares (fate, steps, output) with `blc_enum p<bits> TMAX` on a seeded sample.
Usage: python3 -I crosscheck.py /path/to/blc_enum N SEED"""
import random, subprocess, sys
sys.setrecursionlimit(100000)

class Diverge(Exception): pass

def parse(b, i, depth):
    if i >= len(b): return None, i
    if b[i] == '0':
        if i + 1 >= len(b): return None, i
        if b[i+1] == '0':
            m, i = parse(b, i + 2, depth + 1)
            return (None if m is None else ('lam', m)), i
        f, i = parse(b, i + 2, depth)
        if f is None: return None, i
        x, i = parse(b, i, depth)
        return (None if x is None else ('app', f, x)), i
    k = 0
    while i < len(b) and b[i] == '1': k += 1; i += 1
    if i >= len(b): return None, i
    k -= 1
    return (('bot',) if k >= depth else ('var', k)), i + 1

def shift(d, c, t):
    if t[0] == 'var': return ('var', t[1] + d) if t[1] >= c else t
    if t[0] == 'lam': return ('lam', shift(d, c + 1, t[1]))
    if t[0] == 'app': return ('app', shift(d, c, t[1]), shift(d, c, t[2]))
    return t

def subst(j, s, t):
    if t[0] == 'var': return s if t[1] == j else t
    if t[0] == 'lam': return ('lam', subst(j + 1, shift(1, 0, s), t[1]))
    if t[0] == 'app': return ('app', subst(j, s, t[1]), subst(j, s, t[2]))
    return t

def beta(body, arg):  # (lam body) arg
    return shift(-1, 0, subst(0, shift(1, 0, arg), body))

def step(t):
    """one leftmost-outermost step; None if normal; raises Diverge at bot"""
    if t[0] == 'bot': raise Diverge
    if t[0] == 'var': return None
    if t[0] == 'lam':
        r = step(t[1]); return None if r is None else ('lam', r)
    f, x = t[1], t[2]
    if f[0] == 'lam': return beta(f[1], x)
    r = step(f)
    if r is not None: return ('app', r, x)
    r = step(x)
    return None if r is None else ('app', f, r)

TRUE = ('lam', ('lam', ('var', 1))); FALSE = ('lam', ('lam', ('var', 0)))
def closed(t, d=0):
    if t[0] == 'var': return t[1] < d
    if t[0] == 'lam': return closed(t[1], d + 1)
    if t[0] == 'app': return closed(t[1], d) and closed(t[2], d)
    return True

def decode(t):
    out = ''
    while t != FALSE:
        if not (t[0] == 'lam' and t[1][0] == 'app' and t[1][1][0] == 'app' and t[1][1][1] == ('var', 0)):
            return None
        b, r = t[1][1][2], t[1][2]
        if not (closed(b) and closed(r)): return None
        if b == TRUE: out += '0'
        elif b == FALSE: out += '1'
        else: return None
        t = r
    return out

def run(bits, tmax):
    m, i = parse(bits, 0, 0)
    if m is None: return ('fate -1',)
    lst = FALSE
    for c in reversed(bits[i:]):
        lst = ('lam', ('app', ('app', ('var', 0), FALSE if c == '1' else TRUE), lst))
    t, s = ('app', m, lst), 0
    try:
        while True:
            r = step(t)
            if r is None: break
            s += 1
            if s > tmax: return ('fate 1',)
            t = r
    except Diverge:
        return ('fate 2',)
    x = decode(t)
    return ('fate 4',) if x is None else (s, x)

exe, N, seed = sys.argv[1], int(sys.argv[2]), int(sys.argv[3])
rng = random.Random(seed)
tally, bad = {}, 0
TMAX = 300
for _ in range(N):
    L = rng.randint(4, 26)
    bits = ''.join(rng.choice('01') for _ in range(L))
    if rng.random() < 0.5:  # bias toward valid closed prefixes: start with a lambda
        bits = '00' + bits
    c = subprocess.run([exe, 'p' + bits, str(TMAX)], capture_output=True, text=True).stdout.split('\n')[0].split()
    try:
        py = run(bits, TMAX)
    except RecursionError:
        py = ('deep',)
    if c[0] == 'fate':
        cr = ('fate ' + c[1],)
        if c[1] == '-1': cr = ('fate -1',)
    else:
        cr = (int(c[1]), '' if c[3] == '-' else c[3])
    key = cr[0] if isinstance(cr[0], str) else 'string'
    if cr == ('fate 3',) or py == ('deep',):
        tally['skipped (C oom / py deep)'] = tally.get('skipped (C oom / py deep)', 0) + 1
        continue
    if cr != py:
        bad += 1
        print('MISMATCH', bits, cr, py)
    tally[key] = tally.get(key, 0) + 1
print('agree on', sum(v for k, v in tally.items() if not k.startswith('skipped')) - bad, 'mismatches', bad, dict(sorted(tally.items())))
