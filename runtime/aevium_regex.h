/* Regular expressions for the native target: the engine of every target, parsed here, compiled to a program,
 * run by a machine with a visited table. */
enum { RE_CHAR, RE_ANY, RE_CLASS, RE_BOL, RE_EOL, RE_WORDB, RE_NWORDB, RE_GROUP, RE_ALT, RE_CAT, RE_REP };
typedef struct AvReNode {
  int type, cp, neg, group, min, max, lazy, nranges, nkids;
  int* ranges;               /* class: lo, hi pairs */
  struct AvReNode* a;        /* group / repetition body */
  struct AvReNode** kids;    /* alternatives / sequence */
} AvReNode;
/* A growing row of ints, in collected memory. */
typedef struct { int* v; int64_t n, cap; } AvReVec;
static void av_re_vpush(AvReVec* a, int x) {
  if (a->n == a->cap) {
    int64_t c = a->cap ? a->cap * 2 : 16;
    int* v = av_alloc((size_t)c * sizeof(int));
    if (a->n) memcpy(v, a->v, (size_t)a->n * sizeof(int));
    a->v = v; a->cap = c;
  }
  a->v[a->n++] = x;
}
/* A compiled pattern: the program of runtime/x86/regex.av (4 ints per instruction), its classes. */
typedef struct { AvStr pat; AvReNode* root; int ngroups, icase, dotall, multiline, ok, nmemo, big, steps; AvReVec code, cls, reps; } AvRe;
typedef struct { const char* p; int64_t len, pos; int ngroups, bad; } AvReP;

static int av_re_cp(const char* p, int64_t len, int64_t pos, int64_t* n) {
  unsigned char c = (unsigned char)p[pos];
  int64_t k = c < 0x80 ? 1 : c < 0xE0 ? 2 : c < 0xF0 ? 3 : 4;
  if (pos + k > len) k = 1;
  *n = k;
  if (k == 1) return c;
  if (k == 2) return ((c & 0x1F) << 6) | (p[pos + 1] & 0x3F);
  if (k == 3) return ((c & 0x0F) << 12) | ((p[pos + 1] & 0x3F) << 6) | (p[pos + 2] & 0x3F);
  return ((c & 0x07) << 18) | ((p[pos + 1] & 0x3F) << 12) | ((p[pos + 2] & 0x3F) << 6) | (p[pos + 3] & 0x3F);
}
static AvReNode* av_re_node(int type) { AvReNode* n = av_alloc(sizeof *n); memset(n, 0, sizeof *n); n->type = type; n->group = -1; return n; }
static void av_re_range(AvReNode* n, int lo, int hi) {
  int* r = av_alloc((size_t)(n->nranges + 1) * 2 * sizeof(int));
  if (n->nranges) memcpy(r, n->ranges, (size_t)n->nranges * 2 * sizeof(int));
  r[n->nranges * 2] = lo; r[n->nranges * 2 + 1] = hi; n->ranges = r; n->nranges++;
}
static void av_re_kid(AvReNode* n, AvReNode* k) {
  AvReNode** ks = av_alloc((size_t)(n->nkids + 1) * sizeof(AvReNode*));
  if (n->nkids) memcpy(ks, n->kids, (size_t)n->nkids * sizeof(AvReNode*));
  ks[n->nkids++] = k; n->kids = ks;
}
/* `\d`, `\w`, `\s` and their negations as a class; returns 0 if `e` is not one of them. */
static int av_re_shorthand(AvReNode* n, int e) {
  switch (e) {
    case 'd': case 'D': av_re_range(n, '0', '9'); break;
    case 'w': case 'W': av_re_range(n, '0', '9'); av_re_range(n, 'A', 'Z'); av_re_range(n, 'a', 'z'); av_re_range(n, '_', '_'); break;
    case 's': case 'S': av_re_range(n, 9, 13); av_re_range(n, ' ', ' '); av_re_range(n, 0x85, 0x85); av_re_range(n, 0xA0, 0xA0);
                        av_re_range(n, 0x1680, 0x1680); av_re_range(n, 0x2000, 0x200A); av_re_range(n, 0x2028, 0x2029);
                        av_re_range(n, 0x202F, 0x202F); av_re_range(n, 0x205F, 0x205F); av_re_range(n, 0x3000, 0x3000); break;
    default: return 0;
  }
  return 1;
}
static int av_re_escape_char(int e) {
  switch (e) { case 'n': return '\n'; case 't': return '\t'; case 'r': return '\r'; case 'f': return '\f'; case 'v': return '\v'; case '0': return 0; }
  if ((e >= 'a' && e <= 'z') || (e >= 'A' && e <= 'Z') || (e >= '1' && e <= '9')) return -1; /* unknown escapes and back-references */
  return e;
}
/* An escape whose letter `e` was just read: also `\xHH`, `\uHHHH` and `\u{H...}` (what every target's engine
 * accepts). -1 if it is not valid. */
static int av_re_escape(AvReP* rp, int e) {
  if (e != 'x' && e != 'u') return av_re_escape_char(e);
  int braces = e == 'u' && rp->pos < rp->len && rp->p[rp->pos] == '{';
  int want = e == 'x' ? 2 : 4, v = 0, k = 0;
  if (braces) rp->pos++;
  while (rp->pos < rp->len && (braces ? rp->p[rp->pos] != '}' : k < want)) {
    char c = rp->p[rp->pos];
    int d = (c >= '0' && c <= '9') ? c - '0' : (c >= 'a' && c <= 'f') ? c - 'a' + 10 : (c >= 'A' && c <= 'F') ? c - 'A' + 10 : -1;
    if (d < 0 || k >= 6) return -1;
    v = v * 16 + d; k++; rp->pos++;
  }
  if (braces) { if (rp->pos >= rp->len || k == 0) return -1; rp->pos++; }
  else if (k < want) return -1;
  return v > 0x10FFFF ? -1 : v;
}
static AvReNode* av_re_alt(AvReP* rp, int depth);
static AvReNode* av_re_atom(AvReP* rp, int depth) {
  int64_t n;
  int c = av_re_cp(rp->p, rp->len, rp->pos, &n);
  if (c == '(') {
    rp->pos++;
    AvReNode* g = av_re_node(RE_GROUP);
    if (rp->pos < rp->len && rp->p[rp->pos] == '?') {
      if (rp->pos + 1 < rp->len && rp->p[rp->pos + 1] == ':') rp->pos += 2;
      else if (rp->pos + 1 < rp->len && (rp->p[rp->pos + 1] == '<' || rp->p[rp->pos + 1] == 'P')) {
        /* Named group: `(?<name>...)` / `(?P<name>...)` */
        rp->pos += rp->p[rp->pos + 1] == 'P' ? 2 : 1;
        if (rp->pos >= rp->len || rp->p[rp->pos] != '<' || (rp->pos + 1 < rp->len && (rp->p[rp->pos + 1] == '=' || rp->p[rp->pos + 1] == '!'))) { rp->bad = 1; return g; }
        while (rp->pos < rp->len && rp->p[rp->pos] != '>') rp->pos++;
        if (rp->pos >= rp->len) { rp->bad = 1; return g; }
        rp->pos++;
        g->group = ++rp->ngroups;
      } else { rp->bad = 1; return g; } /* look-around, inline flags in the middle */
    } else g->group = ++rp->ngroups;
    g->a = av_re_alt(rp, depth + 1);
    if (rp->pos >= rp->len || rp->p[rp->pos] != ')') { rp->bad = 1; return g; }
    rp->pos++;
    return g;
  }
  if (c == '[') {
    AvReNode* cl = av_re_node(RE_CLASS);
    rp->pos++;
    if (rp->pos < rp->len && rp->p[rp->pos] == '^') { cl->neg = 1; rp->pos++; }
    int first = 1;
    for (;;) {
      if (rp->pos >= rp->len) { rp->bad = 1; return cl; }
      int lo = av_re_cp(rp->p, rp->len, rp->pos, &n);
      if (lo == ']' && !first) { rp->pos++; break; }
      first = 0;
      rp->pos += n;
      if (lo == '\\') {
        if (rp->pos >= rp->len) { rp->bad = 1; return cl; }
        int e = av_re_cp(rp->p, rp->len, rp->pos, &n);
        rp->pos += n;
        if (e == 'd' || e == 'w' || e == 's') { av_re_shorthand(cl, e); continue; }
        if (e == 'D' || e == 'W' || e == 'S') { rp->bad = 1; return cl; }
        lo = av_re_escape(rp, e);
        if (lo < 0) { rp->bad = 1; return cl; }
      }
      int hi = lo;
      if (rp->pos + 1 < rp->len && rp->p[rp->pos] == '-' && rp->p[rp->pos + 1] != ']') {
        rp->pos++;
        hi = av_re_cp(rp->p, rp->len, rp->pos, &n);
        rp->pos += n;
        if (hi == '\\') {
          if (rp->pos >= rp->len) { rp->bad = 1; return cl; }
          int e2 = av_re_cp(rp->p, rp->len, rp->pos, &n);
          rp->pos += n;
          hi = av_re_escape(rp, e2);
          if (hi < 0) { rp->bad = 1; return cl; }
        }
        if (hi < lo) { rp->bad = 1; return cl; }
      }
      av_re_range(cl, lo, hi);
    }
    return cl;
  }
  rp->pos += n;
  if (c == '.') return av_re_node(RE_ANY);
  if (c == '^') return av_re_node(RE_BOL);
  if (c == '$') return av_re_node(RE_EOL);
  if (c == '\\') {
    if (rp->pos >= rp->len) { rp->bad = 1; return av_re_node(RE_CHAR); }
    int e = av_re_cp(rp->p, rp->len, rp->pos, &n);
    rp->pos += n;
    if (e == 'b') return av_re_node(RE_WORDB);
    if (e == 'B') return av_re_node(RE_NWORDB);
    AvReNode* cl = av_re_node(RE_CLASS);
    if (av_re_shorthand(cl, e)) { cl->neg = (e == 'D' || e == 'W' || e == 'S'); return cl; }
    AvReNode* ch = av_re_node(RE_CHAR);
    ch->cp = av_re_escape(rp, e);
    if (ch->cp < 0) rp->bad = 1;
    return ch;
  }
  if (c == '*' || c == '+' || c == '?' || c == '{' || c == '}' || c == ']') { rp->bad = 1; }
  AvReNode* ch = av_re_node(RE_CHAR);
  ch->cp = c;
  return ch;
}
static AvReNode* av_re_rep(AvReP* rp, int depth) {
  AvReNode* a = av_re_atom(rp, depth);
  int stacked = 0;
  while (!rp->bad && rp->pos < rp->len) {
    char c = rp->p[rp->pos];
    int min, max;
    if (c == '*') { min = 0; max = -1; rp->pos++; }
    else if (c == '+') { min = 1; max = -1; rp->pos++; }
    else if (c == '?') { min = 0; max = 1; rp->pos++; }
    else if (c == '{') {
      int64_t q = rp->pos + 1; int have = 0; min = 0;
      while (q < rp->len && rp->p[q] >= '0' && rp->p[q] <= '9') { min = min * 10 + (rp->p[q] - '0'); q++; have = 1; if (min > 1000) { rp->bad = 1; return a; } }
      if (!have) { rp->bad = 1; return a; }
      max = min;
      if (q < rp->len && rp->p[q] == ',') {
        q++; max = -1;
        if (q < rp->len && rp->p[q] >= '0' && rp->p[q] <= '9') {
          max = 0;
          while (q < rp->len && rp->p[q] >= '0' && rp->p[q] <= '9') { max = max * 10 + (rp->p[q] - '0'); q++; if (max > 1000) { rp->bad = 1; return a; } }
          if (max < min) { rp->bad = 1; return a; }
        }
      }
      if (q >= rp->len || rp->p[q] != '}') { rp->bad = 1; return a; }
      rp->pos = q + 1;
    } else break;
    if (a->type == RE_BOL || a->type == RE_EOL || a->type == RE_WORDB || a->type == RE_NWORDB) { /* repeating an anchor is fine but pointless */ }
    /* Each operator of `a****` is one more level of the recursion below */
    if (++stacked > 100) { rp->bad = 1; return a; }
    AvReNode* r = av_re_node(RE_REP);
    r->a = a; r->min = min; r->max = max;
    if (rp->pos < rp->len && rp->p[rp->pos] == '?') { r->lazy = 1; rp->pos++; }
    a = r;
  }
  return a;
}
static AvReNode* av_re_cat(AvReP* rp, int depth) {
  AvReNode* cat = av_re_node(RE_CAT);
  while (!rp->bad && rp->pos < rp->len && rp->p[rp->pos] != '|' && rp->p[rp->pos] != ')') av_re_kid(cat, av_re_rep(rp, depth));
  return cat;
}
static AvReNode* av_re_alt(AvReP* rp, int depth) {
  if (depth > 200) { rp->bad = 1; return av_re_node(RE_CAT); }
  AvReNode* first = av_re_cat(rp, depth);
  if (rp->bad || rp->pos >= rp->len || rp->p[rp->pos] != '|') return first;
  AvReNode* alt = av_re_node(RE_ALT);
  av_re_kid(alt, first);
  while (!rp->bad && rp->pos < rp->len && rp->p[rp->pos] == '|') { rp->pos++; av_re_kid(alt, av_re_cat(rp, depth)); }
  return alt;
}

/* A choice reached again at the same place fails, so the work stays proportional to the text, and the same
 * groups are reported as in the interpreter. */

static void av_re_sort64(int64_t* v, int64_t n) {
  /* Heap sort: no C library */
  for (int64_t i = n / 2; i-- > 0;) {
    for (int64_t r = i;;) {
      int64_t c = 2 * r + 1;
      if (c >= n) break;
      if (c + 1 < n && v[c + 1] > v[c]) c++;
      if (v[r] >= v[c]) break;
      int64_t t = v[r]; v[r] = v[c]; v[c] = t; r = c;
    }
  }
  for (int64_t e = n; e-- > 1;) {
    int64_t t = v[0]; v[0] = v[e]; v[e] = t;
    for (int64_t r = 0;;) {
      int64_t c = 2 * r + 1;
      if (c >= e) break;
      if (c + 1 < e && v[c + 1] > v[c]) c++;
      if (v[r] >= v[c]) break;
      int64_t t2 = v[r]; v[r] = v[c]; v[c] = t2; r = c;
    }
  }
}
typedef struct { int64_t* v; int64_t n, cap; } AvReVec64;
static void av_re_vpush64(AvReVec64* a, int64_t x) {
  if (a->n == a->cap) {
    int64_t c = a->cap ? a->cap * 2 : 16;
    int64_t* v = av_alloc((size_t)c * sizeof(int64_t));
    if (a->n) memcpy(v, a->v, (size_t)a->n * sizeof(int64_t));
    a->v = v; a->cap = c;
  }
  a->v[a->n++] = x;
}

/* Ignoring case: the case classes of Unicode's simple case folding. */
static const char av_re_folds_text[] = "65:32 1:32*9 1:32,8415 1:32*7 1:32,300 1:32*7 91:743,775 11:32 1:32*4 1:32,8294 1:32*17 2:32 1:32*6 1:7615 32:121 1:1 2:1*23 4:1 2:1*2 3:1 2:1*7 3:1 2:1*22 3:1 2:1*2 3:195 1:210 1:1 2:1 2:206 1:1 2:205 1:205 1:1 3:79 1:202 1:203 1:1 2:205 1:207 1:97 1:211 1:209 1:1 2:163 1:42561 1:211 1:213 1:130 1:214 1:1 2:1*2 2:218 1:1 2:218 3:1 2:218 1:1 2:217 1:217 1:1 2:1 2:219 1:1 4:1 3:56 5:1,2 3:1,2*2 3:1 2:1*7 3:1 2:1*8 3:1,2 3:1 4:1 2:1*19 4:1 2:1*8 8:10795 1:1 3:10792 1:10815*2 1:1 3:69 1:71 1:1 2:1*4 2:10783 1:10780 1:10782 10:42319 5:42315 3:42343 1:42280 1:42308 4:42308 1:10743 1:42305 5:10749 12:10727 5:42307 5:42282 22:42261 1:42258 167:84,116,7289 43:1 2:1 4:1 5:130 1:130*2 2:116 7:38 2:37 1:37*2 2:64 2:63 1:63 1:7235 1:32 1:32,62 1:32*2 1:32,96 1:32*2 1:32,57,92 2:32,86 1:32 2:32 1:32*2 1:32,54 1:32,80 2:31,32 1:32*2 1:32,47 1:32*2 1:32,7549 1:32*2 5:7219 31:8 9:1 2:1*11 4:7 5:1 3:1 6:80 1:80*15 1:32*2 1:32,6254 1:32 1:32,6253 1:32*9 1:32,6244 1:32*2 1:32,6242 1:32,6242,6243 1:32*7 1:32,6236 1:32*5 49:1 2:1,6181 2:1*15 10:1 2:1*26 2:15 1:1 2:1*6 3:1 2:1*47 3:48 1:48*37 2890:7264 1:7264*37 2:7264 6:7264 3:3008 1:3008*42 3:3008 1:3008*2 673:38864 1:38864*79 1:8*6 2195:35266,35267 1:1 240:35332 4:3814 17:35384 114:1 2:1*47 2:1,59 2:1*26 12:1 2:1*47 2:8 1:8*7 9:8 1:8*5 11:8 1:8*7 9:8 1:8*7 9:8 1:8*5 12:8 2:8*3 9:8 1:8*7 9:74 1:74 1:86*4 1:100*2 1:128*2 1:112*2 1:126*2 3:8 1:8*7 9:8 1:8*7 9:8 1:8*7 9:8 1:8 2:9 16:9 13:8 1:8 15:8 1:8 4:7 14:9 319:28 46:16 1:16*15 20:1 819:26 1:26*25 1841:48 1:48*47 49:1 7:1 2:1*2 7:1 3:1 11:1 2:1*49 9:1 2:1 5:1 31054:1 2:1*4 4:1 2:1*16 20:1 2:1*13 136:1 2:1*6 4:1 2:1*30 11:1 2:1 3:1 2:1*4 5:1*2 2:1 2:48 2:1*10 11:928 1:1 2:1*7 5:1 2:1 3:1 4:1 6:1 2:1*2 27:1 21264:1 1052:32 1:32*25 1222:40 1:40*39 137:40 1:40*35 157:39 1:39*10 2:39 1:39*14 2:39 1:39*6 2:39 1:39 1771:64 1:64*50 158:32 1:32*21 2875:32 1:32*31 21889:32 1:32*31 31393:34 1:34*33";
/* keys: every character with other cases, in order; orbit: its case class; at: where each class starts in cps. */
typedef struct { AvReVec keys, orbit, at, cps; int ready; } AvReFolds;
static AV_TLS AvReFolds av_re_folds;
static int av_re_num(const char** s) { int v = 0; while (**s >= '0' && **s <= '9') v = v * 10 + (*(*s)++ - '0'); return v; }
static void av_re_fold_init(void) {
  AvReFolds* f = &av_re_folds;
  if (f->ready) return;
  av_gc_root(f, sizeof *f);
  AvReVec64 pairs = { 0 };
  const char* s = av_re_folds_text;
  int first = 0;
  while (*s) {
    int d = av_re_num(&s), offs[4], no = 0, times = 1;
    if (*s == ':') s++;
    for (;;) { int o = av_re_num(&s); if (no < 4) offs[no++] = o; if (*s != ',') break; s++; }
    if (*s == '*') { s++; times = av_re_num(&s); }
    if (*s == ' ') s++;
    for (int r = 0; r < times; r++) {
      first += d;
      int o = (int)f->at.n;
      av_re_vpush(&f->at, (int)f->cps.n);
      av_re_vpush(&f->cps, first);
      av_re_vpush64(&pairs, (int64_t)first * 4096 + o);
      for (int k = 0; k < no; k++) { av_re_vpush(&f->cps, first + offs[k]); av_re_vpush64(&pairs, (int64_t)(first + offs[k]) * 4096 + o); }
    }
  }
  av_re_vpush(&f->at, (int)f->cps.n);
  av_re_sort64(pairs.v, pairs.n);
  for (int64_t i = 0; i < pairs.n; i++) { av_re_vpush(&f->keys, (int)(pairs.v[i] / 4096)); av_re_vpush(&f->orbit, (int)(pairs.v[i] % 4096)); }
  f->ready = 1;
}
/* The first place in keys whose character is `c` or above. */
static int64_t av_re_fold_from(int c) {
  int64_t lo = 0, hi = av_re_folds.keys.n;
  while (lo < hi) { int64_t mid = (lo + hi) / 2; if (av_re_folds.keys.v[mid] < c) lo = mid + 1; else hi = mid; }
  return lo;
}
/* One character for all the cases of `c` (the lowest of them). */
static int av_re_canon(int c) {
  if (c < 128) return (c >= 'a' && c <= 'z') ? c - 32 : c;
  int64_t k = av_re_fold_from(c);
  if (k < av_re_folds.keys.n && av_re_folds.keys.v[k] == c) return av_re_folds.cps.v[av_re_folds.at.v[av_re_folds.orbit.v[k]]];
  return c;
}

/* The program: 4 ints per instruction, the operation and up to 3 operands. */
enum { REO_CHAR = 1, REO_CHARI = 2, REO_ANY = 3, REO_CLASS = 4, REO_BOL = 5, REO_EOL = 6, REO_WORDB = 7, REO_NWORDB = 8,
       REO_SAVE = 9, REO_SPLIT = 10, REO_JMP = 12, REO_STAR = 13, REO_MATCH = 14 };
/* CHAR x: a code point; CHARI x: `av_re_canon` of it; CLASS x: its place in `cls`; SAVE x: a capture. */
static int av_re_here(AvRe* re) { return (int)(re->code.n / 4); }
static int av_re_emit(AvRe* re, int op, int x, int y, int z) {
  int at = av_re_here(re);
  av_re_vpush(&re->code, op); av_re_vpush(&re->code, x); av_re_vpush(&re->code, y); av_re_vpush(&re->code, z);
  if (at > 1000000) re->big = 1;
  return at;
}
static void av_re_patch(AvRe* re, int at, int slot, int v) { re->code.v[at * 4 + slot] = v; }
/* A choice: `a` first, then `b` (the other way round when lazy). */
static void av_re_fork(AvRe* re, int at, int a, int b, int lazy) {
  av_re_patch(re, at, 1, lazy ? b : a);
  av_re_patch(re, at, 2, lazy ? a : b);
}
static int av_re_memo(AvRe* re, int n) { int at = re->nmemo; re->nmemo += n; return at; }
static int av_re_can_be_empty(AvReNode* n) {
  switch (n->type) {
    case RE_CHAR: case RE_ANY: case RE_CLASS: return 0;
    case RE_GROUP: return av_re_can_be_empty(n->a);
    case RE_CAT: for (int i = 0; i < n->nkids; i++) if (!av_re_can_be_empty(n->kids[i])) return 0; return 1;
    case RE_ALT: for (int i = 0; i < n->nkids; i++) if (av_re_can_be_empty(n->kids[i])) return 1; return 0;
    case RE_REP: return n->min == 0 || av_re_can_be_empty(n->a);
    default: return 1;
  }
}
/* A class as ordered, merged ranges (with every case of its characters when ignoring case). */
static void av_re_class_gen(AvRe* re, AvReNode* n) {
  AvReVec64 items = { 0 };
  for (int i = 0; i < n->nranges; i++) {
    int lo = n->ranges[i * 2], hi = n->ranges[i * 2 + 1];
    av_re_vpush64(&items, (int64_t)lo * 2097152 + hi);
    if (re->icase) {
      av_re_fold_init();
      for (int64_t k = av_re_fold_from(lo); k < av_re_folds.keys.n && av_re_folds.keys.v[k] <= hi; k++) {
        int o = av_re_folds.orbit.v[k];
        for (int j = av_re_folds.at.v[o]; j < av_re_folds.at.v[o + 1]; j++) { int64_t c = av_re_folds.cps.v[j]; av_re_vpush64(&items, c * 2097152 + c); }
      }
    }
  }
  av_re_sort64(items.v, items.n);
  int off = (int)re->cls.n, count = 0;
  av_re_vpush(&re->cls, n->neg ? 1 : 0);
  av_re_vpush(&re->cls, 0);
  for (int64_t i = 0; i < items.n; i++) {
    int lo = (int)(items.v[i] / 2097152), hi = (int)(items.v[i] % 2097152);
    int64_t last = re->cls.n - 1;
    if (count > 0 && lo <= re->cls.v[last] + 1) { if (hi > re->cls.v[last]) re->cls.v[last] = hi; }
    else { av_re_vpush(&re->cls, lo); av_re_vpush(&re->cls, hi); count++; }
  }
  re->cls.v[off + 1] = count;
  av_re_emit(re, REO_CLASS, off, 0, 0);
}
static void av_re_rep_gen(AvRe* re, AvReNode* n);
static void av_re_gen(AvRe* re, AvReNode* n) {
  /* The steps: parts that emit nothing take time too */
  if (++re->steps > 10000000) re->big = 1;
  if (re->big) return;
  switch (n->type) {
    case RE_CHAR:
      if (re->icase) { av_re_fold_init(); av_re_emit(re, REO_CHARI, av_re_canon(n->cp), 0, 0); }
      else av_re_emit(re, REO_CHAR, n->cp, 0, 0);
      break;
    case RE_ANY: av_re_emit(re, REO_ANY, 0, 0, 0); break;
    case RE_CLASS: av_re_class_gen(re, n); break;
    case RE_BOL: av_re_emit(re, REO_BOL, 0, 0, 0); break;
    case RE_EOL: av_re_emit(re, REO_EOL, 0, 0, 0); break;
    case RE_WORDB: av_re_emit(re, REO_WORDB, 0, 0, 0); break;
    case RE_NWORDB: av_re_emit(re, REO_NWORDB, 0, 0, 0); break;
    case RE_GROUP:
      if (n->group < 0) { av_re_gen(re, n->a); break; }
      /* Groups inside `{0}` are never made: `groups` reports up to the highest one that is. */
      if (n->group > re->ngroups) re->ngroups = n->group;
      av_re_emit(re, REO_SAVE, n->group * 2, 0, 0);
      av_re_gen(re, n->a);
      av_re_emit(re, REO_SAVE, n->group * 2 + 1, 0, 0);
      break;
    case RE_CAT: for (int i = 0; i < n->nkids; i++) av_re_gen(re, n->kids[i]); break;
    case RE_ALT: {
      int last = n->nkids - 1;
      int* jumps = av_alloc((size_t)(last + 1) * sizeof(int));
      for (int i = 0; i < last; i++) {
        int split = av_re_emit(re, REO_SPLIT, 0, 0, av_re_memo(re, 1));
        av_re_gen(re, n->kids[i]);
        jumps[i] = av_re_emit(re, REO_JMP, 0, 0, 0);
        av_re_fork(re, split, split + 1, av_re_here(re), 0);
      }
      av_re_gen(re, n->kids[last]);
      for (int i = 0; i < last; i++) av_re_patch(re, jumps[i], 1, av_re_here(re));
      break;
    }
    default: av_re_rep_gen(re, n);
  }
}
static void av_re_rep_gen(AvRe* re, AvReNode* n) {
  AvReNode* body = n->a;
  int min = n->min, max = n->max, lazy = n->lazy;
  if (body->type == RE_CHAR || body->type == RE_ANY || body->type == RE_CLASS) {
    /* One character at a time: one instruction, which keeps the choices the interpreter's engine has. */
    int id = (int)(re->reps.n / 3);
    av_re_vpush(&re->reps, min); av_re_vpush(&re->reps, max); av_re_vpush(&re->reps, lazy ? 1 : 0);
    av_re_emit(re, REO_STAR, id, 0, av_re_memo(re, max >= 0 ? max - min : 1));
    av_re_gen(re, body);
    return;
  }
  if (max < 0) {
    if (min == 0 && !av_re_can_be_empty(body)) {
      /* X*: a choice that comes back to itself */
      int s = av_re_emit(re, REO_SPLIT, 0, 0, av_re_memo(re, 1));
      av_re_gen(re, body);
      av_re_emit(re, REO_JMP, s, 0, 0);
      av_re_fork(re, s, s + 1, av_re_here(re), lazy);
    } else if (min == 0) {
      /* X* where x can match nothing: (x+)? */
      int q = av_re_emit(re, REO_SPLIT, 0, 0, av_re_memo(re, 1));
      int b = av_re_here(re);
      av_re_gen(re, body);
      int s = av_re_emit(re, REO_SPLIT, 0, 0, av_re_memo(re, 1));
      av_re_fork(re, q, b, av_re_here(re), lazy);
      av_re_fork(re, s, b, av_re_here(re), lazy);
    } else {
      /* x{n,}: n - 1 times x, then x+ */
      for (int i = 1; i < min && !re->big; i++) { int h = av_re_here(re); av_re_gen(re, body); if (av_re_here(re) == h) break; }
      int b = av_re_here(re);
      av_re_gen(re, body);
      int s = av_re_emit(re, REO_SPLIT, 0, 0, av_re_memo(re, 1));
      av_re_fork(re, s, b, av_re_here(re), lazy);
    }
    return;
  }
  /* x{n,m}: n times x, then m - n nested optional ones */
  int i = 0;
  /* A part that emits nothing, such as `(?:)`, once: `(?:){1000}{1000}{1000}` took seconds */
  for (; i < min && !re->big; i++) { int h = av_re_here(re); av_re_gen(re, body); if (av_re_here(re) == h) i = min - 1; }
  AvReVec splits = { 0 };
  for (; i < max && !re->big; i++) { av_re_vpush(&splits, av_re_emit(re, REO_SPLIT, 0, 0, av_re_memo(re, 1))); av_re_gen(re, body); }
  int end = av_re_here(re);
  for (int64_t k = 0; k < splits.n; k++) av_re_fork(re, splits.v[k], splits.v[k] + 1, end, lazy);
}

#define AV_RE_CACHE 16
static AV_TLS AvRe av_re_cache[AV_RE_CACHE];
static AV_TLS int av_re_cached = 0, av_re_next = 0;
static AvRe* av_re_compile(AvStr pat) {
  static AV_TLS int rooted = 0;
  if (!rooted) { rooted = 1; av_gc_root(av_re_cache, sizeof av_re_cache); }
  for (int i = 0; i < av_re_cached; i++) if (av_str_eq(av_re_cache[i].pat, pat)) return &av_re_cache[i];
  AvRe re; memset(&re, 0, sizeof re);
  re.pat = av_copy(pat.p, pat.len);
  AvReP rp = { pat.p, pat.len, 0, 0, 0 };
  /* Leading flags: (?i), (?s), (?m), or combinations like (?im) */
  if (pat.len >= 4 && pat.p[0] == '(' && pat.p[1] == '?') {
    int64_t q = 2; int ok = 0;
    while (q < pat.len && (pat.p[q] == 'i' || pat.p[q] == 's' || pat.p[q] == 'm')) q++;
    if (q > 2 && q < pat.len && pat.p[q] == ')') ok = 1;
    if (ok) {
      for (int64_t k = 2; k < q; k++) { if (pat.p[k] == 'i') re.icase = 1; if (pat.p[k] == 's') re.dotall = 1; if (pat.p[k] == 'm') re.multiline = 1; }
      rp.pos = q + 1;
    }
  }
  re.root = av_re_alt(&rp, 0);
  re.ok = !rp.bad && rp.pos == rp.len;
  if (re.ok) {
    av_re_gen(&re, re.root);
    av_re_emit(&re, REO_MATCH, 0, 0, 0);
    /* The interpreter's engine refuses such a pattern as too big */
    if (re.big) re.ok = 0;
  }
  if (!re.ok) av_panic_str(av_cat(3, (AvStr[]){ AV_S("invalid regular expression `"), pat, AV_S("`") }));
  int slot = av_re_cached < AV_RE_CACHE ? av_re_cached++ : (av_re_next++ % AV_RE_CACHE);
  av_re_cache[slot] = re;
  return &av_re_cache[slot];
}

/* Matching: a backtracking machine with its own stack (4 words per entry). */
typedef struct {
  AvRe* re; const char* p; int64_t len, end;
  int64_t* caps;                  /* 2 per group (0: the whole match); -1 = not set */
  int64_t* bt; int64_t sp, btcap; /* the backtracking stack */
  int wpp, shift;                 /* words per text position in a page; a page holds 2^shift positions */
  uint32_t** pages; int64_t npages, pagecap;
  int64_t* page_of;               /* per page of the text: the one in `pages` that holds it, or -1 */
  int64_t* freep; int64_t nfree;  /* pages to use again */
  int64_t low;                    /* pages of the text below this one are given back */
  uint32_t gen;                   /* this search */
} AvReM;
static AvReM* av_re_machine(AvRe* re, AvStr s) {
  AvReM* m = av_alloc(sizeof *m); memset(m, 0, sizeof *m);
  m->re = re; m->p = s.p; m->len = s.len;
  m->caps = av_alloc((size_t)(re->ngroups + 1) * 2 * sizeof(int64_t));
  for (int i = 0; i < (re->ngroups + 1) * 2; i++) m->caps[i] = -1;
  m->wpp = (re->nmemo + 31) / 32 + 1;
  /* A page: 64 text positions, fewer when that would take more than 8192 words */
  m->shift = 6;
  while (m->shift > 0 && ((int64_t)1 << m->shift) * m->wpp > 8192) m->shift--;
  if (re->nmemo > 0) {
    int64_t n = (s.len >> m->shift) + 1;
    m->page_of = av_alloc((size_t)n * sizeof(int64_t));
    m->freep = av_alloc((size_t)n * sizeof(int64_t));
    for (int64_t i = 0; i < n; i++) m->page_of[i] = -1;
  }
  return m;
}
static void av_re_bpush(AvReM* m, int64_t t, int64_t a, int64_t b, int64_t c) {
  if (m->sp + 4 > m->btcap) {
    int64_t cap = m->btcap ? m->btcap * 2 : 256;
    int64_t* v = av_alloc((size_t)cap * sizeof(int64_t));
    if (m->sp) memcpy(v, m->bt, (size_t)m->sp * sizeof(int64_t));
    m->bt = v; m->btcap = cap;
  }
  m->bt[m->sp] = t; m->bt[m->sp + 1] = a; m->bt[m->sp + 2] = b; m->bt[m->sp + 3] = c;
  m->sp += 4;
}
/* Whether place `id` of the program was already reached at `pos` in this search (and notes it). */
static int av_re_seen(AvReM* m, int id, int64_t pos) {
  int64_t pi = pos >> m->shift, slot = m->page_of[pi];
  int64_t words = ((int64_t)m->wpp) << m->shift;
  if (slot < 0) {
    if (m->nfree > 0) slot = m->freep[--m->nfree];
    else {
      if (m->npages == m->pagecap) {
        int64_t cap = m->pagecap ? m->pagecap * 2 : 8;
        uint32_t** v = av_alloc((size_t)cap * sizeof(uint32_t*));
        if (m->npages) memcpy(v, m->pages, (size_t)m->npages * sizeof(uint32_t*));
        m->pages = v; m->pagecap = cap;
      }
      uint32_t* page = av_alloc((size_t)words * sizeof(uint32_t));
      memset(page, 0, (size_t)words * sizeof(uint32_t));
      slot = m->npages;
      m->pages[m->npages++] = page;
    }
    m->page_of[pi] = slot;
  }
  uint32_t* page = m->pages[slot];
  int64_t base = (pos & (((int64_t)1 << m->shift) - 1)) * m->wpp;
  if (page[base] != m->gen) {
    page[base] = m->gen;
    for (int k = 1; k < m->wpp; k++) page[base + k] = 0;
  }
  int64_t at = base + 1 + (id >> 5);
  uint32_t bit = (uint32_t)1 << (id & 31);
  if (page[at] & bit) return 1;
  page[at] |= bit;
  return 0;
}
static int av_re_in_cls(const int* cls, int off, int c) {
  int n = cls[off + 1], hit = 0;
  for (int i = 0; i < n; i++) {
    int at = off + 2 + i * 2;
    if (c < cls[at]) break;
    if (c <= cls[at + 1]) { hit = 1; break; }
  }
  return cls[off] == 1 ? !hit : hit;
}
/* How many bytes the one-character instruction `op x` matches at `pos` (0: no match). */
static int64_t av_re_one(AvReM* m, int op, int x, int64_t pos) {
  if (pos >= m->len) return 0;
  int64_t w = 1;
  int c = (unsigned char)m->p[pos];
  if (c >= 0x80) c = av_re_cp(m->p, m->len, pos, &w);
  if (op == REO_CHAR) return c == x ? w : 0;
  if (op == REO_CHARI) return av_re_canon(c) == x ? w : 0;
  if (op == REO_ANY) return c == '\n' && !m->re->dotall ? 0 : w;
  return av_re_in_cls(m->re->cls.v, x, c) ? w : 0;
}
static int av_re_word(AvReM* m, int64_t pos) {
  if (pos < 0 || pos >= m->len) return 0;
  unsigned char c = (unsigned char)m->p[pos];
  return (c >= '0' && c <= '9') || (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || c == '_';
}
/* Whether a one-character repetition at `pc` that took `count` characters may go on at `q`. */
static int av_re_star_at(AvReM* m, int pc, int count, int64_t q) {
  const int* code = m->re->code.v;
  int r = code[pc * 4 + 1] * 3, min = m->re->reps.v[r], max = m->re->reps.v[r + 1];
  if (max < 0) return !av_re_seen(m, code[pc * 4 + 3], q);
  if (count >= max) return 1;
  return !av_re_seen(m, code[pc * 4 + 3] + count - min, q);
}
/* Runs the program at `start`; on success `m->end` is where the match ends. */
static int av_re_run(AvReM* m, int64_t start) {
  const int* code = m->re->code.v;
  const int* reps = m->re->reps.v;
  int pc = 0;
  int64_t pos = start;
  m->sp = 0;
  for (;;) {
    int at = pc * 4, op = code[at], ok = 1;
    if (op <= REO_CLASS) {
      int64_t w = av_re_one(m, op, code[at + 1], pos);
      if (w == 0) ok = 0; else { pos += w; pc++; }
    } else if (op == REO_SAVE) {
      int s = code[at + 1];
      av_re_bpush(m, 1, s, m->caps[s], 0);
      m->caps[s] = pos;
      pc++;
    } else if (op == REO_SPLIT) {
      if (av_re_seen(m, code[at + 3], pos)) ok = 0;
      else { av_re_bpush(m, 0, code[at + 2], pos, 0); pc = code[at + 1]; }
    } else if (op == REO_JMP) {
      pc = code[at + 1];
    } else if (op == REO_STAR) {
      int id = code[at + 1], min = reps[id * 3], max = reps[id * 3 + 1], mop = code[at + 4], mx = code[at + 5], count = 0;
      int64_t q = pos, w = 1;
      while (count < min && w > 0) { w = av_re_one(m, mop, mx, q); if (w > 0) { q += w; count++; } }
      if (count < min || !av_re_star_at(m, pc, count, q)) ok = 0;
      else if (reps[id * 3 + 2] == 0) {
        /* greedy: as many as it can, then give back one at a time (tag 4) */
        int64_t low = q;
        while (max < 0 || count < max) {
          w = av_re_one(m, mop, mx, q);
          if (w == 0 || !av_re_star_at(m, pc, count + 1, q + w)) break;
          q += w; count++;
        }
        if (q > low) av_re_bpush(m, 4, pc, low, q);
        pos = q; pc += 2;
      } else {
        /* lazy: as few as it can, then take one more at a time (tag 5) */
        if (max < 0 || count < max) av_re_bpush(m, 5, pc, q, count);
        pos = q; pc += 2;
      }
    } else if (op == REO_BOL) {
      if (pos == 0 || (m->re->multiline && m->p[pos - 1] == '\n')) pc++; else ok = 0;
    } else if (op == REO_EOL) {
      if (pos == m->len || (m->re->multiline && m->p[pos] == '\n')) pc++; else ok = 0;
    } else if (op == REO_WORDB) {
      if (av_re_word(m, pos - 1) != av_re_word(m, pos)) pc++; else ok = 0;
    } else if (op == REO_NWORDB) {
      if (av_re_word(m, pos - 1) == av_re_word(m, pos)) pc++; else ok = 0;
    } else { /* REO_MATCH */
      m->end = pos;
      return 1;
    }
    while (!ok) {
      /* Back to the last choice, undoing what was recorded after it */
      if (m->sp == 0) return 0;
      m->sp -= 4;
      int64_t t = m->bt[m->sp], a = m->bt[m->sp + 1], b = m->bt[m->sp + 2], c = m->bt[m->sp + 3];
      if (t == 0) { pc = (int)a; pos = b; ok = 1; }
      else if (t == 1) m->caps[a] = b;
      else if (t == 4) {
        /* A greedy one-character repetition at `a` that took the text from `b` to `c` gives back a character */
        int64_t q = c - 1;
        while (q > b && ((unsigned char)m->p[q] & 0xC0) == 0x80) q--;
        if (q > b) { m->bt[m->sp + 3] = q; m->sp += 4; }
        pc = (int)a + 2; pos = q; ok = 1;
      } else if (t == 5) {
        /* A lazy one-character repetition at `a` that took `c` characters up to `b` takes one more */
        int64_t w = av_re_one(m, code[a * 4 + 4], code[a * 4 + 5], b);
        if (w > 0 && av_re_star_at(m, (int)a, (int)c + 1, b + w)) {
          int max = reps[code[a * 4 + 1] * 3 + 1];
          if (max < 0 || c + 1 < max) { m->bt[m->sp + 2] = b + w; m->bt[m->sp + 3] = c + 1; m->sp += 4; }
          pc = (int)a + 2; pos = b + w; ok = 1;
        }
      }
    }
  }
}
/* The leftmost match starting at or after `from`: `m->caps` holds it and its groups. */
static int av_re_search(AvReM* m, int64_t from) {
  AvRe* re = m->re;
  for (int i = 0; i < (re->ngroups + 1) * 2; i++) m->caps[i] = -1;
  m->gen++;
  /* Pages of text positions this search does not reach can be used again */
  if (m->page_of) {
    while (m->low < (from >> m->shift)) {
      if (m->page_of[m->low] >= 0) { m->freep[m->nfree++] = m->page_of[m->low]; m->page_of[m->low] = -1; }
      m->low++;
    }
  }
  const int* code = re->code.v;
  int anchored = code[0] == REO_BOL && !re->multiline;
  /* The character every match starts with (after groups opening), tested first because it is cheaper than a run. */
  int lead = 0;
  while (code[lead * 4] == REO_SAVE) lead++;
  int lop = code[lead * 4], lx = code[lead * 4 + 1];
  if (lop == REO_STAR && re->reps.v[lx * 3] > 0) { lop = code[lead * 4 + 4]; lx = code[lead * 4 + 5]; }
  int first = lop == REO_CHAR && lx < 0x80 ? lx : -1;
  int lead_one = lop <= REO_CLASS;
  for (int64_t start = from; start <= m->len;) {
    if (anchored && start > 0) return 0;
    if (first >= 0) {
      while (start < m->len && (unsigned char)m->p[start] != first) start++;
      if (start >= m->len) return 0;
    } else if (lead_one) {
      while (start < m->len && av_re_one(m, lop, lx, start) == 0) start += av_u8len((unsigned char)m->p[start]);
      if (start >= m->len) return 0;
    }
    if (av_re_run(m, start)) { m->caps[0] = start; m->caps[1] = m->end; return 1; }
    if (start >= m->len) return 0;
    start += av_u8len((unsigned char)m->p[start]);
  }
  return 0;
}
/* Next match for iteration: an empty match right where the previous match ended is skipped. */
static int av_re_next_match(AvReM* m, int64_t* from, int64_t* last_end) {
  while (*from <= m->len) {
    if (!av_re_search(m, *from)) return 0;
    int64_t a = m->caps[0], b = m->caps[1];
    if (a == b) {
      *from = b < m->len ? b + av_u8len((unsigned char)m->p[b]) : m->len + 1;
      if (a == *last_end) continue;
    } else *from = b;
    *last_end = b;
    return 1;
  }
  return 0;
}
static bool av_re_test(AvStr pat, AvStr s) { AvRe* re = av_re_compile(pat); return av_re_search(av_re_machine(re, s), 0) != 0; }
static AvStr* av_re_find(AvStr pat, AvStr s) {
  AvRe* re = av_re_compile(pat); AvReM* mm = av_re_machine(re, s); int64_t* caps = mm->caps;
  if (!av_re_search(mm, 0)) return NULL;
  AvStr* out = av_alloc(sizeof(AvStr)); *out = av_copy(s.p + caps[0], caps[1] - caps[0]); return out;
}
static AvArr* av_re_find_all(AvStr pat, AvStr s) {
  AvRe* re = av_re_compile(pat); AvReM* mm = av_re_machine(re, s); int64_t* caps = mm->caps;
  AvArr* out = av_arr_lit(sizeof(AvStr), 0, NULL);
  int64_t from = 0, last = -1;
  while (av_re_next_match(mm, &from, &last)) { AvStr m = av_copy(s.p + caps[0], caps[1] - caps[0]); av_arr_push(out, &m); }
  return out;
}
static AvArr* av_re_groups(AvStr pat, AvStr s) {
  AvRe* re = av_re_compile(pat); AvReM* mm = av_re_machine(re, s); int64_t* caps = mm->caps;
  if (!av_re_search(mm, 0)) return NULL;
  AvArr* out = av_arr_lit(sizeof(AvStr), 0, NULL);
  for (int g = 0; g <= re->ngroups; g++) {
    AvStr m = caps[g * 2] < 0 ? AV_S("") : av_copy(s.p + caps[g * 2], caps[g * 2 + 1] - caps[g * 2]);
    av_arr_push(out, &m);
  }
  return out;
}
static AvStr av_re_replace(AvStr pat, AvStr s, AvStr rep) {
  AvRe* re = av_re_compile(pat); AvReM* mm = av_re_machine(re, s); int64_t* caps = mm->caps;
  AvBuf b = { 0 };
  int64_t from = 0, last = -1, copied = 0;
  while (av_re_next_match(mm, &from, &last)) {
    av_buf_add(&b, (AvStr){ s.p + copied, caps[0] - copied });
    for (int64_t i = 0; i < rep.len; i++) {
      if (rep.p[i] == '$' && i + 1 < rep.len && rep.p[i + 1] == '$') { av_buf_add(&b, AV_S("$")); i++; continue; }
      if (rep.p[i] == '$' && i + 1 < rep.len && rep.p[i + 1] >= '0' && rep.p[i + 1] <= '9') {
        int g = rep.p[i + 1] - '0'; i++;
        if (i + 1 < rep.len && rep.p[i + 1] >= '0' && rep.p[i + 1] <= '9') { g = g * 10 + (rep.p[i + 1] - '0'); i++; }
        if (g <= re->ngroups && caps[g * 2] >= 0) av_buf_add(&b, (AvStr){ s.p + caps[g * 2], caps[g * 2 + 1] - caps[g * 2] });
        continue;
      }
      av_buf_add(&b, (AvStr){ rep.p + i, 1 });
    }
    copied = caps[1];
  }
  av_buf_add(&b, (AvStr){ s.p + copied, s.len - copied });
  AvStr out = av_buf_str(&b);
  return av_copy(out.p, out.len);
}
static AvArr* av_re_split(AvStr pat, AvStr s) {
  AvRe* re = av_re_compile(pat); AvReM* mm = av_re_machine(re, s); int64_t* caps = mm->caps;
  AvArr* out = av_arr_lit(sizeof(AvStr), 0, NULL);
  int64_t from = 0, last = -1, copied = 0;
  while (av_re_next_match(mm, &from, &last)) {
    AvStr part = av_copy(s.p + copied, caps[0] - copied); av_arr_push(out, &part);
    copied = caps[1];
  }
  AvStr tail = av_copy(s.p + copied, s.len - copied); av_arr_push(out, &tail);
  return out;
}
