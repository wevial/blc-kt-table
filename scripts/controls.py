"""Positive controls for blc_enum: hand-built BLC programs that do beat the
literal 0010.x. Each is encoded here from de Bruijn terms (Tromp 2009 Def. 2)
and run through blc_enum's own reduction and decoding ("p<bits>" mode).
Usage: python3 controls.py /path/to/blc_enum"""
import subprocess, sys

def V(k): return ('v', k)
def L(b): return ('l', b)
def A(*xs):
    t = xs[0]
    for x in xs[1:]: t = ('a', t, x)
    return t
def enc(t):
    if t[0] == 'v': return '1' * (t[1] + 1) + '0'
    if t[0] == 'l': return '00' + enc(t[1])
    return '01' + enc(t[1]) + enc(t[2])

T = L(L(V(1)))                                  # true = bit 0
P = L(L(A(V(0), T, V(1))))                      # l -> (0 : l)
F = L(L(V(0)))                                  # false = bit 1
P1 = L(L(A(V(0), F, V(1))))                     # l -> (1 : l), one bit shorter than P
def church(k):
    b = V(0)
    for _ in range(k): b = A(V(1), b)
    return L(L(b))

cands = {
    # \d. (\n. n n P d) c  -- n n = c^c zeros prepended to d
    'share2(2)': L(A(L(A(V(0), V(0), P, V(1))), church(2))),
    'share2(3)': L(A(L(A(V(0), V(0), P, V(1))), church(3))),
    'share3(2)': L(A(L(A(V(0), V(0), V(0), P, V(1))), church(2))),
    'share3(3)': L(A(L(A(V(0), V(0), V(0), P, V(1))), church(3))),
    'share4(2)': L(A(L(A(V(0), V(0), V(0), V(0), P, V(1))), church(2))),
    'share2(4)': L(A(L(A(V(0), V(0), P, V(1))), church(4))),
    'share2(4),1s': L(A(L(A(V(0), V(0), P1, V(1))), church(4))),
    'n(nn)(3),1s': L(A(L(A(V(0), A(V(0), V(0)), P1, V(1))), church(3))),
    'nnn(2),1s': L(A(L(A(V(0), V(0), V(0), P1, V(1))), church(2))),
    # eta-reduced: (\n. ... P1) c, applied by U to (d : nil) directly
    'eta nn(4),1s': A(L(A(V(0), V(0), P1)), church(4)),
    'eta (nn)(nn)(2),1s': A(L(A(A(V(0), V(0)), A(V(0), V(0)), P1)), church(2)),
    'eta nnn(2),1s': A(L(A(V(0), V(0), V(0), P1)), church(2)),
}
exe = sys.argv[1]
for name, t in cands.items():
    b = enc(t)
    r = subprocess.run([exe, 'p' + b, '2000000'], capture_output=True, text=True)
    print(f'{name:10s} |M| = {len(b):3d}  ->', r.stdout.replace('\n', ' | '))
