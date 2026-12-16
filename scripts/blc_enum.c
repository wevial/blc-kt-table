/* blc_enum.c — enumerate every program of length <= L on Tromp's universal
   binary lambda calculus (plain version, Tromp 2009 Def. 4: U (p : nil) = M N
   where p = code(M) ++ d and N = (d : nil)), reduce M N in normal order for at
   most TMAX beta-steps, and print every program whose normal form is a
   bit string (s : nil).

   Output lines: "<len> <steps> <x>"   (x = "-" for the empty string), only
   for programs with len <= |x| + 3: the literal program 0010.x has length
   |x| + 4 and takes 1 step, so no longer program can be minimal at any t >= 1.
   Final line on stderr: outcome counts.

   Usage: blc_enum L TMAX SHARD NSHARDS [OFF]   (OFF defaults to 3; a larger
   OFF is a control that must show the literal programs)
   The few libc functions used are declared by hand, so no libc headers are
   needed; any C compiler builds it (cc -O2 -o blc_enum blc_enum.c). */

int printf(const char *, ...);
int fprintf(void *, const char *, ...);
int atoi(const char *);
void *malloc(unsigned long);
extern void *stderr;

enum { VAR = 0, LAM = 1, APP = 2, BOT = 3 };
#define CAP (1 << 18) /* node arena per run: the space bound */

static int tag[CAP], A[CAP], B[CAP], FV[CAP];
static int top, oom;

static int mk(int t, int a, int b, int fv) {
  if (top >= CAP) { oom = 1; return 0; }
  tag[top] = t; A[top] = a; B[top] = b; FV[top] = fv;
  return top++;
}
static int mvar(int k) { return mk(VAR, k, 0, k + 1); }
static int mlam(int b) { int f = FV[b] - 1; return mk(LAM, b, 0, f < 0 ? 0 : f); }
static int mapp(int f, int x) { return mk(APP, f, x, FV[f] > FV[x] ? FV[f] : FV[x]); }

/* shift free indices >= cut of n by `by` */
static int shift(int n, int by, int cut) {
  if (FV[n] <= cut || oom) return n;
  switch (tag[n]) {
  case VAR: return mvar(A[n] + by);
  case LAM: return mlam(shift(A[n], by, cut + 1));
  case APP: return mapp(shift(A[n], by, cut), shift(B[n], by, cut));
  }
  return n;
}
/* m[d := n], removing binder d */
static int subst(int m, int d, int n) {
  if (FV[m] <= d || oom) return m;
  switch (tag[m]) {
  case VAR: return A[m] == d ? shift(n, d, 0) : mvar(A[m] - 1);
  case LAM: return mlam(subst(A[m], d + 1, n));
  case APP: return mapp(subst(A[m], d, n), subst(B[m], d, n));
  }
  return m;
}

/* one leftmost-outermost beta step.
   returns new term, -1 if t is normal, -2 if the leftmost-outermost redex
   lies inside a BOT (an Omega standing for a free index): diverges. */
static int step(int t) {
  int r;
  switch (tag[t]) {
  case VAR: return -1;
  case BOT: return -2;
  case LAM:
    r = step(A[t]);
    return r < 0 ? r : mlam(r);
  case APP:
    if (tag[A[t]] == LAM) return subst(A[A[t]], 0, B[t]);
    r = step(A[t]);
    if (r >= 0) return mapp(r, B[t]);
    if (r == -2) return -2;
    r = step(B[t]);
    return r < 0 ? r : mapp(A[t], r);
  }
  return -1;
}

static unsigned char bits[128]; /* a program of at most 128 bits */
static int nbits, pos;

/* Tromp 2009 Def. 2: 00M = lambda, 01MN = app, 1^{k+1}0 = index k.
   A free index stands for Omega-applied-to-selectors (Tromp p. 12); it is
   represented by BOT, on which normal order diverges when it reaches it. */
static int parse(int depth) {
  if (pos >= nbits) return -1;
  if (bits[pos] == 0) {
    if (pos + 1 >= nbits) return -1;
    int b = bits[pos + 1];
    pos += 2;
    if (b == 0) { int m = parse(depth + 1); return m < 0 ? -1 : mlam(m); }
    int f = parse(depth); if (f < 0) return -1;
    int x = parse(depth); if (x < 0) return -1;
    return mapp(f, x);
  }
  int k = 0;
  while (pos < nbits && bits[pos] == 1) { k++; pos++; }
  if (pos >= nbits) return -1;
  pos++; /* the 0 */
  k -= 1;
  if (k >= depth) return mk(BOT, 0, 0, 0);
  return mvar(k);
}

static int is_true(int t) { /* \x y. x  = LAM LAM VAR 1 */
  return tag[t] == LAM && tag[A[t]] == LAM && tag[A[A[t]]] == VAR && A[A[A[t]]] == 1;
}
static int is_false(int t) { /* \x y. y  = LAM LAM VAR 0  (= nil) */
  return tag[t] == LAM && tag[A[t]] == LAM && tag[A[A[t]]] == VAR && A[A[A[t]]] == 0;
}

static char out[1 << 16];
/* decode a normal form as (s : nil); true = '0', false = '1' (Tromp 2.2) */
static int decode(int t) {
  int n = 0;
  for (;;) {
    if (is_false(t)) { out[n] = 0; return n; }
    if (tag[t] != LAM) return -1;
    int u = A[t];               /* z B R */
    if (tag[u] != APP || tag[A[u]] != APP) return -1;
    int z = A[A[u]], b = B[A[u]], r = B[u];
    if (tag[z] != VAR || A[z] != 0) return -1;
    if (FV[b] != 0 || FV[r] != 0) return -1;
    if (is_true(b)) out[n] = '0';
    else if (is_false(b)) out[n] = '1';
    else return -1;
    if (++n >= (int)sizeof(out) - 1) return -1;
    t = r;
  }
}

static int OFF = 3;

/* reduce code(M) ++ d held in bits[0..len); returns -1 invalid, 1 timeout,
   2 bot, 3 oom, 4 other normal form, 0 string (in out, length *n), *steps */
static int run(int len, int TMAX, int *n, int *steps) {
  nbits = len; pos = 0; top = 0; oom = 0;
  mk(BOT, 0, 0, 0); /* node 0: harmless sentinel */
  int m = parse(0);
  if (m < 0) return -1;
  int lst = mlam(mlam(mvar(0)));      /* nil = false */
  int tt = mlam(mlam(mvar(1))), ff = lst;
  for (int i = len - 1; i >= pos; i--)
    lst = mlam(mapp(mapp(mvar(0), bits[i] ? ff : tt), lst));
  int t = mapp(m, lst), s = 0;
  for (;;) {
    int r = step(t);
    if (oom) return 3;
    if (r == -1) break;
    if (r == -2) return 2;
    if (++s > TMAX) return 1;
    t = r;
  }
  *steps = s;
  *n = decode(t);
  return *n < 0 ? 4 : 0;
}

/* control mode: "blc_enum p<bits> TMAX" runs one program */
static int run_one(const char *p, int TMAX) {
  int len = 0, n, s;
  for (; p[len]; len++) {
    if (len >= (int)sizeof bits) { printf("program longer than %d bits\n", (int)sizeof bits); return 2; }
    bits[len] = p[len] == '1';
  }
  int f = run(len, TMAX, &n, &s);
  if (f) { printf("fate %d\n", f); return 1; }
  printf("%d %d %d %s\n", len, s, n, n <= 200 ? (n ? out : "-") : "(long)");
  printf("overhead %d, beats literal: %s\n", len - n, len <= n + OFF ? "yes" : "no");
  return 0;
}

int main(int argc, char **argv) {
  if (argc == 3 && argv[1][0] == 'p') return run_one(argv[1] + 1, atoi(argv[2]));
  if (argc != 5 && argc != 6) { fprintf(stderr, "usage: blc_enum L TMAX SHARD NSHARDS [OFF]\n"); return 2; }
  if (argc == 6) OFF = atoi(argv[5]);
  int L = atoi(argv[1]), TMAX = atoi(argv[2]), sh = atoi(argv[3]), ns = atoi(argv[4]);
  long cnt_invalid = 0, cnt_string = 0, cnt_other = 0, cnt_timeout = 0, cnt_bot = 0, cnt_oom = 0;
  for (int len = 1; len <= L; len++) {
    unsigned long total = 1UL << len;
    for (unsigned long c = sh; c < total; c += ns) {
      for (int i = 0; i < len; i++) bits[i] = (c >> (len - 1 - i)) & 1;
      int n, st, f = run(len, TMAX, &n, &st);
      if (f == -1) { cnt_invalid++; continue; }
      if (f == 1) { cnt_timeout++; continue; }
      if (f == 2) { cnt_bot++; continue; }
      if (f == 3) { cnt_oom++; continue; }
      if (f == 4) { cnt_other++; continue; }
      cnt_string++;
      if (len > n + OFF) continue; /* OFF = 3: never beats the 1-step literal 0010.x */
      printf("%d %d %s\n", len, st, n ? out : "-");
    }
  }
  fprintf(stderr, "shard %d/%d L=%d TMAX=%d: invalid %ld string %ld other_nf %ld timeout %ld bot %ld oom %ld\n",
          sh, ns, L, TMAX, cnt_invalid, cnt_string, cnt_other, cnt_timeout, cnt_bot, cnt_oom);
  return 0;
}
