/* Aevium native runtime (included into generated C). Generated code defines av_file_paths[] / av_file_names[]
 * and the places of the program, `AvSite` av_sites[] (index 0: no place), before including this. */
#ifndef AEVIUM_FREESTANDING
#ifndef _WIN32
#define _POSIX_C_SOURCE 200809L /* nanosleep, S_IFDIR, ... under -std=c11 */
#define _DEFAULT_SOURCE
#ifdef __APPLE__
#define _DARWIN_C_SOURCE /* macOS hides IP_ADD_MEMBERSHIP, MAP_ANON ... under _POSIX_C_SOURCE without it */
#endif
#endif
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>
#include <math.h>
#ifdef _WIN32
#include <io.h>
#include <fcntl.h>
#include <locale.h>
#define av_isatty(fd) _isatty(fd)
__declspec(dllimport) int __stdcall SetConsoleOutputCP(unsigned int);
__declspec(dllimport) void* __stdcall GetStdHandle(unsigned long);
__declspec(dllimport) int __stdcall GetConsoleMode(void*, unsigned long*);
__declspec(dllimport) int __stdcall SetConsoleMode(void*, unsigned long);
#else
#include <unistd.h>
#define av_isatty(fd) isatty(fd)
#endif
#endif /* !AEVIUM_FREESTANDING */
/* The handler `mem.interrupt_entry`'s code calls: always the System V convention on x86-64. */
#if defined(__x86_64__) && (defined(__GNUC__) || defined(__clang__))
#define AV_IH_ABI __attribute__((sysv_abi))
#else
#define AV_IH_ABI
#endif

typedef struct { const char* p; int64_t len; } AvStr;
typedef struct { char* data; int64_t len, cap, esz; } AvArr;
/* A call frame (`AV_ENTER`): where the function is, as an index into the program's `av_sites` table. */
typedef struct AvFrame { int at; struct AvFrame* prev; } AvFrame;

#define AV_S(lit) ((AvStr){ (lit), (int64_t)(sizeof(lit) - 1) })

/* Tasks (aevium_tasks.h): with AV_TASKS what a task owns is per thread (AV_TLS); output, channels
 * (locked) and av_sx_gen (AV_SX_BUMP, atomic) are shared. */
#ifdef AV_TASKS
#if defined(_MSC_VER)
#define AV_TLS __declspec(thread)
long _InterlockedIncrement(long volatile*); __pragma(intrinsic(_InterlockedIncrement))
#define AV_SX_BUMP() _InterlockedIncrement((long volatile*)&av_sx_gen)
#else
#define AV_TLS __thread
#define AV_SX_BUMP() __atomic_add_fetch(&av_sx_gen, 1, __ATOMIC_SEQ_CST)
#endif
#ifdef _WIN32
/* The few Windows functions used are declared here instead of including <windows.h>. */
typedef struct { void* p; } AvMutex;
typedef struct { void* p; } AvCond;
__declspec(dllimport) void __stdcall AcquireSRWLockExclusive(AvMutex*);
__declspec(dllimport) void __stdcall ReleaseSRWLockExclusive(AvMutex*);
__declspec(dllimport) int __stdcall SleepConditionVariableSRW(AvCond*, AvMutex*, unsigned long, unsigned long);
__declspec(dllimport) void __stdcall WakeConditionVariable(AvCond*);
__declspec(dllimport) void __stdcall WakeAllConditionVariable(AvCond*);
static void av_mutex_lock(AvMutex* m) { AcquireSRWLockExclusive(m); }
static void av_mutex_unlock(AvMutex* m) { ReleaseSRWLockExclusive(m); }
#define AV_MUTEX_INIT { NULL }
#else
#include <pthread.h>
typedef pthread_mutex_t AvMutex;
typedef pthread_cond_t AvCond;
static void av_mutex_lock(AvMutex* m) { pthread_mutex_lock(m); }
static void av_mutex_unlock(AvMutex* m) { pthread_mutex_unlock(m); }
#define AV_MUTEX_INIT PTHREAD_MUTEX_INITIALIZER
#endif
static AvMutex av_out_mutex = AV_MUTEX_INIT;
#define AV_OUT_LOCK() av_mutex_lock(&av_out_mutex)
#define AV_OUT_UNLOCK() av_mutex_unlock(&av_out_mutex)
/* Called by the collector for a block made by `av_alloc_fin` that is no longer used. */
static void av_task_fin(void* p);
/* Called when an error is raised: gives up a copy for another task that was being made. */
static void av_msg_abort(void);
#else
#define AV_TLS
#define AV_SX_BUMP() (av_sx_gen++)
#define AV_OUT_LOCK() ((void)0)
#define AV_OUT_UNLOCK() ((void)0)
#endif

/* What several tasks share: the C library's table of variables, the children (process.spawn), standard input. */
#ifdef AV_TASKS
static AvMutex av_env_mutex = AV_MUTEX_INIT, av_kid_mutex = AV_MUTEX_INIT, av_in_mutex = AV_MUTEX_INIT;
#define AV_LOCK(m) av_mutex_lock(&m)
#define AV_UNLOCK(m) av_mutex_unlock(&m)
#else
#define AV_LOCK(m) ((void)0)
#define AV_UNLOCK(m) ((void)0)
#endif

#ifndef AV_RT_LOCK
#define AV_RT_LOCK() ((void)0)
#define AV_RT_UNLOCK() ((void)0)
#endif
#ifdef AV_SMP
/* x86-64 kernels (see "several processors" in aevium_free.h): what belongs to the code that runs. */
typedef struct AvHandler AvHandler;
typedef struct AvStack {
  char* lo; char* hi; char* mark; AvFrame* top; int depth; AvHandler* handler; jmp_buf regs; int live, first;
  AvStr fail_msg; void* thrown; int passing_on; char* app_p; int64_t app_used, app_cap; struct AvStack* next;
} AvStack;
static AvStack av_ctx0 = { .live = 1, .first = 1 }; /* the stack the program started on */
static AvStack* av_ctx_cur = &av_ctx0;
static inline AvStack* av_ctx(void) {
  if (__builtin_expect(av_smp_on, 0)) { AvStack* c; __asm__ volatile("movq %%gs:0, %0" : "=r"(c)); return c; }
  return av_ctx_cur;
}
#define av_top (av_ctx()->top)
#define av_depth (av_ctx()->depth)
#define av_handler (av_ctx()->handler)
#define av_fail_msg (av_ctx()->fail_msg)
#define av_thrown (av_ctx()->thrown)
#define av_passing_on (av_ctx()->passing_on)
#define av_app_p (av_ctx()->app_p)
#define av_app_used (av_ctx()->app_used)
#define av_app_cap (av_ctx()->app_cap)
#else
static AV_TLS AvFrame* av_top = NULL;
static AV_TLS int av_depth = 0;
#endif

/* Memory: a conservative mark-and-sweep garbage collector. Every block comes from av_alloc. */
#ifndef AEVIUM_FREESTANDING
#ifdef __wasi__
#define AV_NO_GC 1
/* Nothing can jump out of nested calls here. The compiler refuses `try` for this target (E0926), so no
 * handler is ever installed and these are never reached. */
#define AV_NO_UNWIND 1
typedef int jmp_buf[1];
#define setjmp(env) 0
#define longjmp(env, value) abort()
#else
#include <setjmp.h>
#endif
#endif /* !AEVIUM_FREESTANDING */
#if defined(_MSC_VER)
#define AV_NOINLINE __declspec(noinline)
#define AV_INLINE __forceinline
#define AV_COLD
#else
#define AV_NOINLINE __attribute__((noinline))
#define AV_INLINE inline __attribute__((always_inline))
#define AV_COLD __attribute__((cold))
#endif
/* `fin`: the block is a handle of a channel or a task, see `av_alloc_fin`; `noptr`: the block holds no
 * pointers, so it is marked but never scanned, see `av_alloc_raw`. */
typedef struct { char* p; size_t n; unsigned char mark, fin, noptr, chk; } AvGcEnt;
typedef struct { void* p; size_t n; } AvGcRoot;
#if !defined(AEVIUM_FREESTANDING) && !defined(AV_NO_GC)
#define AV_PAGES 1
#endif
#ifndef AEVIUM_FREESTANDING
/* Raised when blocks may be reused (a mark ended, a message given back): the character places kept for long
 * strings (`av_sx`, strings below) are then invalid. */
static volatile unsigned av_sx_gen = 1;
#endif
/* The next collection comes after max(AV_GC_MIN, AV_GC_GROW x the live bytes) have been handed out. */
#ifdef AV_PAGES
#ifndef AV_GC_MIN
#define AV_GC_MIN ((size_t)8 << 20)
#endif
#endif
#ifndef AV_GC_GROW
#define AV_GC_GROW 2
#endif
static AV_TLS AvGcEnt* av_gc_ents = NULL;
static AV_TLS size_t av_gc_n = 0, av_gc_cap = 0, av_gc_bytes = 0, av_gc_limit = (size_t)32 << 20, av_gc_min = (size_t)32 << 20;
/* The first `av_gc_sorted` entries are in address order (what the last collection kept); the ones after them
 * were added since. */
static AV_TLS size_t av_gc_sorted = 0;
/* During a collection: the addresses the blocks cover, and an index of the sorted table by address:
 * `av_gc_idx[b]` is the first block that starts at or after `av_gc_lo + (b << av_gc_shift)`. */
static AV_TLS uintptr_t av_gc_lo = 0, av_gc_span = 0;
static AV_TLS size_t* av_gc_idx = NULL;
static AV_TLS int av_gc_shift = 0;
#if !defined(AEVIUM_FREESTANDING) && !defined(AV_NO_GC)
#include <time.h>
#define AV_GC_STATS 1
/* AEVIUM_GC_STATS=1: what the collector of the main thread did, printed when the program ends. */
static AV_TLS int av_gcs_on = 0;
static AV_TLS size_t av_gcs_runs = 0, av_gcs_words = 0, av_gcs_marked = 0, av_gcs_freed = 0, av_gcs_maxn = 0, av_gcs_maxlive = 0, av_gcs_maxpages = 0;
static AV_TLS double av_gcs_ms = 0, av_gcs_kind_ms[4];
static double av_gcs_now(void) { struct timespec ts; timespec_get(&ts, TIME_UTC); return (double)ts.tv_sec * 1000.0 + (double)ts.tv_nsec / 1e6; }
/* One record per pause, a step of a collection, for the pause distribution. */
typedef struct { float us; int kind; } AvGcsRec;
static AV_TLS AvGcsRec* av_gcs_recs = NULL;
static AV_TLS size_t av_gcs_nrec = 0, av_gcs_caprec = 0;
static void av_gcs_record(int kind, double ms) {
  av_gcs_ms += ms; av_gcs_kind_ms[kind] += ms;
  if (av_gcs_nrec == av_gcs_caprec) {
    size_t c = av_gcs_caprec ? av_gcs_caprec * 2 : 256;
    AvGcsRec* r = (AvGcsRec*)realloc(av_gcs_recs, c * sizeof *r);
    if (!r) return;
    av_gcs_recs = r; av_gcs_caprec = c;
  }
  AvGcsRec* r = &av_gcs_recs[av_gcs_nrec++];
  r->us = (float)(ms * 1000.0); r->kind = kind;
}
static int av_gcs_cmpf(const void* a, const void* b) { float x = *(const float*)a, y = *(const float*)b; return x < y ? -1 : x > y; }
/* `kind` -1: every pause. */
static void av_gcs_dist(const char* what, int kind) {
  float* v = (float*)malloc((av_gcs_nrec + 1) * sizeof *v);
  if (!v) return;
  size_t n = 0;
  double sum = 0;
  for (size_t i = 0; i < av_gcs_nrec; i++) if (kind < 0 || av_gcs_recs[i].kind == kind) { v[n++] = av_gcs_recs[i].us; sum += av_gcs_recs[i].us; }
  if (n) {
    qsort(v, n, sizeof *v, av_gcs_cmpf);
    #define AV_GCS_PCT(p) v[(size_t)((double)(n - 1) * (p))]
    fprintf(stderr, "gc pause %-5s us: n %zu, total %.0f, p50 %.0f, p90 %.0f, p99 %.0f, max %.0f\n", what, n, sum, AV_GCS_PCT(0.50), AV_GCS_PCT(0.90), AV_GCS_PCT(0.99), v[n - 1]);
    #undef AV_GCS_PCT
  }
  free(v);
}
static AV_TLS size_t av_gcs_checks;
#ifdef AV_PAGES
static void av_pg_print_mem(void);
#endif
static void av_gcs_print(void) {
  fprintf(stderr, "gc: %zu collections, %.1f ms in pauses (prep %.1f, mark %.1f, final %.1f, sweep %.1f); %zu words scanned; at most %zu blocks, %zu bytes live; limit now %zu\n",
    av_gcs_runs, av_gcs_ms, av_gcs_kind_ms[0], av_gcs_kind_ms[1], av_gcs_kind_ms[2], av_gcs_kind_ms[3], av_gcs_words, av_gcs_maxn, av_gcs_maxlive, av_gc_limit);
  if (av_gcs_checks) fprintf(stderr, "gc check: %zu incremental marks checked by a full mark\n", av_gcs_checks);
  if (av_gcs_maxpages) fprintf(stderr, "gc heap: at most %zu KiB in pages\n", av_gcs_maxpages * 8);
#ifdef AV_PAGES
  av_pg_print_mem();
#endif
  if (av_gcs_nrec) {
    /* A pause is one step of a collection: prep: the start of a mark */
    av_gcs_dist("all", -1); av_gcs_dist("prep", 0); av_gcs_dist("mark", 1); av_gcs_dist("final", 2); av_gcs_dist("sweep", 3);
    fprintf(stderr, "gc live at the end of a collection: at most %zu bytes\n", av_gcs_maxlive);
  }
}
#endif
static AV_TLS AvGcRoot* av_gc_roots = NULL;
static AV_TLS size_t av_gc_nroots = 0, av_gc_roots_cap = 0;
static AV_TLS void** av_gc_base = NULL; /* highest stack address to scan; NULL = collector off */
static AV_TLS int av_gc_busy = 0;
/* A mark is in progress (hosted programs: incremental marking, see "the write barrier" below); always 0 in
 * other builds. */
static AV_TLS int av_gc_marking = 0;
/* Entries of the table that a lookup searches: the ones sorted and indexed when a mark began. */
static AV_TLS size_t av_gc_nfind = 0;
#ifdef AEVIUM_NO_HEAP
/* Firmware without a heap: nothing is ever allocated, so the collector needs no list of global variables; the
 * first allocation stops the program. */
static void av_gc_oom(void) { fputs("fatal: this firmware has no heap (heap = \"0\" under [firmware]), and the program made a string, array, object or function value\n", stderr); exit(101); }
#elif defined(AEVIUM_FIRMWARE)
static void av_gc_oom(void) { fputs("fatal: out of memory (the heap is `heap` under [firmware] in control/config.avc: raise it there)\n", stderr); exit(101); }
#elif defined(AEVIUM_FREESTANDING)
static void av_gc_oom(void) { fputs("fatal: out of memory (the heap of a freestanding program is 1M, or what `--heap` says: build with a larger one, e.g. `av build ... --freestanding --heap 64M`)\n", stderr); exit(101); }
#else
static void av_gc_oom(void) { fputs("fatal: out of memory\n", stderr); exit(101); }
#endif
static void av_gc_root(void* p, size_t n) {
#ifdef AEVIUM_NO_HEAP
  (void)p; (void)n; return;
#endif
  AV_RT_LOCK();
  if (av_gc_nroots == av_gc_roots_cap) {
    av_gc_roots_cap = av_gc_roots_cap ? av_gc_roots_cap * 2 : 64;
    av_gc_roots = realloc(av_gc_roots, av_gc_roots_cap * sizeof *av_gc_roots);
    if (!av_gc_roots) av_gc_oom();
  }
  av_gc_roots[av_gc_nroots].p = p; av_gc_roots[av_gc_nroots].n = n; av_gc_nroots++;
  AV_RT_UNLOCK();
}
static int av_gc_cmp(const void* a, const void* b) {
  const char* x = ((const AvGcEnt*)a)->p; const char* y = ((const AvGcEnt*)b)->p;
  return x < y ? -1 : x > y;
}
/* Sorts the block table by address: a radix sort (three 16-bit passes over address bits 4..51), which is
 * linear in the number of blocks; small tables use qsort. */
/* An 11-bit digit per pass, so the 2048 counters stay in the processor's fastest memory. */
static void av_gc_radix(AvGcEnt* ents, size_t n) {
  if (n < 4096) { qsort(ents, n, sizeof *ents, av_gc_cmp); return; }
  uintptr_t mn = UINTPTR_MAX, mx = 0;
  for (size_t i = 0; i < n; i++) { uintptr_t a = (uintptr_t)ents[i].p; if (a < mn) mn = a; if (a > mx) mx = a; }
  /* Blocks start at least 8 bytes apart: the lowest 3 bits never decide the order */
  uint64_t range = (uint64_t)(mx - mn) >> 3;
  int bits = 0;
  while (bits < 64 && (range >> bits)) bits++;
  int passes = (bits + 10) / 11;
  AvGcEnt* tmp = malloc(n * sizeof *tmp);
  size_t* count = malloc(2049 * sizeof *count);
  if (!tmp || !count) { free(tmp); free(count); qsort(ents, n, sizeof *ents, av_gc_cmp); return; }
  AvGcEnt* src = ents; AvGcEnt* dst = tmp;
  for (int pass = 0; pass < passes; pass++) {
    int shift = 3 + pass * 11;
    memset(count, 0, 2049 * sizeof *count);
    /* As 64-bit numbers: shifting a 32-bit difference by 36 would not be defined */
    for (size_t i = 0; i < n; i++) count[(((uint64_t)((uintptr_t)src[i].p - mn) >> shift) & 0x7FF) + 1]++;
    for (size_t b = 0; b < 2048; b++) count[b + 1] += count[b];
    for (size_t i = 0; i < n; i++) dst[count[((uint64_t)((uintptr_t)src[i].p - mn) >> shift) & 0x7FF]++] = src[i];
    AvGcEnt* sw = src; src = dst; dst = sw;
  }
  if (src != ents) memcpy(ents, src, n * sizeof *ents);
  free(tmp); free(count);
}
/* Only the blocks added since the last collection are sorted; they are then merged with the ones it kept,
 * which are still in order. */
static void av_gc_sort(void) {
  size_t k = av_gc_sorted <= av_gc_n ? av_gc_sorted : 0, n = av_gc_n;
  av_gc_radix(av_gc_ents + k, n - k);
  if (k && k < n && av_gc_ents[k - 1].p > av_gc_ents[k].p) {
    AvGcEnt* out = malloc(av_gc_cap * sizeof *out);
    if (!out) qsort(av_gc_ents, n, sizeof *av_gc_ents, av_gc_cmp);
    else {
      size_t i = 0, j = k, o = 0;
      while (i < k && j < n) out[o++] = av_gc_ents[i].p < av_gc_ents[j].p ? av_gc_ents[i++] : av_gc_ents[j++];
      while (i < k) out[o++] = av_gc_ents[i++];
      while (j < n) out[o++] = av_gc_ents[j++];
      free(av_gc_ents); av_gc_ents = out;
    }
  }
  /* Addresses above 2^52, or a kept part that is somehow not in order, are caught here. */
  for (size_t i = 1; i < n; i++) if (av_gc_ents[i - 1].p > av_gc_ents[i].p) { qsort(av_gc_ents, n, sizeof *av_gc_ents, av_gc_cmp); break; }
}
/* Builds `av_gc_idx` over the sorted table (about two index entries per block). */
static int av_gc_index(void) {
  av_gc_idx = NULL; av_gc_lo = 0; av_gc_span = 0; av_gc_shift = 0;
  av_gc_nfind = av_gc_n;
  if (!av_gc_n) return 1;
  AvGcEnt* last = &av_gc_ents[av_gc_n - 1];
  av_gc_lo = (uintptr_t)av_gc_ents[0].p;
  av_gc_span = (uintptr_t)last->p + last->n - av_gc_lo;
  while ((av_gc_span >> av_gc_shift) > 2 * av_gc_n) av_gc_shift++;
  size_t nb = (av_gc_span >> av_gc_shift) + 1;
  av_gc_idx = malloc((nb + 1) * sizeof *av_gc_idx);
  if (!av_gc_idx) return 0;
  size_t j = 0;
  for (size_t b = 0; b <= nb; b++) {
    uintptr_t start = av_gc_lo + ((uintptr_t)b << av_gc_shift);
    /* A start beyond the end of the address space: every block is below it */
    if (b && start <= av_gc_lo) { j = av_gc_n; }
    else while (j < av_gc_n && (uintptr_t)av_gc_ents[j].p < start) j++;
    av_gc_idx[b] = j;
  }
  return 1;
}
/* The block containing address `w`, if any (the table is sorted during a collection). */
static AvGcEnt* av_gc_find(uintptr_t w) {
  uintptr_t off = w - av_gc_lo;
  if (off >= av_gc_span) return NULL;
  size_t lo = 0, hi = av_gc_nfind;
  if (av_gc_idx) { size_t b = off >> av_gc_shift; lo = av_gc_idx[b]; hi = av_gc_idx[b + 1]; }
  /* The last block that starts at or before `w`: in this part of the index, or the one before */
  while (lo < hi) {
    size_t mid = lo + (hi - lo) / 2;
    if ((uintptr_t)av_gc_ents[mid].p <= w) lo = mid + 1; else hi = mid;
  }
  if (lo == 0) return NULL;
  AvGcEnt* e = &av_gc_ents[lo - 1];
  return w < (uintptr_t)e->p + e->n ? e : NULL;
}
#ifdef AV_PAGES

#ifdef _WIN32
__declspec(dllimport) void* __stdcall VirtualAlloc(void*, size_t, unsigned long, unsigned long);
__declspec(dllimport) int __stdcall VirtualFree(void*, size_t, unsigned long);
#else
#include <sys/mman.h>
#if !defined(MAP_ANONYMOUS) && defined(MAP_ANON)
#define MAP_ANONYMOUS MAP_ANON
#elif !defined(MAP_ANONYMOUS) && defined(__APPLE__)
#define MAP_ANONYMOUS 0x1000 /* (hidden by macOS from programs that ask for plain POSIX) */
#endif
#endif
#define AV_PG_SHIFT 13
#define AV_PG ((size_t)1 << AV_PG_SHIFT)
#define AV_CK_SHIFT 22
#define AV_CK ((size_t)1 << AV_CK_SHIFT)
#define AV_CK_PAGES 512
#define AV_SMALL_MAX 32768
#define AV_HUGE_MIN ((size_t)256 << 10)
#define AV_NCLS 40
#define AV_CLS_LARGE 254
#define AV_CLS_HUGE 255
#define AV_POISON 0xDB
#if UINTPTR_MAX > 0xFFFFFFFFu
#define AV_RG_BITS 26 /* (addresses below 2^48: what user programs get on x86-64 and ARM64) */
#define AV_RG_B2 13
#else
#define AV_RG_BITS 10
#define AV_RG_B2 10
#endif
#if defined(__GNUC__) || defined(__clang__)
#define av_ctz64(x) __builtin_ctzll(x)
#define av_pop64(x) __builtin_popcountll(x)
#else
static int av_ctz64(uint64_t x) { int n = 0; while (!(x & 1)) { x >>= 1; n++; } return n; }
static int av_pop64(uint64_t x) { int n = 0; while (x) { x &= x - 1; n++; } return n; }
#endif
struct AvChunk;
typedef struct AvSpan {
  char* base;                          /* the first block */
  void* owner;                         /* the heap (`&av_pg` of a thread) using it; NULL: free */
  struct AvSpan* next; struct AvSpan* prev; /* the owner's list of all its spans */
  struct AvSpan* pnext;                /* the owner's list of spans of this class with free slots */
  struct AvChunk* chunk;
  size_t size;                         /* of a block */
  uint32_t magic;                      /* 2^32 / size rounded up: block = offset * magic >> 32 */
  uint32_t npages;
  uint16_t nblocks, cursor, nfin, first; /* (first: its first page in the chunk) */
  uint8_t noptr, cls;                  /* (cls: the size class, AV_CLS_LARGE or AV_CLS_HUGE) */
  uint64_t live[8], mark[8], fin[8];   /* one bit per block */
  uint64_t chk[8];                     /* (AEVIUM_GC_CHECK: the marks of the incremental mark) */
} AvSpan;
typedef struct AvChunk {
  char* data;                          /* AV_CK bytes; a block of its own mapping: that block */
  void* map; size_t map_size;          /* what the system gave */
  int huge;                            /* a block of its own mapping, described by `one` */
  size_t nfree;                        /* pages not in use */
  uint64_t used[AV_CK_PAGES / 64], dirty[AV_CK_PAGES / 64]; /* (dirty: poisoned when given back) */
  /* Giving memory back, `av_pg_trim_mark`: `gone`: free pages given back to the system */
  uint64_t gone[AV_CK_PAGES / 64];
  uint8_t idle[AV_CK_PAGES / 64], doom;
  AvSpan* pagemap[AV_CK_PAGES];        /* the span each page is in */
  AvSpan* spans;                       /* the records of the spans, by their first page */
  AvSpan one;
  struct AvChunk* next;
} AvChunk;
typedef struct {
  AvSpan* cur[2][AV_NCLS];             /* the span being allocated from, [noptr][class] */
  AvSpan* part[2][AV_NCLS];            /* spans with free slots, next in line */
  AvSpan* all;
  uintptr_t lo, hi;                    /* the addresses its spans cover (most words fail here) */
  size_t nblocks, pages;               /* blocks handed out (live + made since the last collection) */
  size_t nspans;                       /* spans in `all` */
  AvSpan* sweep_next;                  /* the next span to sweep; NULL: all are swept */
} AvPgHeap;
static AV_TLS AvPgHeap av_pg;
static AvChunk** av_rg[1 << (AV_RG_BITS - AV_RG_B2)];
static AvChunk* av_pg_chunks = NULL;   /* every chunk (kept for good) */
static AvChunk* av_pg_spare = NULL;    /* records of given-back mappings, to reuse */
/* Free memory given back to the system (`av_pg_trim_mark`): the groups chosen for it. */
static size_t av_pg_ndoom = 0, av_pg_mapped = 0, av_pg_mapped_max = 0, av_pg_gave = 0, av_pg_regot = 0;
static uint32_t av_cls_size[AV_NCLS];
static uint8_t av_cls_pages[AV_NCLS];
static uint8_t av_cls_of[AV_SMALL_MAX / 16 + 1];
static int av_pg_check = 0;
#ifdef AV_TASKS
static AvMutex av_pg_mutex = AV_MUTEX_INIT;
#define AV_PG_LOCK() av_mutex_lock(&av_pg_mutex)
#define AV_PG_UNLOCK() av_mutex_unlock(&av_pg_mutex)
#else
#define AV_PG_LOCK() ((void)0)
#define AV_PG_UNLOCK() ((void)0)
#endif
/* The size classes: 16 to 128 in steps of 16, then four per doubling up to 32 KiB. */
static void av_pg_init(void) {
  if (av_cls_size[0]) return;
  int c = 0;
  for (uint32_t s = 16; s <= 128; s += 16) av_cls_size[c++] = s;
  for (uint32_t d = 128; d < AV_SMALL_MAX; d *= 2) for (uint32_t q = 5; q <= 8; q++) av_cls_size[c++] = d * q / 4;
  for (c = 0; c < AV_NCLS; c++) {
    size_t s = av_cls_size[c], k = 1;
    while (k < 8 && (k * AV_PG < s || (k * AV_PG) % s > k * AV_PG / 8)) k++;
    av_cls_pages[c] = (uint8_t)k;
  }
  for (size_t i = 0, k = 0; i <= AV_SMALL_MAX / 16; i++) { while (av_cls_size[k] < i * 16) k++; av_cls_of[i] = (uint8_t)k; }
}
static void av_pg_fatal(const char* what, const void* p) {
  fprintf(stderr, "fatal: garbage collector check: %s (block at %p)\n", what, p);
  abort();
}
/* Registers chunk `c` for the addresses [from, to) / 4 MiB. */
static int av_rg_set(uintptr_t from, uintptr_t to, AvChunk* c) {
  for (uintptr_t i = from; i < to; i++) {
    if (i >> AV_RG_BITS) return 0;
    AvChunk** l2 = av_rg[i >> AV_RG_B2];
    if (!l2) {
      if (!c) continue;
      l2 = (AvChunk**)calloc((size_t)1 << AV_RG_B2, sizeof *l2);
      if (!l2) { av_rg_set(from, i, NULL); return 0; }
      av_rg[i >> AV_RG_B2] = l2;
    }
    l2[i & (((uintptr_t)1 << AV_RG_B2) - 1)] = c;
  }
  return 1;
}
/* The span that holds address `w`, or NULL. Any thread may read the registry while another adds to it: an
 * entry is one aligned pointer, and a chunk's record is never freed. */
static inline AvSpan* av_pg_span(uintptr_t w) {
  uintptr_t ci = w >> AV_CK_SHIFT;
  if (ci >> AV_RG_BITS) return NULL;
  AvChunk** l2 = av_rg[ci >> AV_RG_B2];
  if (!l2) return NULL;
  AvChunk* c = l2[ci & (((uintptr_t)1 << AV_RG_B2) - 1)];
  if (!c) return NULL;
  return c->huge ? &c->one : c->pagemap[(w >> AV_PG_SHIFT) & (AV_CK_PAGES - 1)];
}
/* `size` bytes of zeroed memory from the system at a multiple of 4 MiB. */
static char* av_os_map(size_t size, void** map, size_t* map_size) {
  size_t want = size + AV_CK;
#ifdef _WIN32
  char* r = (char*)VirtualAlloc(NULL, want, 0x2000 /* reserve */, 0x04 /* read, write */);
  if (!r) return NULL;
  char* a = (char*)(((uintptr_t)r + AV_CK - 1) & ~(uintptr_t)(AV_CK - 1));
  if (!VirtualAlloc(a, size, 0x1000 /* commit */, 0x04)) { VirtualFree(r, 0, 0x8000); return NULL; }
  *map = r; *map_size = want;
  return a;
#else
  char* r = (char*)mmap(NULL, want, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
  if (r == (char*)MAP_FAILED) return NULL;
  char* a = (char*)(((uintptr_t)r + AV_CK - 1) & ~(uintptr_t)(AV_CK - 1));
  if (a > r) munmap(r, (size_t)(a - r));
  if (r + want > a + size) munmap(a + size, (size_t)(r + want - (a + size)));
  *map = a; *map_size = size;
  return a;
#endif
}
static void av_os_unmap(void* map, size_t map_size) {
#ifdef _WIN32
  (void)map_size; VirtualFree(map, 0, 0x8000 /* release */);
#else
  munmap(map, map_size);
#endif
}
/* Pages of a chunk given back to the system (the addresses stay the heap's) and taken again. */
#if defined(__APPLE__) && !defined(_WIN32) && !defined(MADV_FREE)
int madvise(void*, size_t, int); /* (hidden by macOS from programs that ask for plain POSIX) */
#define MADV_FREE 5
#endif
static void av_os_decommit(char* p, size_t n) {
#ifdef _WIN32
  VirtualFree(p, n, 0x4000 /* decommit */);
#elif defined(__APPLE__)
  madvise(p, n, MADV_FREE);
#else
  madvise(p, n, MADV_DONTNEED);
#endif
}
static int av_os_recommit(char* p, size_t n) {
#ifdef _WIN32
  return VirtualAlloc(p, n, 0x1000 /* commit */, 0x04) != NULL;
#else
  (void)p; (void)n;
  return 1;
#endif
}
/* Pages `f` .. `f + k - 1` of `c` are about to be used: those among them that were given back are taken from
 * the system again (0: it has no memory), and their groups are not idle. */
static int av_pg_regain(AvChunk* c, size_t f, size_t k) {
  size_t back = 0;
  for (size_t j = f; j < f + k; j++) back += (c->gone[j >> 6] >> (j & 63)) & 1;
  for (size_t g = f >> 6; g <= (f + k - 1) >> 6; g++) {
    c->idle[g] = 0;
    uint8_t bit = (uint8_t)(1u << g);
    if (c->doom & bit) { c->doom &= (uint8_t)~bit; if (av_pg_ndoom) av_pg_ndoom--; }
  }
  if (!back) return 1;
  if (!av_os_recommit(c->data + f * AV_PG, k * AV_PG)) return 0;
  for (size_t j = f; j < f + k; j++) c->gone[j >> 6] &= ~((uint64_t)1 << (j & 63));
  av_pg_regot += back;
  av_pg_mapped += back * AV_PG;
  if (av_pg_mapped > av_pg_mapped_max) av_pg_mapped_max = av_pg_mapped;
  return 1;
}
/* `k` free pages in a row: their chunk, and the first one's number. */
static AvChunk* av_pg_take(size_t k, size_t* first) {
  for (int pass = 0; pass < 2; pass++) {
    for (AvChunk* c = av_pg_chunks; c; c = c->next) {
      if (c->nfree < k) continue;
      size_t run = 0;
      for (size_t i = 0; i < AV_CK_PAGES; i++) {
        uint64_t u = c->used[i >> 6] | (pass == 0 ? c->gone[i >> 6] : 0);
        if (!(i & 63) && u == ~(uint64_t)0) { run = 0; i += 63; continue; }
        if ((u >> (i & 63)) & 1) { run = 0; continue; }
        if (++run < k) continue;
        size_t f = i + 1 - k;
        if (!av_pg_regain(c, f, k)) return NULL;
        for (size_t j = f; j <= i; j++) c->used[j >> 6] |= (uint64_t)1 << (j & 63);
        c->nfree -= k;
        *first = f;
        return c;
      }
    }
  }
  AvChunk* c = (AvChunk*)calloc(1, sizeof *c);
  AvSpan* sp = c ? (AvSpan*)calloc(AV_CK_PAGES, sizeof *sp) : NULL;
  char* d = sp ? av_os_map(AV_CK, &c->map, &c->map_size) : NULL;
  if (d) { c->data = d; c->spans = sp; c->nfree = AV_CK_PAGES; }
  if (!d || !av_rg_set((uintptr_t)d >> AV_CK_SHIFT, ((uintptr_t)d >> AV_CK_SHIFT) + 1, c)) {
    if (d) av_os_unmap(c->map, c->map_size);
    free(sp); free(c);
    return NULL;
  }
  c->next = av_pg_chunks; av_pg_chunks = c;
  av_pg_mapped += AV_CK;
  if (av_pg_mapped > av_pg_mapped_max) av_pg_mapped_max = av_pg_mapped;
  for (size_t j = 0; j < k; j++) c->used[j >> 6] |= (uint64_t)1 << (j & 63);
  c->nfree -= k;
  *first = 0;
  return c;
}
/* Checks that the `n` bytes at `p` still hold the poison of a free block. */
static void av_pg_check_free(const unsigned char* p, size_t n) {
  for (size_t i = 0; i < n; i++) if (p[i] != AV_POISON) av_pg_fatal("a free block was written to (freed while in use?)", p);
}
static void av_pg_link(AvSpan* s) {
  s->owner = (void*)&av_pg;
  s->prev = NULL; s->next = av_pg.all;
  if (av_pg.all) av_pg.all->prev = s;
  av_pg.all = s;
  uintptr_t lo = (uintptr_t)s->base, hi = lo + (uintptr_t)s->npages * AV_PG;
  if (!av_pg.hi) { av_pg.lo = lo; av_pg.hi = hi; }
  if (lo < av_pg.lo) av_pg.lo = lo;
  if (hi > av_pg.hi) av_pg.hi = hi;
  av_pg.pages += s->npages;
  av_pg.nspans++;
#ifdef AV_GC_STATS
  if (av_pg.pages > av_gcs_maxpages) av_gcs_maxpages = av_pg.pages;
#endif
}
/* A new span of `k` pages: blocks of class `cls` (or one block of `size` bytes: AV_CLS_LARGE). */
static AvSpan* av_pg_span_new(size_t k, size_t size, int noptr, int cls) {
  size_t first;
  AV_PG_LOCK();
  AvChunk* c = av_pg_take(k, &first);
  if (!c) { AV_PG_UNLOCK(); return NULL; }
  AvSpan* s = &c->spans[first];
  memset(s, 0, sizeof *s);
  s->base = c->data + first * AV_PG; s->chunk = c; s->first = (uint16_t)first; s->npages = (uint32_t)k;
  s->size = size; s->noptr = (uint8_t)noptr; s->cls = (uint8_t)cls;
  s->nblocks = cls == AV_CLS_LARGE ? 1 : (uint16_t)(k * AV_PG / size);
  s->magic = (uint32_t)((((uint64_t)1 << 32) + size - 1) / size);
  /* Which of its pages were given back before, and poisoned then: only those are checked. */
  uint32_t dirty = 0; /* (a span has at most 32 pages: larger blocks get a mapping of their own) */
  for (size_t j = first; j < first + k; j++) {
    c->pagemap[j] = s;
    if ((c->dirty[j >> 6] >> (j & 63)) & 1) { dirty |= (uint32_t)1 << (j - first); c->dirty[j >> 6] &= ~((uint64_t)1 << (j & 63)); }
  }
  av_pg_link(s);
  AV_PG_UNLOCK();
  if (av_pg_check) {
    for (size_t j = 0; j < k; j++) if ((dirty >> j) & 1) av_pg_check_free((unsigned char*)s->base + j * AV_PG, AV_PG);
    memset(s->base, AV_POISON, k * AV_PG);
  }
  return s;
}
/* A block of `size` bytes (256 KiB or more) in a mapping of its own. */
static AvSpan* av_pg_huge(size_t size, int noptr) {
  size_t len = (size + AV_PG - 1) & ~(AV_PG - 1);
  AV_PG_LOCK();
  AvChunk* c = av_pg_spare;
  if (c) av_pg_spare = c->next; else c = (AvChunk*)calloc(1, sizeof *c);
  char* d = c ? av_os_map(len, &c->map, &c->map_size) : NULL;
  if (d) {
    c->data = d; c->huge = 1;
    AvSpan* s = &c->one;
    memset(s, 0, sizeof *s);
    s->base = d; s->chunk = c; s->npages = (uint32_t)(len >> AV_PG_SHIFT); s->size = size;
    s->noptr = (uint8_t)noptr; s->cls = AV_CLS_HUGE; s->nblocks = 1;
    if (av_rg_set((uintptr_t)d >> AV_CK_SHIFT, (((uintptr_t)d + len - 1) >> AV_CK_SHIFT) + 1, c)) {
      av_pg_link(s);
      av_pg_mapped += len;
      if (av_pg_mapped > av_pg_mapped_max) av_pg_mapped_max = av_pg_mapped;
      AV_PG_UNLOCK();
      return s;
    }
    av_os_unmap(c->map, c->map_size);
  }
  if (c) { c->next = av_pg_spare; av_pg_spare = c; }
  AV_PG_UNLOCK();
  return NULL;
}
/* Gives a span's pages back (to the shared free pages; a mapping of its own to the system). */
static void av_pg_release(AvSpan* s) {
  if (s->prev) s->prev->next = s->next; else av_pg.all = s->next;
  if (s->next) s->next->prev = s->prev;
  av_pg.pages -= s->npages;
  av_pg.nspans--;
  AvChunk* c = s->chunk;
  if (s->cls == AV_CLS_HUGE) {
    AV_PG_LOCK();
    s->owner = NULL;
    av_rg_set((uintptr_t)c->data >> AV_CK_SHIFT, (((uintptr_t)c->data + (size_t)s->npages * AV_PG - 1) >> AV_CK_SHIFT) + 1, NULL);
    av_os_unmap(c->map, c->map_size);
    av_pg_mapped -= (size_t)s->npages * AV_PG;
    c->next = av_pg_spare; av_pg_spare = c;
    AV_PG_UNLOCK();
    return;
  }
  if (av_pg_check) memset(s->base, AV_POISON, (size_t)s->npages * AV_PG);
  AV_PG_LOCK();
  s->owner = NULL;
  for (size_t j = s->first; j < (size_t)s->first + s->npages; j++) {
    c->used[j >> 6] &= ~((uint64_t)1 << (j & 63));
    c->pagemap[j] = NULL;
    if (av_pg_check) c->dirty[j >> 6] |= (uint64_t)1 << (j & 63);
  }
  c->nfree += s->npages;
  AV_PG_UNLOCK();
}
/* The mark stack: blocks (or the rest of a large block) reached whose words are still to be looked at, `n`
 * words from `p`. */
typedef struct { void** p; size_t n; } AvGcWork;
static AV_TLS AvGcWork* av_gc_work = NULL;
static AV_TLS size_t av_gc_nwork = 0, av_gc_capwork = 0;
/* The bytes of the blocks marked in this cycle, and of those among them made during it: the limit of the next
 * cycle comes from the others, what lived when the mark began. */
static AV_TLS size_t av_gc_mbytes = 0, av_gc_fbytes = 0;
static AV_NOINLINE void av_gc_grow_work(void) {
  size_t cap = av_gc_capwork ? av_gc_capwork * 2 : 4096;
  AvGcWork* w = (AvGcWork*)realloc(av_gc_work, cap * sizeof *w);
  if (!w) av_gc_oom();
  av_gc_work = w; av_gc_capwork = cap;
}
static inline void av_gc_push(void* p, size_t bytes) {
  if (av_gc_nwork == av_gc_capwork) av_gc_grow_work();
  av_gc_work[av_gc_nwork].p = (void**)p; av_gc_work[av_gc_nwork].n = bytes / sizeof(void*);
  av_gc_nwork++;
}
/* Blocks made during a mark wait on a stack of their own, looked into when the mark stack is empty: the
 * blocks that were there before are reached first. */
static AV_TLS AvGcWork* av_gc_fresh = NULL;
static AV_TLS size_t av_gc_nfresh = 0, av_gc_capfresh = 0;
static AV_NOINLINE void av_gc_push_fresh(void* p, size_t bytes) {
  if (av_gc_nfresh == av_gc_capfresh) {
    size_t cap = av_gc_capfresh ? av_gc_capfresh * 2 : 1024;
    AvGcWork* w = (AvGcWork*)realloc(av_gc_fresh, cap * sizeof *w);
    if (!w) av_gc_oom();
    av_gc_fresh = w; av_gc_capfresh = cap;
  }
  av_gc_fresh[av_gc_nfresh].p = (void**)p; av_gc_fresh[av_gc_nfresh].n = bytes / sizeof(void*);
  av_gc_nfresh++;
}
#ifdef AV_TASKS
/* Runs the finalizers of the blocks of span `s` in `bits` and clears their `fin` bits. */
static void av_pg_run_fin(AvSpan* s, size_t w, uint64_t bits) {
  while (bits) {
    size_t b = (size_t)av_ctz64(bits);
    bits &= bits - 1;
    s->fin[w] &= ~((uint64_t)1 << b);
    s->nfin--;
    av_task_fin(s->base + (w * 64 + b) * s->size);
  }
}
#endif
static void av_pg_check_span(AvSpan* s) {
  AvChunk* c = s->chunk;
  if (s->owner != (void*)&av_pg) av_pg_fatal("a span of another heap in this heap's list", s->base);
  if (s->cls < AV_NCLS && (s->size != av_cls_size[s->cls] || s->nblocks != s->npages * AV_PG / s->size || s->npages != av_cls_pages[s->cls]))
    av_pg_fatal("a span's record is damaged", s->base);
  if (s->cls != AV_CLS_HUGE) {
    if (s->base != c->data + (size_t)s->first * AV_PG) av_pg_fatal("a span is not where its record says", s->base);
    for (size_t j = s->first; j < (size_t)s->first + s->npages; j++)
      if (c->pagemap[j] != s || !((c->used[j >> 6] >> (j & 63)) & 1)) av_pg_fatal("the page map does not match a span", s->base);
  }
  size_t nf = 0;
  for (size_t w = 0; w < ((size_t)s->nblocks + 63) / 64; w++) {
    if (s->fin[w] & ~s->live[w]) av_pg_fatal("a free block still has a finalizer", s->base);
    nf += (size_t)av_pop64(s->fin[w]);
  }
  if (nf != s->nfin) av_pg_fatal("a span's count of finalizers is wrong", s->base);
  if (s->cls != AV_CLS_HUGE)
    for (size_t i = 0; i < s->nblocks; i++)
      if (!((s->live[i >> 6] >> (i & 63)) & 1)) memset(s->base + i * s->size, AV_POISON, s->size);
}
/* The sweep of one span, after a mark: runs the finalizers of its dead blocks, makes the marks the live bits
 * and clears the marks for the next mark, and gives the span back if nothing in it lives. */
static void av_pg_sweep_span(AvSpan* s) {
  size_t nw = ((size_t)s->nblocks + 63) >> 6, n = 0;
#ifdef AV_TASKS
  if (s->nfin) for (size_t w = 0; w < nw; w++) if (s->fin[w] & ~s->mark[w]) av_pg_run_fin(s, w, s->fin[w] & ~s->mark[w]);
#endif
  for (size_t w = 0; w < nw; w++) { s->live[w] = s->mark[w]; s->mark[w] = 0; n += (size_t)av_pop64(s->live[w]); }
  s->cursor = 0;
  if (!n) { av_pg_release(s); return; }
  av_pg.nblocks += n;
  if (n < s->nblocks) { s->pnext = av_pg.part[s->noptr][s->cls]; av_pg.part[s->noptr][s->cls] = s; }
  if (av_pg_check) av_pg_check_span(s);
}
/* Giving free memory back to the system. When a heap's sweep ends, `av_pg_trim_mark` looks at every
 * chunk's groups of 64 pages (512 KiB). */
#ifndef AV_PG_IDLE
#define AV_PG_IDLE 4
#endif
#ifndef AV_PG_KEEP
#define AV_PG_KEEP ((size_t)16 << 20)
#endif
#ifndef AV_PG_TRIM_SLICE
#define AV_PG_TRIM_SLICE 8 /* groups: at most 4 MiB a step */
#endif
/* The floor is the largest one a heap asked for at its last trim, so that a task's small heap, which trims
 * often, never gives back what the main heap's next cycle needs. */
static size_t av_pg_floor = 0;
static AvPgHeap* av_pg_floor_heap = NULL;
static void av_pg_trim_mark(size_t keep) {
  size_t kept = 0, n = 0;
  AV_PG_LOCK();
  if (av_pg_floor_heap == &av_pg || keep > av_pg_floor) { av_pg_floor = keep; av_pg_floor_heap = &av_pg; }
  else keep = av_pg_floor;
  for (AvChunk* c = av_pg_chunks; c; c = c->next) {
    for (size_t g = 0; g < AV_CK_PAGES / 64; g++) {
      uint8_t bit = (uint8_t)(1u << g);
      uint64_t free_now = ~(c->used[g] | c->gone[g]);
      if (kept < keep) {
        kept += (size_t)av_pop64(free_now) * AV_PG;
        c->idle[g] = 0; c->doom &= (uint8_t)~bit;
        continue;
      }
      if (c->idle[g] < 255) c->idle[g]++;
      if (free_now && c->idle[g] >= AV_PG_IDLE) c->doom |= bit; else c->doom &= (uint8_t)~bit;
    }
    n += (size_t)av_pop64(c->doom);
  }
  av_pg_ndoom = n;
  AV_PG_UNLOCK();
}
/* Gives the free pages of up to `k` chosen groups back to the system (each run of free pages in one call). */
static void av_pg_trim_some(size_t k) {
  AV_PG_LOCK();
  AvChunk* c = av_pg_chunks;
  for (; c && k && av_pg_ndoom; c = c->next) {
    while (c->doom && k) {
      size_t g = (size_t)av_ctz64(c->doom);
      c->doom &= (uint8_t)~(1u << g); av_pg_ndoom--; k--;
      uint64_t f = ~(c->used[g] | c->gone[g]);
      while (f) {
        size_t a = (size_t)av_ctz64(f), b = a;
        while (b < 64 && ((f >> b) & 1)) b++;
        av_os_decommit(c->data + (g * 64 + a) * AV_PG, (b - a) * AV_PG);
        uint64_t run = (b - a == 64 ? ~(uint64_t)0 : (((uint64_t)1 << (b - a)) - 1) << a);
        c->gone[g] |= run; c->dirty[g] &= ~run; f &= ~run;
        av_pg_mapped -= (b - a) * AV_PG; av_pg_gave += b - a;
      }
    }
  }
  if (!c) av_pg_ndoom = 0; /* (every chunk looked at: none is left) */
  AV_PG_UNLOCK();
}
/* AEVIUM_GC_STATS: what the page heaps (all threads') hold from the system, and what they gave
 * back. (Read without the lock: the program is ending.) */
static void av_pg_print_mem(void) {
  fprintf(stderr, "gc memory: %zu KiB from the system now, at most %zu KiB; %zu KiB given back, %zu KiB of it taken again\n",
    av_pg_mapped >> 10, av_pg_mapped_max >> 10, av_pg_gave * (AV_PG >> 10), av_pg_regot * (AV_PG >> 10));
}
/* Sweeps up to `k` spans of those waiting. */
static void av_pg_sweep_some(size_t k) {
  if (!av_pg.sweep_next) return;
  while (k-- && av_pg.sweep_next) {
    AvSpan* s = av_pg.sweep_next;
    av_pg.sweep_next = s->next; /* (spans made since the flip are in front of the list: not swept) */
    av_pg_sweep_span(s);
  }
  if (!av_pg.sweep_next) av_pg_trim_mark(av_gc_limit > AV_PG_KEEP ? av_gc_limit : AV_PG_KEEP);
}
/* The next free slot of span `s` at or after its cursor, or -1. */
static inline long av_pg_free_slot(AvSpan* s) {
  size_t i = s->cursor, nb = s->nblocks;
  while (i < nb) {
    uint64_t w = ~s->live[i >> 6] >> (i & 63);
    if (w) { i += (size_t)av_ctz64(w); return i < nb ? (long)i : -1; }
    i = (i | 63) + 1;
  }
  return -1;
}
/* Spans swept to find one with room, before a new one is made, while spans wait for the sweep. */
static AV_TLS size_t av_gc_sweep_look = 16;
/* A block of `n` bytes (flags: 1 holds no pointers, 2 has a finalizer), or NULL when the system has no memory
 * left. */
static void* av_pg_alloc(size_t n, int flags) {
  int noptr = flags & 1;
  AvSpan* s;
  size_t i = 0;
  if (n <= AV_SMALL_MAX) {
    int c = av_cls_of[(n + 15) >> 4];
    s = av_pg.cur[noptr][c];
    long j = s ? av_pg_free_slot(s) : -1;
    while (j < 0) {
      s = av_pg.part[noptr][c];
      if (!s && av_pg.sweep_next) { av_pg_sweep_some(av_gc_sweep_look); s = av_pg.part[noptr][c]; }
      if (s) av_pg.part[noptr][c] = s->pnext;
      else if (!(s = av_pg_span_new(av_cls_pages[c], av_cls_size[c], noptr, c))) return NULL;
      av_pg.cur[noptr][c] = s;
      j = av_pg_free_slot(s);
    }
    i = (size_t)j;
    s->cursor = (uint16_t)(i + 1);
  } else {
    size_t size = (n + 15) & ~(size_t)15;
    s = size >= AV_HUGE_MIN ? av_pg_huge(size, noptr) : av_pg_span_new((size + AV_PG - 1) >> AV_PG_SHIFT, size, noptr, AV_CLS_LARGE);
    if (!s) return NULL;
    s->cursor = 1;
  }
  char* p = s->base + i * s->size;
  /* A mapping of its own is new memory from the system: zero, and never poisoned */
  if (s->cls != AV_CLS_HUGE) {
    if (av_pg_check) av_pg_check_free((unsigned char*)p, s->size);
    if (!noptr) switch (s->size) {
      case 16: memset(p, 0, 16); break;
      case 32: memset(p, 0, 32); break;
      case 48: memset(p, 0, 48); break;
      case 64: memset(p, 0, 64); break;
      default: memset(p, 0, s->size);
    }
  }
  if (flags & 2) { s->fin[i >> 6] |= (uint64_t)1 << (i & 63); s->nfin++; }
  if (av_gc_marking) {
    s->mark[i >> 6] |= (uint64_t)1 << (i & 63);
    av_gc_mbytes += s->size; av_gc_fbytes += s->size;
    if (!noptr) av_gc_push_fresh(p, s->size);
  }
  av_pg.nblocks++;
  return p;
}
/* A task's heap when the task ends: every finalizer that has not run, then all its pages and the mark stack. */
static void av_pg_heap_free(void) {
  free(av_gc_work); av_gc_work = NULL; av_gc_nwork = av_gc_capwork = 0;
  free(av_gc_fresh); av_gc_fresh = NULL; av_gc_nfresh = av_gc_capfresh = 0;
  av_gc_marking = 0;
  free(av_gc_idx); av_gc_idx = NULL;
  AvSpan* next;
  for (AvSpan* s = av_pg.all; s; s = next) {
    next = s->next;
#ifdef AV_TASKS
    if (s->nfin) for (size_t w = 0; w < ((size_t)s->nblocks + 63) >> 6; w++) if (s->fin[w]) av_pg_run_fin(s, w, s->fin[w]);
#endif
    av_pg_release(s);
  }
  AV_PG_LOCK();
  if (av_pg_floor_heap == &av_pg) { av_pg_floor = 0; av_pg_floor_heap = NULL; }
  AV_PG_UNLOCK();
  memset(&av_pg, 0, sizeof av_pg);
}
/* AEVIUM_GC_CHECK=1: set during the full mark that checks an incremental one (`av_gc_mark_end`). */
static AV_TLS int av_gc_verify = 0;
static AV_NOINLINE void av_gc_missed(const void* block, size_t size, const void* from) {
  AvSpan* s = av_pg_span((uintptr_t)from);
  if (s && s->owner == (void*)&av_pg && (uintptr_t)from - (uintptr_t)s->base < (uintptr_t)s->nblocks * s->size) {
    size_t i = s->nblocks == 1 ? 0 : (size_t)((((uint64_t)((uintptr_t)from - (uintptr_t)s->base)) * s->magic) >> 32);
    const char* b = s->base + i * s->size;
    fprintf(stderr, "fatal: garbage collector check: block %p (%zu bytes) is reachable through word %zu of block %p (%zu bytes, first word %#llx), but the incremental mark did not mark it: a pointer was stored without the write barrier (av_wb)\n",
      block, size, (size_t)(((const char*)from - b) / sizeof(void*)), (const void*)b, s->size, (unsigned long long)*(const uint64_t*)b);
  } else {
    fprintf(stderr, "fatal: garbage collector check: block %p (%zu bytes) is reachable from %p (a stack, the registers or a global), but the incremental mark did not mark it\n", block, size, from);
  }
  abort();
}
static void av_gc_scan(void** lo, void** hi) {
#ifdef AV_GC_STATS
  if (av_gcs_on && hi > lo) av_gcs_words += (size_t)(hi - lo);
#endif
  uintptr_t plo = av_pg.lo, pspan = av_pg.hi - av_pg.lo;
  void* me = (void*)&av_pg;
  for (void** q = lo; q < hi; q++) {
    uintptr_t w = (uintptr_t)*q;
    if (w - plo < pspan) {
      AvSpan* s = av_pg_span(w);
      uintptr_t off = s ? w - (uintptr_t)s->base : 0;
      /* Past the end of a span: also the rest of a mapping's last 4 MiB, where the system may have put a
       * malloc'd block of the table */
      if (s && s->owner == me && off < (uintptr_t)s->nblocks * s->size) {
        size_t i = s->nblocks == 1 ? 0 : (size_t)(((uint64_t)off * s->magic) >> 32);
        uint64_t bit = (uint64_t)1 << (i & 63);
        uint64_t* m = &s->mark[i >> 6];
        /* A block that is free is not one: a stale word pointing there keeps nothing alive */
        if ((*m & bit) || !((s->live[i >> 6] & bit) || i < s->cursor)) continue;
        *m |= bit;
        av_gc_mbytes += s->size;
        if (av_gc_verify && !(s->chk[i >> 6] & bit)) av_gc_missed(s->base + i * s->size, s->size, lo);
        /* A block without pointers is kept but not looked into */
        if (!s->noptr) av_gc_push(s->base + i * s->size, s->size);
        continue;
      }
    }
    if (av_gc_n) {
      AvGcEnt* e = av_gc_find(w);
      if (e && !e->mark) {
        e->mark = 1;
        av_gc_mbytes += e->n;
        if (av_gc_verify && !e->chk) av_gc_missed(e->p, e->n, lo);
        if (!e->noptr) av_gc_push(e->p, e->n);
      }
    }
  }
}
/* The write barrier. A collection marks in steps between which the program runs ("incremental
 * marking"). */
static AV_NOINLINE void av_gc_shade(const void* p, size_t n) {
  if (av_gc_busy || !n) return;
  uintptr_t a = (uintptr_t)p & ~(uintptr_t)(sizeof(void*) - 1);
  uintptr_t e = ((uintptr_t)p + n + sizeof(void*) - 1) & ~(uintptr_t)(sizeof(void*) - 1);
  av_gc_scan((void**)a, (void**)e);
}
#if defined(__GNUC__) || defined(__clang__)
#define AV_UNLIKELY(x) __builtin_expect(!!(x), 0)
#else
#define AV_UNLIKELY(x) (x)
#endif
static inline void av_wb(const void* p, size_t n) {
  if (AV_UNLIKELY(av_gc_marking)) av_gc_shade(p, n);
}
#else
static void av_pg_heap_free(void) {}
static AV_TLS AvGcEnt** av_gc_work = NULL;
static AV_TLS size_t av_gc_nwork = 0;
/* `av_gc_wcap`: room in the list; `av_gc_ovf`: a marked block did not fit in it, see `av_gc_collect`; one
 * collection at a time in kernels and firmware: not per thread. */
static size_t av_gc_wcap = 0;
static int av_gc_ovf = 0;
static void av_gc_scan(void** lo, void** hi) {
#ifdef AV_GC_STATS
  if (av_gcs_on && hi > lo) av_gcs_words += (size_t)(hi - lo);
#endif
  for (void** q = lo; q < hi; q++) {
    AvGcEnt* e = av_gc_find((uintptr_t)*q);
    if (e && !e->mark) {
      e->mark = 1;
      /* A block without pointers is kept but not looked into */
      if (!e->noptr) { if (av_gc_nwork < av_gc_wcap) av_gc_work[av_gc_nwork++] = e; else av_gc_ovf = 1; }
    }
  }
}
/* Kernels, firmware: one collection marks everything at once, so stores need no barrier. */
static inline void av_wb(const void* p, size_t n) { (void)p; (void)n; }
#endif
/* Several stacks. One record per stack the program runs on, the running one included: its addresses,
 * where its code stood when it was left, the registers it had then. */
#ifdef AV_SMP
/* x86-64 kernels: the records are in a list, `av_ctx0` first; a core's own first stack is the one
 * `stack_switch(0, 0)` goes back to on that core. */
static AvStack* av_stk_list = &av_ctx0;
static size_t av_gc_runs = 0;
static uintptr_t av_smp_apic = 0; /* where the local APIC's registers are (0: x2APIC mode, MSRs) */
static void av_smp_fatal(const char* msg) { fputs(msg, stderr); exit(101); }
static void av_smp_send_nmi(int64_t apic_id) {
  if (av_smp_apic == 0) {
    /* x2APIC mode: one write of the command register (MSR 0x830), the 32-bit APIC id above */
    __asm__ volatile("wrmsr" : : "c"(0x830u), "a"(0x4400u), "d"((uint32_t)apic_id) : "memory");
    return;
  }
  volatile uint32_t* r = (volatile uint32_t*)av_smp_apic;
  while (r[0x300 / 4] & 0x1000) av_cpu_pause();
  r[0x310 / 4] = (uint32_t)apic_id << 24;
  r[0x300 / 4] = 0x4400; /* non-maskable, to that one processor */
  while (r[0x300 / 4] & 0x1000) av_cpu_pause();
}
static void av_smp_stop_world(void) {
  if (!av_smp_on) return;
  int me = (int)av_cpu()->index, n = av_smp_n;
  for (int c = 0; c < n; c++) if (c != me && av_cpus[c].online) av_cpus[c].stop_req = 1;
  for (int c = 0; c < n; c++) if (c != me && av_cpus[c].online) av_smp_send_nmi(av_cpus[c].apic_id);
  for (int c = 0; c < n; c++) {
    if (c == me || !av_cpus[c].online) continue;
    uint64_t spins = 0;
    while (!av_cpus[c].parked) {
      av_cpu_pause();
      /* Asked again now and then: two of these interrupts that come close together count as one */
      if ((++spins & 0xFFFFF) == 0) av_smp_send_nmi(av_cpus[c].apic_id);
      if (spins == ((uint64_t)1 << 31)) av_smp_fatal("fatal: a processor did not stop for the garbage collector (is vector 2 still the runtime's?)\n");
    }
  }
}
static void av_smp_resume_world(void) {
  if (!av_smp_on) return;
  int me = (int)av_cpu()->index, n = av_smp_n;
  for (int c = 0; c < n; c++) if (c != me) av_cpus[c].stop_req = 0;
  for (int c = 0; c < n; c++) if (c != me) while (av_cpus[c].parked) av_cpu_pause();
}
/* The handler of the non-maskable interrupt (vector 2; the entry code of the kernel has put the interrupted
 * code's registers on this stack already). */
AV_IH_ABI void av_smp_nmi(int64_t vector, int64_t code) {
  (void)vector; (void)code;
  if (!av_smp_on) return;
  AvCpu* c = av_cpu();
  while (c->stop_req) {
    jmp_buf regs;
    if (setjmp(regs)) { /* never reached */ }
    char* sp;
    __asm__ volatile("movq %%rsp, %0" : "=r"(sp) : "m"(regs));
    c->parked_sp = sp;
    __atomic_store_n(&c->parked, 1, __ATOMIC_SEQ_CST);
    while (c->stop_req) av_cpu_pause();
    __atomic_store_n(&c->parked, 0, __ATOMIC_SEQ_CST);
  }
}
static void av_gc_scan_from(char* from, char* hi) {
  av_gc_scan((void**)(((uintptr_t)from + sizeof(void*) - 1) & ~(uintptr_t)(sizeof(void*) - 1)), (void**)hi);
}
static AV_NOINLINE void av_gc_scan_stack(void) {
  void* volatile marker = NULL;
  /* Where every core's stack pointer is: this one's, then the stopped ones' */
  static char* sps[AEVIUM_MAX_CPUS];
  static unsigned char found[AEVIUM_MAX_CPUS];
  int n = 0;
  sps[n++] = (char*)&marker;
  if (av_smp_on) {
    int me = (int)av_cpu()->index;
    for (int c = 0; c < av_smp_n; c++) if (c != me && av_cpus[c].online) sps[n++] = av_cpus[c].parked_sp;
  }
  for (int i = 0; i < n; i++) found[i] = 0;
  for (AvStack* s = av_stk_list; s; s = s->next) {
    void* own[3] = { (void*)s->fail_msg.p, s->thrown, s->app_p };
    av_gc_scan(own, own + 3);
    char* at = NULL;
    if (s->lo) for (int i = 0; i < n; i++) if (!found[i] && sps[i] >= s->lo && sps[i] < s->hi) { at = sps[i]; found[i] = 1; break; }
    if (at) { av_gc_scan_from(at, s->hi); continue; }
    if (!s->live || !s->hi || !s->mark) continue;
    av_gc_scan_from(s->lo && s->mark < s->lo ? s->lo : s->mark, s->hi);
    av_gc_scan((void**)&s->regs, (void**)(&s->regs + 1));
  }
  /* A stack pointer in none of them: the stack the program started on (its lowest address is not known) */
  for (int i = 0; i < n; i++) {
    if (found[i]) continue;
    if (!av_ctx0.hi || sps[i] >= av_ctx0.hi || (size_t)(av_ctx0.hi - sps[i]) > ((size_t)64 << 20))
      av_smp_fatal("fatal: the garbage collector found a processor on a stack it does not know (tell it with mem.stackSwitch, or start the core with av_smp_begin)\n");
    av_gc_scan_from(sps[i], av_ctx0.hi);
  }
}
#else
typedef struct { char* lo; char* hi; char* mark; AvFrame* top; int depth; void* handler; jmp_buf regs; int live, first; } AvStack;
static AV_TLS AvStack* av_stk = NULL;
static AV_TLS int av_stk_n = 0, av_stk_cap = 0, av_stk_cur = -1;
#ifdef AV_FIBERS
/* Second call stacks of this thread: record 0 is the thread's own stack, record k the fiber whose handle is k
 * (never used again). state: 1 made or suspended, 2 running, 3 ended. */
typedef struct {
  char* lo; char* hi; char* mark; AvFrame* top; int depth, state, depth_max; void* handler; jmp_buf regs;
  int64_t resumer; void* body; void* sys; char* map; size_t map_n; uintptr_t stack_lo;
} AvFib;
static AV_TLS AvFib* av_fib = NULL;
static AV_TLS int64_t av_fib_n = 0, av_fib_cap = 0, av_fib_cur = 0;
#endif
static AV_NOINLINE void av_gc_scan_stack(void) {
  void* volatile marker = NULL;
  /* The stack grows towards lower addresses on every processor Aevium builds for: x86, ARM, RISC-V */
  void** lo = (void**)(((uintptr_t)&marker + sizeof(void*) - 1) & ~(uintptr_t)(sizeof(void*) - 1));
  av_gc_scan(lo, av_gc_base);
  /* The stacks that wait, each from where it was left, and the registers it had then */
  for (int i = 0; i < av_stk_n; i++) {
    AvStack* s = &av_stk[i];
    if (i == av_stk_cur || !s->hi || !s->mark) continue;
    char* from = s->lo && s->mark < s->lo ? s->lo : s->mark;
    av_gc_scan((void**)(((uintptr_t)from + sizeof(void*) - 1) & ~(uintptr_t)(sizeof(void*) - 1)), (void**)s->hi);
    av_gc_scan((void**)&s->regs, (void**)(&s->regs + 1));
  }
#ifdef AV_FIBERS
  /* Every fiber's function, and every stack of a fiber (or of the thread) that waits */
  for (int64_t i = 0; i < av_fib_n; i++) {
    AvFib* s = &av_fib[i];
    if (s->state != 1 && s->state != 2) continue;
    av_gc_scan(&s->body, &s->body + 1);
    if (i == av_fib_cur || !s->hi || !s->mark) continue;
    char* from = s->lo && s->mark < s->lo ? s->lo : s->mark;
    av_gc_scan((void**)(((uintptr_t)from + sizeof(void*) - 1) & ~(uintptr_t)(sizeof(void*) - 1)), (void**)s->hi);
    av_gc_scan((void**)&s->regs, (void**)(&s->regs + 1));
  }
#endif
}
#endif
#ifdef AV_PAGES
/* The registers, the stacks and the global variables (the roots), looked at. */
static AV_NOINLINE void av_gc_scan_roots(void) {
  jmp_buf regs; /* callee-saved registers, so pointers held only in registers are seen */
  /* Zeroed first: `setjmp` fills only part of it */
  memset(&regs, 0, sizeof regs);
  if (setjmp(regs)) { /* never reached */ }
#if defined(__GNUC__) && !defined(AV_NO_GC) && !(defined(__arm__) && defined(__SOFTFP__))
  /* Not on 32-bit ARM without floating-point registers, a Cortex-M3: clang saves d8-d15 there too, which
   * faults */
  /* Gcc and clang: also store every register a function must preserve in this function's part of the stack,
   * which is scanned below. */
  __builtin_unwind_init();
#endif
  av_gc_scan((void**)&regs, (void**)(&regs + 1));
  av_gc_scan_stack();
  for (size_t i = 0; i < av_gc_nroots; i++) {
    void** lo = (void**)av_gc_roots[i].p;
    av_gc_scan(lo, lo + av_gc_roots[i].n / sizeof(void*));
  }
}
/* A collection in steps (hosted programs). The work of a collection is spread over the allocations:
 * every `av_gc_every` bytes handed out, `av_alloc_ex` does one step (`av_gc_step`): sweep, start, mark or finish. */
/* AV_GC_INCREMENTAL 0 (`-DAV_GC_INCREMENTAL=0`, or the default below): no steps, the whole collection at once
 * when the limit is reached (the page heap step 1). */
#ifndef AV_GC_INCREMENTAL
#define AV_GC_INCREMENTAL 1
#endif
#ifndef AV_GC_SLICE_MAX
#define AV_GC_SLICE_MAX ((size_t)32 << 10) /* words (0.1-0.8 ms: a word that points into a page not in the cache costs most) */
#endif
static AV_TLS size_t av_gc_next = 0, av_gc_trigger = 0, av_gc_every = 0, av_gc_slice = 0, av_gc_sweep_n = 1;
static AV_TLS size_t av_gc_prev_words = 0, av_gc_cyc_words = 0;
static AV_TLS int av_gc_tiny = 0, av_gc_tries = 0;
enum { AV_GCS_PREP, AV_GCS_MARK, AV_GCS_FINAL, AV_GCS_SWEEP };
/* Is there mark work left (on either stack)? */
static inline int av_gc_work_left(void) { return av_gc_nwork || av_gc_nfresh; }
/* Looks at up to `budget` words of the mark stacks. */
static void av_gc_drain(size_t budget) {
  size_t done = 0;
  while (done < budget) {
    AvGcWork e;
    if (av_gc_nwork) e = av_gc_work[--av_gc_nwork];
    else if (av_gc_nfresh) e = av_gc_fresh[--av_gc_nfresh];
    else break;
    size_t k = e.n, left = budget - done;
    if (k > left) {
      /* The rest of a large block later */
      k = left;
      av_gc_push(e.p + k, (e.n - k) * sizeof(void*));
    }
    av_gc_scan(e.p, e.p + k);
    done += k + 1;
  }
  av_gc_cyc_words += done;
}
/* AEVIUM_GC_CHECK=2: after every step of a mark, no block that the mark has looked into may hold a word
 * pointing to a block in use that is not marked. */
static int av_gc_cmp_work(const void* a, const void* b) { const AvGcWork* x = a; const AvGcWork* y = b; return x->p < y->p ? -1 : x->p > y->p; }
static AV_NOINLINE void av_gc_check_black(void) {
  size_t n = av_gc_nwork + av_gc_nfresh;
  AvGcWork* g = (AvGcWork*)malloc((n + 1) * sizeof *g);
  if (!g) return;
  memcpy(g, av_gc_work, av_gc_nwork * sizeof *g);
  memcpy(g + av_gc_nwork, av_gc_fresh, av_gc_nfresh * sizeof *g);
  qsort(g, n, sizeof *g, av_gc_cmp_work);
  void* me = (void*)&av_pg;
  for (AvSpan* s = av_pg.all; s; s = s->next) {
    if (s->noptr) continue;
    for (size_t i = 0; i < s->nblocks; i++) {
      if (!((s->mark[i >> 6] >> (i & 63)) & 1)) continue;
      void** b = (void**)(s->base + i * s->size);
      for (size_t k = 0; k < s->size / sizeof(void*); k++) {
        void** q = b + k;
        /* A word still to be looked at: grey */
        size_t lo = 0, hi = n;
        while (lo < hi) { size_t mid = (lo + hi) / 2; if (g[mid].p <= q) lo = mid + 1; else hi = mid; }
        if (lo && q < g[lo - 1].p + g[lo - 1].n) continue;
        uintptr_t w = (uintptr_t)*q;
        AvSpan* t = av_pg_span(w);
        if (!t || t->owner != me || w - (uintptr_t)t->base >= (uintptr_t)t->nblocks * t->size) continue;
        size_t j = t->nblocks == 1 ? 0 : (size_t)((((uint64_t)(w - (uintptr_t)t->base)) * t->magic) >> 32);
        uint64_t bit = (uint64_t)1 << (j & 63);
        if (t->mark[j >> 6] & bit) continue;
        if (!((t->live[j >> 6] & bit) || j < t->cursor)) continue;
        fprintf(stderr, "fatal: garbage collector check: during a mark, block %p (%zu bytes, looked into already, first word %#llx) holds in word %zu a pointer to block %p (%zu bytes) that is not marked: a store without the write barrier (av_wb)\n",
          (void*)b, s->size, (unsigned long long)(uintptr_t)b[0], k, (void*)(t->base + j * t->size), t->size);
        abort();
      }
    }
  }
  free(g);
}
/* After a mark: the limit of the next cycle, when its mark starts, and the sweep's pace (every span swept
 * before half of the way to that start). */
static void av_gc_pace_sweep(size_t live) {
  av_gc_limit = live * AV_GC_GROW > av_gc_min ? live * AV_GC_GROW : av_gc_min;
  av_gc_trigger = AV_GC_INCREMENTAL ? av_gc_limit / 4 * 3 : av_gc_limit;
  av_gc_every = av_gc_limit / 256;
  if (av_gc_every < 4096) av_gc_every = 4096;
  if (av_gc_every > ((size_t)256 << 10)) av_gc_every = (size_t)256 << 10;
  av_gc_sweep_n = av_pg.nspans / (av_gc_trigger / 2 / av_gc_every + 1) + 1;
  av_gc_sweep_look = 16;
  if (av_gc_tiny) { av_gc_every = 0; av_gc_sweep_n = 1; av_gc_sweep_look = 1; }
}
/* When a mark starts: the words per step and the bytes between steps, so that it ends within AV_GC_WINDOW of
 * the limit handed out, in steps of at most AV_GC_SLICE_MAX. */
#ifndef AV_GC_WINDOW
#define AV_GC_WINDOW 8 /* (an eighth) */
#endif
static void av_gc_pace_mark(void) {
  size_t w = av_gc_prev_words ? av_gc_prev_words : av_gc_trigger / sizeof(void*);
  size_t window = av_gc_limit / AV_GC_WINDOW;
  size_t steps = window / (av_gc_every ? av_gc_every : 1) + 1;
  size_t need = w / steps + w / steps / 2 + 256;
  if (need > AV_GC_SLICE_MAX) {
    /* More often instead of longer */
    size_t e = (size_t)((double)window * (double)AV_GC_SLICE_MAX / ((double)w * 1.5));
    av_gc_every = e < 1024 ? 1024 : e;
    need = AV_GC_SLICE_MAX;
  }
  av_gc_slice = av_gc_tiny ? 8 : need;
}
static void av_gc_mark_begin(void) {
  av_gc_sort();
  av_gc_index();
  av_gc_mbytes = 0; av_gc_fbytes = 0; av_gc_cyc_words = 0; av_gc_nwork = 0; av_gc_nfresh = 0; av_gc_tries = 0;
  av_gc_marking = 1;
  av_gc_pace_mark();
#ifdef AV_GC_STATS
  if (av_gcs_on) { av_gcs_runs++; if (av_gc_n + av_pg.nblocks > av_gcs_maxn) av_gcs_maxn = av_gc_n + av_pg.nblocks; }
#endif
  av_gc_scan_roots();
}
/* The end of a mark (see above); 0: not yet (more mark steps first). */
static int av_gc_mark_end(int force) {
  av_gc_scan_roots();
  av_gc_drain(force ? SIZE_MAX : av_gc_slice);
  if (av_gc_work_left()) {
    if (!force && ++av_gc_tries < 4) return 0;
    av_gc_drain(SIZE_MAX);
  }
  if (av_pg_check) {
    size_t mb = av_gc_mbytes, cw = av_gc_cyc_words;
    for (AvSpan* s = av_pg.all; s; s = s->next) { memcpy(s->chk, s->mark, sizeof s->mark); memset(s->mark, 0, sizeof s->mark); }
    for (size_t i = 0; i < av_gc_n; i++) { av_gc_ents[i].chk = av_gc_ents[i].mark; av_gc_ents[i].mark = 0; }
    av_gc_verify = 1;
    av_gc_scan_roots();
    av_gc_drain(SIZE_MAX);
    av_gc_verify = 0;
    for (AvSpan* s = av_pg.all; s; s = s->next) memcpy(s->mark, s->chk, sizeof s->mark);
    for (size_t i = 0; i < av_gc_n; i++) av_gc_ents[i].mark = av_gc_ents[i].chk;
    av_gc_mbytes = mb; av_gc_cyc_words = cw;
#ifdef AV_GC_STATS
    av_gcs_checks++;
#endif
  }
  /* The table's blocks (messages): the dead ones freed; the kept ones that were sorted stay first */
  size_t keep = 0, sorted = 0;
  for (size_t i = 0; i < av_gc_n; i++) {
    if (av_gc_ents[i].mark) { av_gc_ents[i].mark = 0; if (i < av_gc_nfind) sorted++; av_gc_ents[keep++] = av_gc_ents[i]; }
    else {
#ifdef AV_TASKS
      if (av_gc_ents[i].fin) av_task_fin(av_gc_ents[i].p);
#endif
      free(av_gc_ents[i].p);
    }
  }
  av_gc_n = keep; av_gc_sorted = sorted; av_gc_nfind = 0;
  free(av_gc_idx); av_gc_idx = NULL;
  /* The flip */
  AV_SX_BUMP();
  av_gc_marking = 0;
  memset(av_pg.cur, 0, sizeof av_pg.cur);
  memset(av_pg.part, 0, sizeof av_pg.part);
  av_pg.sweep_next = av_pg.all;
  av_pg.nblocks = 0;
  /* What lived when the mark began; the blocks made during it count from the next mark on */
  size_t live = av_gc_mbytes - av_gc_fbytes;
  av_gc_prev_words = av_gc_cyc_words;
  av_gc_bytes = 0;
#ifdef AV_GC_STATS
  if (av_gcs_on && live > av_gcs_maxlive) av_gcs_maxlive = live;
#endif
  av_gc_pace_sweep(live);
  return 1;
}
/* One step of a collection (see above), from `av_alloc_ex`. */
static AV_NOINLINE void av_gc_collect(void);
static AV_NOINLINE void av_gc_step(void) {
  if (!av_gc_base || av_gc_busy) return;
#if !AV_GC_INCREMENTAL
  /* The stop-the-world collector: everything at once at the limit */
  if (av_gc_bytes >= av_gc_trigger) av_gc_collect(); else av_gc_next = av_gc_trigger;
  if (av_pg_ndoom) av_pg_trim_some(SIZE_MAX);
  return;
#endif
  av_gc_busy = 1;
#ifdef AV_GC_STATS
  double t0 = av_gcs_on ? av_gcs_now() : 0;
#endif
  int kind = -1;
  if (av_pg.sweep_next) { av_pg_sweep_some(av_gc_sweep_n); kind = AV_GCS_SWEEP; }
  else if (av_gc_marking) {
    av_gc_drain(av_gc_tiny ? 8 : av_gc_bytes > av_gc_limit ? AV_GC_SLICE_MAX : av_gc_slice);
    kind = AV_GCS_MARK;
    if (!av_gc_work_left() && av_gc_mark_end(0)) kind = AV_GCS_FINAL;
  } else if (av_gc_bytes >= av_gc_trigger) { av_gc_mark_begin(); kind = AV_GCS_PREP; }
  else if (av_pg_ndoom) { av_pg_trim_some(AV_PG_TRIM_SLICE); kind = AV_GCS_SWEEP; }
  /* No catching up by stepping more often when a mark is late: tried, it made frames of a frame loop take
   * hundreds of steps, 10 ms */
  av_gc_next = av_gc_bytes + av_gc_every;
  if (!av_gc_marking && !av_pg.sweep_next && !av_pg_ndoom && av_gc_next < av_gc_trigger) av_gc_next = av_gc_trigger;
#ifdef AV_GC_STATS
  if (av_gcs_on && kind >= 0) av_gcs_record(kind, av_gcs_now() - t0);
#endif
  if (av_pg_check == 2 && av_gc_marking) av_gc_check_black();
  av_gc_busy = 0;
}
/* A whole collection now (when the system has no memory left): the sweep that waits, the mark (or the rest of
 * it), and every span swept. */
static AV_NOINLINE void av_gc_collect(void) {
  if (!av_gc_base || av_gc_busy) return;
  av_gc_busy = 1;
#ifdef AV_GC_STATS
  double t0 = av_gcs_on ? av_gcs_now() : 0;
#endif
  av_pg_sweep_some(SIZE_MAX);
  if (!av_gc_marking) av_gc_mark_begin();
  av_gc_drain(SIZE_MAX);
  av_gc_mark_end(1);
  av_pg_sweep_some(SIZE_MAX);
  av_gc_next = av_gc_trigger;
#ifdef AV_GC_STATS
  if (av_gcs_on) av_gcs_record(AV_GCS_FINAL, av_gcs_now() - t0);
#endif
  av_gc_busy = 0;
}
#else
/* Kernels and firmware: a collection at once. */
static AV_NOINLINE void av_gc_collect(void) {
  if (!av_gc_base || av_gc_busy) return;
  av_gc_busy = 1;
#ifdef AV_SMP
  /* The caller holds `av_rt`: no other core is inside the allocator or these tables */
  av_smp_stop_world();
#endif
  jmp_buf regs; /* callee-saved registers, so pointers held only in registers are seen */
  if (setjmp(regs)) { /* never reached */ }
#if defined(__GNUC__) && !defined(AV_NO_GC) && !(defined(__arm__) && defined(__SOFTFP__))
  /* As in `av_gc_scan_roots` */
  __builtin_unwind_init();
#endif
  av_gc_sort();
  av_gc_index();
  /* The list of marked blocks still to look into. */
  static AvGcEnt* av_gc_spare[64];
  av_gc_work = malloc((av_gc_n + 1) * sizeof *av_gc_work);
  av_gc_wcap = av_gc_n + 1;
  int spare = !av_gc_work;
  if (spare) { av_gc_work = av_gc_spare; av_gc_wcap = sizeof av_gc_spare / sizeof *av_gc_spare; }
  av_gc_nwork = 0; av_gc_ovf = 0;
  av_gc_scan((void**)&regs, (void**)(&regs + 1));
  av_gc_scan_stack();
  for (size_t i = 0; i < av_gc_nroots; i++) {
    void** lo = (void**)av_gc_roots[i].p;
    av_gc_scan(lo, lo + av_gc_roots[i].n / sizeof(void*));
  }
  for (;;) {
    while (av_gc_nwork) {
      AvGcEnt* e = av_gc_work[--av_gc_nwork];
      av_gc_scan((void**)e->p, (void**)e->p + e->n / sizeof(void*));
    }
    if (!av_gc_ovf) break;
    av_gc_ovf = 0;
    for (size_t i = 0; i < av_gc_n; i++) {
      AvGcEnt* e = &av_gc_ents[i];
      if (!e->mark || e->noptr) continue;
      av_gc_scan((void**)e->p, (void**)e->p + e->n / sizeof(void*));
      while (av_gc_nwork) { AvGcEnt* w = av_gc_work[--av_gc_nwork]; av_gc_scan((void**)w->p, (void**)w->p + w->n / sizeof(void*)); }
    }
  }
  if (!spare) free(av_gc_work);
  free(av_gc_idx); av_gc_idx = NULL;
  size_t keep = 0, live = 0;
  for (size_t i = 0; i < av_gc_n; i++) {
    if (av_gc_ents[i].mark) { av_gc_ents[i].mark = 0; live += av_gc_ents[i].n; av_gc_ents[keep++] = av_gc_ents[i]; }
    else {
#ifdef AV_TASKS
      if (av_gc_ents[i].fin) av_task_fin(av_gc_ents[i].p);
#endif
      free(av_gc_ents[i].p);
    }
  }
  av_gc_n = keep;
  av_gc_sorted = keep; /* (the kept blocks stay in address order) */
  av_gc_bytes = 0;
  av_gc_limit = live * AV_GC_GROW > av_gc_min ? live * AV_GC_GROW : av_gc_min;
#ifdef AV_SMP
  av_gc_runs++;
  av_smp_resume_world();
#endif
  av_gc_busy = 0;
}
#endif
#if defined(AV_PAGES) && defined(AV_TASKS)
static void* av_msg_alloc(size_t n, unsigned char flags);
#endif
/* flags: 1 the block holds no pointers, 2 it has a finalizer, `av_alloc_fin`. */
/* process.allocCount / allocBytes: every block taken here and its bytes. */
static uint64_t av_tally_n = 0, av_tally_bytes = 0;
static void* av_alloc_ex(size_t n, unsigned char flags) {
  if (n == 0) n = 1;
  AV_RT_LOCK();
  av_tally_n++; av_tally_bytes += n;
#ifdef AV_PAGES
  if (av_gc_base && (av_gc_bytes += n) > av_gc_next) av_gc_step();
#else
  if (av_gc_base && (av_gc_bytes += n) > av_gc_limit) av_gc_collect();
#endif
#ifdef AV_PAGES
  if (av_gc_base && !av_gc_busy) {
    void* q = av_pg_alloc(n, flags);
    if (!q) { av_gc_collect(); q = av_pg_alloc(n, flags); if (!q) av_gc_oom(); }
    AV_RT_UNLOCK();
    return q;
  }
#ifdef AV_TASKS
  /* While a message is made, `av_gc_busy`: a block of the message, aevium_tasks.h */
  if (av_gc_base) { void* q = av_msg_alloc(n, flags); AV_RT_UNLOCK(); return q; }
#endif
#endif
  void* p = malloc(n);
  if (!p) { av_gc_collect(); p = malloc(n); if (!p) av_gc_oom(); }
  if (av_gc_base) {
#ifdef AEVIUM_FREESTANDING
    /* A fixed heap and many small blocks (kernels and firmware) */
    int grow = av_gc_n == av_gc_cap;
    if (grow && av_gc_cap * 2 * sizeof *av_gc_ents > (size_t)AEVIUM_HEAP_SIZE / 16 && av_gc_bytes > n) {
      av_gc_collect();
      grow = av_gc_n > av_gc_cap / 4 * 3;
    }
    if (grow) {
#ifdef AEVIUM_FIRMWARE
      /* firmware: a heap of a few KiB; the table starts small */
      size_t cap = av_gc_cap ? av_gc_cap * 2 : 32;
#else
      size_t cap = av_gc_cap ? av_gc_cap * 2 : 1024;
#endif
      AvGcEnt* t = realloc(av_gc_ents, cap * sizeof *t);
      /* No room for the larger table: collect, then the table may not need to grow at all. */
      if (!t) {
        av_gc_collect();
        if (av_gc_n < av_gc_cap) { t = av_gc_ents; cap = av_gc_cap; }
        else t = realloc(av_gc_ents, cap * sizeof *t);
        if (!t) av_gc_oom();
      }
      av_gc_ents = t; av_gc_cap = cap;
    }
#else
    if (av_gc_n == av_gc_cap) {
      av_gc_cap = av_gc_cap ? av_gc_cap * 2 : 1024;
      av_gc_ents = realloc(av_gc_ents, av_gc_cap * sizeof *av_gc_ents);
      if (!av_gc_ents) av_gc_oom();
    }
#endif
    AvGcEnt* e = &av_gc_ents[av_gc_n++];
    e->p = p; e->n = n; e->mark = 0; e->fin = (flags >> 1) & 1; e->noptr = flags & 1;
  }
  AV_RT_UNLOCK();
  return p;
}
static void* av_alloc(size_t n) { return av_alloc_ex(n, 0); }
/* The bytes of `n` elements of `esz` bytes each, for an allocation: a size that memory cannot have ends the
 * program as a full memory does, instead of coming out small and being written past. */
static inline size_t av_room(int64_t n, int64_t esz) {
  uint64_t a = (uint64_t)n, b = (uint64_t)esz;
  if ((a | b) >= (uint64_t)1 << (sizeof(size_t) * 4) && b && a > (uint64_t)(SIZE_MAX / 2) / b) av_gc_oom();
  return (size_t)(a * b);
}
static int64_t av_tally_count(void) { return (int64_t)av_tally_n; }
static int64_t av_tally_size(void) { return (int64_t)av_tally_bytes; }
/* A block that will never hold a pointer to another block: the collector keeps it while something points to
 * it but does not read what is in it. */
static void* av_alloc_raw(size_t n) { return av_alloc_ex(n, 1); }
/* Room for `n` bytes of an array's elements: elements smaller than a pointer cannot hold one (`u8[]`,
 * `i32[]`, `boolean[]`, ...). */
static void* av_alloc_elems(size_t n, int64_t esz) { return av_alloc_ex(n, esz < (int64_t)sizeof(void*)); }
#ifdef AV_TASKS
/* A block that `av_task_fin` is told about when the collector frees it (the handle of a channel or a task,
 * which counts the handles that point to it). */
static void* av_alloc_fin(size_t n) { return av_alloc_ex(n, 2); }
#endif
/* Called first thing in `main` with the address of one of its locals. */
static void av_gc_start(void** base) {
  const char* off = getenv("AEVIUM_GC");
  if (off && off[0] == '0') return;
#ifdef AV_NO_GC
  (void)base;
  return;
#endif
  av_gc_base = base;
#ifdef AV_SMP
  av_ctx0.hi = (char*)base;
#endif
  av_gc_sorted = 0;
#ifdef AV_GC_STATS
  /* Printed by the thread that ends the program, the main one: tasks count only for themselves */
  if (getenv("AEVIUM_GC_STATS")) { static int registered = 0; av_gcs_on = 1; if (!registered) { registered = 1; atexit(av_gcs_print); } }
#endif
#ifdef AV_PAGES
  av_pg_init();
  /* Collect after AV_GC_MIN bytes, or AV_GC_GROW times the live bytes, have been handed out. */
  av_gc_min = AV_GC_MIN; av_gc_limit = av_gc_min;
  { const char* ck = getenv("AEVIUM_GC_CHECK"); if (ck && (ck[0] == '1' || ck[0] == '2')) av_pg_check = ck[0] - '0'; }
#endif
#ifdef AEVIUM_FREESTANDING
  /* A small fixed heap: collect after a quarter of it has been handed out. */
  av_gc_min = (size_t)AEVIUM_HEAP_SIZE / 4; av_gc_limit = av_gc_min;
#ifdef AEVIUM_GC_STRESS
  av_gc_min = 1 << 12; av_gc_limit = av_gc_min;
#endif
#endif
  if (getenv("AEVIUM_GC_STRESS")) {
    av_gc_min = 1 << 12; av_gc_limit = av_gc_min;
#ifdef AV_PAGES
    av_gc_tiny = 1;
#endif
  }
#ifdef AV_PAGES
  av_gc_prev_words = 0;
  av_gc_pace_sweep(0);
  av_gc_next = av_gc_trigger;
#endif
}
#ifdef AV_PAGES
/* tasks: after `av_gc_start`, when the task's own smaller minimum is set. */
static void av_gc_repace(void) { av_gc_pace_sweep(0); av_gc_next = av_gc_trigger; }
#else
static void av_gc_repace(void) {}
/* No caller: kept so that kernels and firmware compile to the same text as before. */
static void av_gc_adopted(size_t from) { (void)from; }
#endif

static char av_out[1 << 16];
static size_t av_out_len = 0;
static void av_flush_held(void) {
  if (av_out_len) fwrite(av_out, 1, av_out_len, stdout);
  fflush(stdout);
  av_out_len = 0;
}
/* With tasks, the buffer is shared by all of them: what one task printed before another is also written
 * before it. */
static void av_flush(void) { AV_OUT_LOCK(); av_flush_held(); AV_OUT_UNLOCK(); }
static void av_write(AvStr s) {
#ifdef AEVIUM_FREESTANDING
  /* Nothing is held back: on bare hardware every byte should reach the screen at once. */
  fwrite(s.p, 1, (size_t)s.len, stdout);
  return;
#endif
  AV_OUT_LOCK();
  if (av_out_len + (size_t)s.len > sizeof av_out) {
    av_flush_held();
    if ((size_t)s.len > sizeof av_out) { fwrite(s.p, 1, (size_t)s.len, stdout); AV_OUT_UNLOCK(); return; }
  }
  memcpy(av_out + av_out_len, s.p, (size_t)s.len);
  av_out_len += (size_t)s.len;
  AV_OUT_UNLOCK();
}

static int av_use_color(void) { return av_isatty(2) && !getenv("NO_COLOR"); }
static const char* av_c(const char* code) { return av_use_color() ? code : ""; }

static void av_code_frame(int file, int line, int col) {
  FILE* f = fopen(av_file_paths[file], "rb");
  if (!f) return;
  char buf[4096];
  int n = 1;
  while (fgets(buf, sizeof buf, f)) {
    if (n == line) {
      size_t l = strlen(buf);
      while (l && (buf[l - 1] == '\n' || buf[l - 1] == '\r')) buf[--l] = 0;
      int w = line >= 100 ? (int)snprintf(NULL, 0, "%d", line) : 2;
      int len = 1, i = col - 1;
      if (i >= 0 && (size_t)i < l) {
        int j = i;
        while ((size_t)j < l && (buf[j] == '_' || (buf[j] >= 'a' && buf[j] <= 'z') || (buf[j] >= 'A' && buf[j] <= 'Z') || (j > i && buf[j] >= '0' && buf[j] <= '9'))) j++;
        if (j > i) len = j - i;
      }
      fprintf(stderr, "%*s %s|%s\n", w, "", av_c("\x1b[1;34m"), av_c("\x1b[0m"));
      fprintf(stderr, "%s%*d |%s %s\n", av_c("\x1b[1;34m"), w, line, av_c("\x1b[0m"), buf);
      fprintf(stderr, "%*s %s|%s %*s%s", w, "", av_c("\x1b[1;34m"), av_c("\x1b[0m"), col - 1, "", av_c("\x1b[1;31m"));
      for (int k = 0; k < len; k++) fputc('^', stderr);
      fprintf(stderr, "%s\n", av_c("\x1b[0m"));
      break;
    }
    n++;
  }
  fclose(f);
}

/* try/catch: a stack of setjmp handlers. Panics and throws jump to the innermost one. */
#if !defined(AEVIUM_FREESTANDING) && !defined(AV_NO_UNWIND)
#include <setjmp.h>
#endif /* !AEVIUM_FREESTANDING */
typedef struct AvHandler { jmp_buf jb; struct AvHandler* prev; AvFrame* top; int depth; } AvHandler;
#ifndef AV_SMP
static AV_TLS AvHandler* av_handler = NULL;
#endif

/* `mem.stackSwitch(base, limit)`, called right before a scheduler switches to the stack whose highest address
 * is `base`. */
static void av_panic(const char* msg);
#ifdef AV_SMP
/* x86-64 kernels: the same two functions over the list of records (see "several stacks" above). */
/* The first 16 records come from a fixed pool: a kernel on one processor that has not set up the kernel's SMP
 * library has no heap lock, and a timer interrupt that switches to a new thread must not allocate. */
static AvStack av_stk_pool[16];
static unsigned char av_stk_pool_used[16];
static AvStack* av_stk_new(char* lo, char* hi) {
  AvStack* s = NULL;
  for (int i = 0; i < 16 && !s; i++) if (!av_stk_pool_used[i]) { av_stk_pool_used[i] = 1; s = &av_stk_pool[i]; }
  if (!s) s = malloc(sizeof *s);
  if (!s) av_gc_oom();
  memset(s, 0, sizeof *s);
  s->lo = lo; s->hi = hi; s->mark = hi; s->live = 1;
  AvStack* last = av_stk_list;
  while (last->next) last = last->next;
  last->next = s;
  return s;
}
static void av_stk_drop(AvStack* s) {
  if (s == &av_ctx0) { s->hi = NULL; s->mark = NULL; return; }
  for (AvStack* p = av_stk_list; p; p = p->next) {
    if (p->next != s) continue;
    p->next = s->next;
    if (s >= av_stk_pool && s < av_stk_pool + 16) av_stk_pool_used[s - av_stk_pool] = 0; else free(s);
    return;
  }
}
static AV_NOINLINE void av_stack_switch(int64_t base, int64_t limit) {
  volatile char room[2048];
  memset((void*)room, 0, sizeof room);
  AV_RT_LOCK();
  AvCpu* cpu = av_smp_on ? av_cpu() : &av_cpus[0];
  if (cpu->zombie) { av_stk_drop((AvStack*)cpu->zombie); cpu->zombie = NULL; }
  AvStack* s = av_ctx();
  if (!s->live) {
    cpu->zombie = s;
  } else {
    s->mark = (char*)room;
    if (setjmp(s->regs)) { /* never reached */ }
  }
  AvStack* t = NULL;
  for (AvStack* k = av_stk_list; k; k = k->next) {
    if (!k->live) continue;
    if (base ? k->hi == (char*)(uintptr_t)base && !k->first : k->first == (int)cpu->index + 1) { t = k; break; }
  }
  if (!t && !base) { AV_RT_UNLOCK(); av_panic("mem.stackSwitch(0, 0): this processor's own stack has ended"); }
  if (!t) t = av_stk_new((char*)(uintptr_t)limit, (char*)(uintptr_t)base);
  if (av_smp_on) cpu->ctx = t; else av_ctx_cur = t;
  AV_RT_UNLOCK();
}
static void av_stack_forget(int64_t base) {
  AV_RT_LOCK();
  AvStack* cur = av_ctx();
  if (base == 0) {
    cur->live = 0;
  } else {
    for (AvStack* k = av_stk_list; k; k = k->next) {
      if (!k->live || k->first || k->hi != (char*)(uintptr_t)base) continue;
      int running = k == cur;
      for (int c = 0; av_smp_on && c < av_smp_n; c++) if (av_cpus[c].ctx == (void*)k) running = 1;
      if (running) k->live = 0; else av_stk_drop(k);
      break;
    }
  }
  AV_RT_UNLOCK();
}
static int av_frame_here(AvFrame* f) {
  if (!f) return 0;
  AvStack* s = av_ctx();
  char* p = (char*)f;
  if (s->lo) return p >= s->lo && p < s->hi;
  for (AvStack* k = av_stk_list; k; k = k->next) if (k != s && k->lo && p >= k->lo && p < k->hi) return 0;
  return 1;
}
#else
static int av_stk_add(char* lo, char* hi) {
  if (av_stk_n == av_stk_cap) {
    av_stk_cap = av_stk_cap ? av_stk_cap * 2 : 16;
    av_stk = realloc(av_stk, (size_t)av_stk_cap * sizeof *av_stk);
    if (!av_stk) av_gc_oom();
  }
  AvStack* s = &av_stk[av_stk_n];
  memset(s, 0, sizeof *s);
  s->lo = lo; s->hi = hi; s->mark = hi; s->live = 1;
  return av_stk_n++;
}
static void av_stk_remove(int i) {
  av_stk_n--;
  if (i != av_stk_n) { av_stk[i] = av_stk[av_stk_n]; if (av_stk_cur == av_stk_n) av_stk_cur = i; }
}
static AV_NOINLINE void av_stack_switch(int64_t base, int64_t limit) {
  volatile char room[2048];
  memset((void*)room, 0, sizeof room);
  if (av_stk_cur < 0) { av_stk_cur = av_stk_add(NULL, (char*)av_gc_base); av_stk[av_stk_cur].first = 1; } /* (the program's own stack) */
  AvStack* s = &av_stk[av_stk_cur];
  if (!s->live) {
    av_stk_remove(av_stk_cur);
  } else {
    s->mark = (char*)room; s->top = av_top; s->depth = av_depth; s->handler = av_handler;
    if (setjmp(s->regs)) { /* never reached */ }
  }
  int k = -1;
  for (int i = 0; i < av_stk_n; i++) {
    if (base ? av_stk[i].hi == (char*)(uintptr_t)base && !av_stk[i].first : av_stk[i].first) { k = i; break; }
  }
  if (k < 0 && !base) av_panic("mem.stackSwitch(0, 0): the program's own stack has ended");
  if (k < 0) k = av_stk_add((char*)(uintptr_t)limit, (char*)(uintptr_t)base);
  av_stk_cur = k;
  AvStack* t = &av_stk[k];
  av_top = t->top; av_depth = t->depth; av_handler = (AvHandler*)t->handler;
  /* NULL: the collector is off, and stays off */
  if (av_gc_base) av_gc_base = (void**)t->hi;
}
/* `mem.stackForget(base)`: the stack has ended (or is given to a new thread): its record goes, with what it
 * counted. */
static void av_stack_forget(int64_t base) {
  for (int i = 0; i < av_stk_n; i++) {
    if ((base == 0 && i == av_stk_cur) || (base != 0 && av_stk[i].hi == (char*)(uintptr_t)base)) {
      if (i == av_stk_cur) av_stk[i].live = 0; else av_stk_remove(i);
      return;
    }
  }
}
/* Is the call frame `f` on the stack that runs now? */
static int av_frame_here(AvFrame* f) {
  if (!f || av_stk_n == 0 || av_stk_cur < 0) return f != NULL;
  AvStack* s = &av_stk[av_stk_cur];
  char* p = (char*)f;
  if (!s->first) return p >= s->lo && p < s->hi;
  for (int i = 0; i < av_stk_n; i++) if (i != av_stk_cur && p >= av_stk[i].lo && p < av_stk[i].hi) return 0;
  return 1;
}
#endif
#ifndef AV_SMP
static AV_TLS AvStr av_fail_msg;     /* message of the panic or thrown Error */
static AV_TLS void* av_thrown = NULL; /* the thrown Error object (NULL for panics) */
#endif
static AvStr av_copy(const char* s, int64_t n);
static void av_fail(const char* kind, AvStr msg, void* thrown);
static void av_panic_str(AvStr msg) { av_fail("panic", msg, NULL); }
static void av_throw(void* err, AvStr msg) { av_fail("error", msg, err); }
/* Where the last caught error happened: a copy of the innermost call frames (as many as a report shows). */
static AV_TLS AvFrame av_saved[48];
#ifdef AV_SMP
static int av_saved_n = 0, av_saved_depth = 0;
#else
static AV_TLS int av_saved_n = 0, av_saved_depth = 0, av_passing_on = 0;
#endif
static void av_rethrow(void) { av_passing_on = 1; av_fail(av_thrown ? "error" : "panic", av_fail_msg, av_thrown); }
/* A checker-made interface adapter (`Type.__if_<I>_<m>`): hidden from stack traces. Written out because
 * freestanding builds have no strstr. */
static int av_is_iface_adapter(const char* fn) {
  for (; fn && *fn; fn++) {
    if (fn[0] == '.' && fn[1] == '_' && fn[2] == '_' && fn[3] == 'i' && fn[4] == 'f' && fn[5] == '_') return 1;
  }
  return 0;
}

static void av_fail(const char* kind, AvStr msg, void* thrown) {
  int passing_on = av_passing_on;
  av_passing_on = 0;
#ifdef AV_TASKS
  av_msg_abort();
#endif
  if (av_handler) {
    if (!passing_on) {
      int n = 0;
      for (AvFrame* f = av_top; f && n < 48 && av_frame_here(f); f = f->prev) av_saved[n++] = *f;
      for (int i = 0; i < n; i++) av_saved[i].prev = i + 1 < n ? &av_saved[i + 1] : NULL;
      av_saved_n = n; av_saved_depth = av_depth;
    }
    av_fail_msg = av_copy(msg.p, msg.len);
    av_thrown = thrown;
    av_top = av_handler->top;
    av_depth = av_handler->depth;
#if defined(_WIN64) && !defined(AEVIUM_FREESTANDING)
    /* On a stack of a scheduler's own (`mem.stackSwitch`), Windows' unwinding `longjmp` would stop the
     * program: a plain jump. */
    if (av_stk_n) ((_JUMP_BUFFER*)av_handler->jb)->Frame = 0;
#endif
    longjmp(av_handler->jb, 1);
  }
  if (passing_on && av_saved_n) { av_top = av_saved; av_depth = av_saved_depth; }
  av_flush();
  fprintf(stderr, "\n%s%s%s%s: %.*s%s\n", av_c("\x1b[1;31m"), kind, av_c("\x1b[0m"), av_c("\x1b[1m"), (int)msg.len, msg.p, av_c("\x1b[0m"));
  /* An error inside a library module written in Aevium (path `<internal>/...`) is shown where the program
   * called into the library. */
  AvFrame* at = av_top;
  while (at && at->at && av_file_paths[av_sites[at->at].file][0] == '<' && at->prev && av_frame_here(at->prev) && at->prev->at) at = at->prev;
  if (at && at->at) {
    const AvSite* s = &av_sites[at->at];
    fprintf(stderr, " %s-->%s %s:%d:%d\n", av_c("\x1b[1;34m"), av_c("\x1b[0m"), av_file_names[s->file], s->line, s->col);
    av_code_frame(s->file, s->line, s->col);
  }
  fprintf(stderr, "\n%sstack trace%s %s(most recent call first)%s:\n", av_c("\x1b[1m"), av_c("\x1b[0m"), av_c("\x1b[2m"), av_c("\x1b[0m"));
  int i = 0;
  for (AvFrame* f = av_top; f && av_frame_here(f); f = f->prev) {
    if (!f->at || av_is_iface_adapter(av_sites[f->at].fn)) continue; /* (checker-made interface adapters) */
    const AvSite* s = &av_sites[f->at];
    if (i == 40) { fprintf(stderr, "      ... %d more frames\n", av_depth - 40); break; }
    fprintf(stderr, "  %s%3d:%s %s%-16s%s %sat%s %s:%d:%d\n", av_c("\x1b[2m"), i++, av_c("\x1b[0m"), av_c("\x1b[1;36m"), s->fn,
            av_c("\x1b[0m"), av_c("\x1b[2m"), av_c("\x1b[0m"), av_file_names[s->file], s->line, s->col);
  }
  exit(101);
}
static void av_panic(const char* msg) { av_panic_str((AvStr){ msg, (int64_t)strlen(msg) }); }
/* Freestanding code: the object a method is called on, or a panic when it is `null`. */
static void* av_nn(void* p, const char* msg) { if (!p) av_panic(msg); return p; }
static void av_panicf(const char* fmt, long long a, long long b) {
  static AV_TLS char buf[256];
  snprintf(buf, sizeof buf, fmt, a, b);
  av_panic(buf);
}

#define AV_MAX_DEPTH 20000
/* `name` is for the reader of the C: the places in `av_sites` carry the function's name. */
#define AV_ENTER(name) AvFrame av__f = { 0, av_top }; av_top = &av__f; \
  if (++av_depth > AV_MAX_DEPTH) av_panic("stack overflow (too much recursion)")
#define AV_LEAVE() (av_top = av__f.prev, av_depth--)
/* `k`: the place's index in `av_sites`. */
#define AV_AT(k) (av__f.at = (k))

#ifdef AV_FIBERS
/* Second call stacks. `fiber.make` gives a fiber a stack of its own and a record. */
static AV_TLS int av_depth_max = AV_MAX_DEPTH;
static AV_TLS uintptr_t av_stack_lo = 0; /* where a frame is an overflow on this stack (0: nowhere) */
#define AV_FIB_RESERVE ((uintptr_t)8 << 20)
#undef AV_ENTER
#define AV_ENTER(name) AvFrame av__f = { 0, av_top }; av_top = &av__f; \
  if (++av_depth > av_depth_max || (av_stack_lo && (uintptr_t)&av__f - av_stack_lo + AV_FIB_RESERVE < AV_FIB_RESERVE)) av_panic("stack overflow (too much recursion)")
/* `av_stack_lo` 0: no limit by address. */
#define AV_FIB_GUARD ((size_t)1 << 20)
/* A program with callbacks: aevium_ml.h refuses fibers on a thread C made, which runs one call of a callback,
 * and as the main task with the main thread's records. */
#ifndef AV_FIB_THREAD
#define AV_FIB_THREAD(what) ((void)0)
#endif
static void av_fib_main(void);
static uintptr_t av_fib_kept(uintptr_t size) { return size / 16 > ((uintptr_t)64 << 10) ? size / 16 : ((uintptr_t)64 << 10); }
#ifdef _WIN32
__declspec(dllimport) void* __stdcall CreateFiberEx(size_t, size_t, unsigned long, void (__stdcall*)(void*), void*);
__declspec(dllimport) void __stdcall DeleteFiber(void*);
__declspec(dllimport) void* __stdcall ConvertThreadToFiber(void*);
__declspec(dllimport) void __stdcall SwitchToFiber(void*);
__declspec(dllimport) void __stdcall GetCurrentThreadStackLimits(uintptr_t*, uintptr_t*);
static void __stdcall av_fib_start(void* arg) { (void)arg; av_fib_main(); }
static int av_fib_sys_new(AvFib* t, size_t size) {
  t->sys = CreateFiberEx((size_t)64 << 10, size, 0, av_fib_start, NULL);
  return t->sys != NULL;
}
static int av_fib_sys_init(AvFib* z) { z->sys = ConvertThreadToFiber(NULL); return z->sys != NULL; }
static void av_fib_sys_free(AvFib* t) { DeleteFiber(t->sys); t->sys = NULL; }
static AV_NOINLINE char* av_fib_here(void) { volatile char c = 0; return (char*)(uintptr_t)&c; }
/* The registers a function keeps, where the collector sees them: `setjmp` into the record, and on gcc / clang
 * also on this stack; `mark` is below this frame. */
static AV_NOINLINE void av_fib_sys_switch(AvFib* s, AvFib* t) {
  if (setjmp(s->regs)) { /* never reached */ }
#if defined(__GNUC__)
  __builtin_unwind_init();
#endif
  s->mark = av_fib_here();
  SwitchToFiber(t->sys);
}
/* A new fiber's stack is known when it first runs. */
static void av_fib_sys_started(AvFib* t) {
  uintptr_t lo = 0, hi = 0;
  GetCurrentThreadStackLimits(&lo, &hi);
  t->lo = (char*)lo; t->hi = (char*)hi; t->stack_lo = lo + av_fib_kept(hi - lo);
}
#else
#if !defined(__x86_64__) && !defined(__aarch64__) && !defined(__i386__)
#error "internal.fiber: no stack switch for this processor yet (x86-64, arm64 and i386 have one)"
#endif
#if defined(__APPLE__)
#define AV_FIB_SYM(n) "_" #n
#else
#define AV_FIB_SYM(n) #n
#endif
void av_fib_swap(char** save, char* to);
#if defined(__x86_64__)
__asm__(".text\n.globl " AV_FIB_SYM(av_fib_swap) "\n.p2align 4\n" AV_FIB_SYM(av_fib_swap) ":\n"
        "  pushq %rbp\n  pushq %rbx\n  pushq %r12\n  pushq %r13\n  pushq %r14\n  pushq %r15\n"
        "  movq %rsp, (%rdi)\n  movq %rsi, %rsp\n"
        "  popq %r15\n  popq %r14\n  popq %r13\n  popq %r12\n  popq %rbx\n  popq %rbp\n  ret\n");
#elif defined(__aarch64__)
__asm__(".text\n.globl " AV_FIB_SYM(av_fib_swap) "\n.p2align 4\n" AV_FIB_SYM(av_fib_swap) ":\n"
        "  sub sp, sp, #176\n  stp x19, x20, [sp, #0]\n  stp x21, x22, [sp, #16]\n  stp x23, x24, [sp, #32]\n"
        "  stp x25, x26, [sp, #48]\n  stp x27, x28, [sp, #64]\n  stp x29, x30, [sp, #80]\n"
        "  stp d8, d9, [sp, #96]\n  stp d10, d11, [sp, #112]\n  stp d12, d13, [sp, #128]\n  stp d14, d15, [sp, #144]\n"
        "  mov x9, sp\n  str x9, [x0]\n  mov sp, x1\n"
        "  ldp x19, x20, [sp, #0]\n  ldp x21, x22, [sp, #16]\n  ldp x23, x24, [sp, #32]\n"
        "  ldp x25, x26, [sp, #48]\n  ldp x27, x28, [sp, #64]\n  ldp x29, x30, [sp, #80]\n"
        "  ldp d8, d9, [sp, #96]\n  ldp d10, d11, [sp, #112]\n  ldp d12, d13, [sp, #128]\n  ldp d14, d15, [sp, #144]\n"
        "  add sp, sp, #176\n  ret\n");
#else
__asm__(".text\n.globl " AV_FIB_SYM(av_fib_swap) "\n.p2align 4\n" AV_FIB_SYM(av_fib_swap) ":\n"
        "  movl 4(%esp), %eax\n  movl 8(%esp), %edx\n"
        "  pushl %ebp\n  pushl %ebx\n  pushl %esi\n  pushl %edi\n"
        "  movl %esp, (%eax)\n  movl %edx, %esp\n"
        "  popl %edi\n  popl %esi\n  popl %ebx\n  popl %ebp\n  ret\n");
#endif
/* The first frame `av_fib_swap` pops on a new stack: zeroed registers and `av_fib_main` as the place it
 * returns to, entered as a function is. */
static char* av_fib_frame(char* hi) {
  uintptr_t* w;
#if defined(__x86_64__)
  w = (uintptr_t*)(hi - 64); memset(w, 0, 64); w[6] = (uintptr_t)av_fib_main;
#elif defined(__aarch64__)
  w = (uintptr_t*)(hi - 176); memset(w, 0, 176); w[11] = (uintptr_t)av_fib_main;
#else
  w = (uintptr_t*)(hi - 40); memset(w, 0, 40); w[4] = (uintptr_t)av_fib_main;
#endif
  return (char*)w;
}
static int av_fib_sys_new(AvFib* t, size_t size) {
  size_t n = size + AV_FIB_GUARD;
#ifdef MAP_NORESERVE
  void* m = mmap(NULL, n, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_NORESERVE, -1, 0);
#else
  void* m = mmap(NULL, n, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
#endif
  if (m == MAP_FAILED) return 0;
#ifdef MADV_NOHUGEPAGE
  madvise(m, n, MADV_NOHUGEPAGE);
#endif
  mprotect(m, AV_FIB_GUARD, PROT_NONE);
  t->map = (char*)m; t->map_n = n;
  t->lo = t->map + AV_FIB_GUARD; t->hi = t->lo + size;
  t->stack_lo = (uintptr_t)t->lo + av_fib_kept(size);
  t->mark = av_fib_frame(t->hi);
  return 1;
}
static int av_fib_sys_init(AvFib* z) { (void)z; return 1; }
static void av_fib_sys_free(AvFib* t) { munmap(t->map, t->map_n); t->map = NULL; }
static AV_NOINLINE void av_fib_sys_switch(AvFib* s, AvFib* t) { av_fib_swap(&s->mark, t->mark); }
static void av_fib_sys_started(AvFib* t) { (void)t; }
#endif
static int64_t av_fib_add(void) {
  if (av_fib_n == av_fib_cap) {
    av_fib_cap = av_fib_cap ? av_fib_cap * 2 : 16;
    av_fib = realloc(av_fib, (size_t)av_fib_cap * sizeof *av_fib);
    if (!av_fib) av_gc_oom();
  }
  memset(&av_fib[av_fib_n], 0, sizeof *av_fib);
  return av_fib_n++;
}
/* From the stack of record `from` to that of record `to`: each keeps its frames, `try` blocks and limit. */
static AV_NOINLINE void av_fib_switch(int64_t from, int64_t to) {
  AvFib* s = &av_fib[from];
  AvFib* t = &av_fib[to];
  s->top = av_top; s->depth = av_depth; s->handler = av_handler; s->stack_lo = av_stack_lo; s->depth_max = av_depth_max;
  av_fib_cur = to;
  av_top = t->top; av_depth = t->depth; av_handler = (AvHandler*)t->handler; av_stack_lo = t->stack_lo; av_depth_max = t->depth_max;
  if (av_gc_base && t->hi) av_gc_base = (void**)t->hi;
  av_fib_sys_switch(s, t);
}
static void av_fib_main(void) {
  int64_t me = av_fib_cur;
  av_fib_sys_started(&av_fib[me]);
  av_stack_lo = av_fib[me].stack_lo;
  if (av_gc_base) av_gc_base = (void**)av_fib[me].hi;
  void** f = (void**)av_fib[me].body; /* (an `AvFn`: its code, then its environment) */
  ((void (*)(void*))f[0])(f[1]);
  me = av_fib_cur;
  av_fib[me].state = 3;
  av_fib_switch(me, av_fib[me].resumer);
  abort();
}
static int64_t av_fib_make(void* body, int64_t bytes) {
  AV_FIB_THREAD("fiber.make");
  if (bytes < 262144) av_panicf("fiber.make: the stack must be at least 256 KiB (262144 bytes), not %lld", bytes, 0);
  uint64_t size = ((uint64_t)bytes + 65535) & ~(uint64_t)65535;
  if (sizeof(void*) == 4 && size > ((uint64_t)1 << 30))
    av_panicf("fiber.make: the system did not give the fiber a stack of %lld: a 32-bit program's stacks are at most 1 GiB", (long long)size, 0);
  if (av_fib_n == 0) {
    int64_t z = av_fib_add();
    av_fib[z].hi = (char*)av_gc_base; av_fib[z].state = 2; av_fib[z].depth_max = av_depth_max; av_fib[z].stack_lo = av_stack_lo;
    if (!av_fib_sys_init(&av_fib[z])) av_panic("fiber.make: this thread is already a fiber of the system");
  }
  int64_t k = av_fib_add();
  AvFib* t = &av_fib[k];
  t->body = body; t->depth_max = 0x7fffffff; t->state = 3;
  if (!av_fib_sys_new(t, (size_t)size)) {
    t->body = NULL;
    av_panicf("fiber.make: the system did not give the fiber a stack of %lld: no memory for it", (long long)size, 0);
  }
  t->state = 1;
  return k;
}
static bool av_fib_resume(int64_t k) {
  AV_FIB_THREAD("fiber.resume");
  if (k < 1 || k >= av_fib_n) av_panicf("fiber.resume: no such fiber (%lld)", (long long)k, 0);
  if (av_fib[k].state == 3) av_panic("fiber.resume: the fiber has ended");
  if (av_fib[k].state == 2) av_panic("fiber.resume: the fiber is running");
  av_fib[k].resumer = av_fib_cur; av_fib[k].state = 2;
  av_fib_switch(av_fib_cur, k);
  if (av_fib[k].state != 3) return true;
  av_fib_sys_free(&av_fib[k]);
  av_fib[k].body = NULL; av_fib[k].mark = NULL;
  return false;
}
static void av_fib_suspend(void) {
  AV_FIB_THREAD("fiber.suspend");
  if (av_fib_cur == 0) av_panic("fiber.suspend: not inside a fiber");
  int64_t me = av_fib_cur;
  av_fib[me].state = 1;
  av_fib_switch(me, av_fib[me].resumer);
}
#endif

/* The low 8 or 16 bits with their sign. Microsoft's compiler (19.5x) forgets to extend the sign of a plain cast where it
 * puts a function in place: `i8(-128) - i8(1)` was -129. */
#if defined(_MSC_VER) && !defined(__clang__)
#define AV_S8(x) ((int8_t)((((uint32_t)(x) & 0xFFu) ^ 0x80u) - 0x80u))
#define AV_S16(x) ((int16_t)((((uint32_t)(x) & 0xFFFFu) ^ 0x8000u) - 0x8000u))
#else
#define AV_S8(x) ((int8_t)(x))
#define AV_S16(x) ((int16_t)(x))
#endif
static int64_t av_add(int64_t a, int64_t b) { return (int64_t)((uint64_t)a + (uint64_t)b); }
static int64_t av_sub(int64_t a, int64_t b) { return (int64_t)((uint64_t)a - (uint64_t)b); }
static int64_t av_mul(int64_t a, int64_t b) { return (int64_t)((uint64_t)a * (uint64_t)b); }
static int64_t av_neg(int64_t a) { return (int64_t)(0 - (uint64_t)a); }
static int64_t av_idiv(int64_t a, int64_t b) {
  if (b == 0) av_panic("attempt to divide by zero");
  if (b == -1) return av_neg(a); /* (the smallest one wraps around) */
  return a / b;
}
/* `a / b` on two whole numbers where division is exact (`division = "exact"`). */
static double av_exact_div(double a, double b) {
  if (b == 0) av_panic("attempt to divide by zero");
  if (a == 0) return 0.0; /* 0 / -5 is 0, not the float -0 */
  return a / b;
}
static int64_t av_irem(int64_t a, int64_t b) {
  if (b == 0) av_panic("attempt to calculate the remainder with a divisor of zero");
  if (b == -1) return 0;
  return a % b;
}
static int64_t av_ipow(int64_t a, int64_t b) {
  if (b < 0) av_panicf("cannot raise an integer to a negative power (%lld)%.0lld", (long long)b, 0);
  int64_t r = 1;
  while (b > 0) { if (b & 1) r = av_mul(r, a); a = av_mul(a, a); b >>= 1; }
  return r;
}
static int64_t av_iabs(int64_t a) { return a < 0 ? av_neg(a) : a; }
static int64_t av_imin(int64_t a, int64_t b) { return a < b ? a : b; }
static int64_t av_imax(int64_t a, int64_t b) { return a > b ? a : b; }
/* More of `std.bits`. */
static int64_t av_popcount(int64_t a) { uint64_t v = (uint64_t)a; int64_t n = 0; while (v) { v &= v - 1; n++; } return n; }
static int64_t av_leading_zeros(int64_t a) { uint64_t v = (uint64_t)a; int64_t n = 0; if (!v) return 64; while (!(v >> 63)) { v <<= 1; n++; } return n; }
static int64_t av_trailing_zeros(int64_t a) { uint64_t v = (uint64_t)a; int64_t n = 0; if (!v) return 64; while (!(v & 1)) { v >>= 1; n++; } return n; }
static int64_t av_rotate_left(int64_t a, int64_t n) { uint64_t v = (uint64_t)a; n &= 63; return (int64_t)(n ? (v << n) | (v >> (64 - n)) : v); }
static int64_t av_rotate_right(int64_t a, int64_t n) { return av_rotate_left(a, 64 - (n & 63)); }
static double av_fmin(double a, double b) { return a < b ? a : b; }
static double av_fmax(double a, double b) { return a > b ? a : b; }
static double av_fminnum(double a, double b) { return a != a ? b : b != b ? a : (b < a ? b : a); }
static double av_fmaxnum(double a, double b) { return a != a ? b : b != b ? a : (b > a ? b : a); }
static int64_t av_ftoi(double x) {
  if (!(x == x) || x >= 9.2233720368547758e18 || x < -9.2233720368547758e18) av_panic("cannot convert this number to an integer (not finite or out of range)");
  return (int64_t)x;
}

typedef struct { char* p; int64_t len, cap; } AvBuf;
static void av_buf_add(AvBuf* b, AvStr s) {
  if (b->len + s.len > b->cap) {
    int64_t nc = b->cap ? b->cap * 2 : 32;
    while (nc < b->len + s.len) nc *= 2;
    char* np = av_alloc_raw(av_room(nc, 1));
    if (b->len) memcpy(np, b->p, (size_t)b->len);
    b->p = np;
    b->cap = nc;
  }
  if (s.len) memcpy(b->p + b->len, s.p, (size_t)s.len);
  b->len += s.len;
}
static AvStr av_buf_str(AvBuf* b) { return (AvStr){ b->p ? b->p : "", b->len }; }

/* `a + b`, templates: a string of 64+ bytes built here is an entry. */
#ifndef AEVIUM_FREESTANDING
typedef struct { char* p; int64_t used, cap; unsigned gen; } AvApp;
static AV_TLS AvApp av_app[4];
static int av_app_at(AvStr a) { if (a.len < 64) return -1; unsigned g = av_sx_gen; for (int k = 0; k < 4; k++) if (av_app[k].p == a.p && av_app[k].used == a.len && av_app[k].gen == g) return k; return -1; }
static char* av_app_grow(int k, int64_t n) { if (k < 0 || n >= av_app[k].cap) return NULL; av_app[k].used = n; return av_app[k].p; }
static char* av_app_new(int k, int64_t n) {
  int64_t cap = k < 0 ? n + 1 : n * 2 + 16; char* p = av_alloc_raw(av_room(cap, 1)); /* (may collect: the entries' stamps are read after it) */
  if (k < 0 || av_app[k].gen != av_sx_gen) { k = 0; for (int j = 0; j < 4; j++) { if (av_app[j].gen != av_sx_gen) { k = j; break; } if (av_app[j].used < av_app[k].used) k = j; } }
  av_app[k] = (AvApp){ p, n, cap, av_sx_gen };
  return p;
}
#else
#ifndef AV_SMP
static char* av_app_p = NULL; /* (freestanding: never tasks, AV_TLS is empty) */
static int64_t av_app_used = 0, av_app_cap = 0;
#endif
static int av_app_at(AvStr a) { return a.len >= 64 && a.p == av_app_p && a.len == av_app_used ? 0 : -1; }
static char* av_app_grow(int k, int64_t n) { if (k < 0 || n >= av_app_cap) return NULL; av_app_used = n; return av_app_p; }
static char* av_app_new(int k, int64_t n) { int64_t cap = k < 0 ? n + 1 : n * 2 + 16; char* p = av_alloc_raw(av_room(cap, 1)); av_app_p = p; av_app_used = n; av_app_cap = cap; return p; }
#endif
static AvStr av_cat(int n, AvStr* parts) {
  int64_t len = 0, at = 0; for (int i = 0; i < n; i++) len += parts[i].len;
  int k = n ? av_app_at(parts[0]) : -1, i = 0; char* p = av_app_grow(k, len);
  if (p) { at = parts[0].len; i = 1; } else if (len < 64) { if (!len) return AV_S(""); p = av_alloc_raw(len < 32 ? 32 : 64); } else p = av_app_new(k, len);
  for (; i < n; i++) { if (parts[i].len) memcpy(p + at, parts[i].p, (size_t)parts[i].len); at += parts[i].len; }
  p[len] = 0; return (AvStr){ p, len };
}
static AvStr av_copy_str(AvStr s) { return s; }
static AvStr av_concat(AvStr a, AvStr b) { AvStr p[2] = { a, b }; return av_cat(2, p); }
static void av_println(int n, AvStr* parts) {
#ifdef AV_SMP
  /* Several processors: one line at a time */
  av_spin_lock(&av_out_spin);
#endif
  for (int i = 0; i < n; i++) {
    if (i) av_write(AV_S(" "));
    av_write(parts[i]);
  }
  av_write(AV_S("\n"));
#ifdef AV_SMP
  av_spin_unlock(&av_out_spin);
#endif
}
static AvStr av_copy(const char* s, int64_t n) {
  char* p = av_alloc_raw((size_t)n + 1);
  memcpy(p, s, (size_t)n);
  p[n] = 0;
  return (AvStr){ p, n };
}
/* `av_utf8_len` gives the length (1..4) of the well-formed character at `s` (of `n` bytes left), or 0 with
 * `*bad` = how many bytes the damaged sequence takes. */
static int av_utf8_len(const unsigned char* s, int64_t n, int64_t* bad) {
  unsigned char b = s[0];
  if (b < 0x80) return 1;
  int need; unsigned char lo = 0x80, hi = 0xBF;
  if (b >= 0xC2 && b <= 0xDF) need = 1;
  else if (b == 0xE0) { need = 2; lo = 0xA0; }
  else if (b >= 0xE1 && b <= 0xEC) need = 2;
  else if (b == 0xED) { need = 2; hi = 0x9F; }
  else if (b >= 0xEE && b <= 0xEF) need = 2;
  else if (b == 0xF0) { need = 3; lo = 0x90; }
  else if (b >= 0xF1 && b <= 0xF3) need = 3;
  else if (b == 0xF4) { need = 3; hi = 0x8F; }
  else { *bad = 1; return 0; }
  for (int k = 1; k <= need; k++) {
    if (k >= n || s[k] < lo || s[k] > hi) { *bad = k; return 0; }
    lo = 0x80; hi = 0xBF;
  }
  return need + 1;
}
static bool av_utf8_valid(const char* p, int64_t n) {
  for (int64_t i = 0; i < n;) {
    if ((unsigned char)p[i] < 0x80) { i++; continue; }
    int64_t bad; int l = av_utf8_len((const unsigned char*)p + i, n - i, &bad);
    if (!l) return false;
    i += l;
  }
  return true;
}
/* A copy of the bytes as a string; each damaged sequence becomes one U+FFFD. */
static AvStr av_utf8_lossy(const char* p, int64_t n) {
  if (av_utf8_valid(p, n)) return av_copy(p, n);
  AvBuf b = { 0 };
  for (int64_t i = 0; i < n;) {
    int64_t bad = 1; int l = (unsigned char)p[i] < 0x80 ? 1 : av_utf8_len((const unsigned char*)p + i, n - i, &bad);
    if (l) { av_buf_add(&b, (AvStr){ p + i, l }); i += l; }
    else { av_buf_add(&b, (AvStr){ "\xEF\xBF\xBD", 3 }); i += bad; }
  }
  AvStr s = av_buf_str(&b);
  return av_copy(s.p, s.len);
}
static inline bool av_str_eq(AvStr a, AvStr b) {
  if (a.len != b.len) return false;
  if (a.p == b.p) return true;
  int64_t n = a.len;
  if (n >= 4 && n <= 8) {
    uint32_t x, y, u, v; memcpy(&x, a.p, 4); memcpy(&y, b.p, 4); memcpy(&u, a.p + n - 4, 4); memcpy(&v, b.p + n - 4, 4);
    return x == y && u == v;
  }
  if (n < 4) return n == 0 || (a.p[0] == b.p[0] && a.p[n - 1] == b.p[n - 1] && a.p[n >> 1] == b.p[n >> 1]);
  return memcmp(a.p, b.p, (size_t)n) == 0;
}
static int av_str_cmp(AvStr a, AvStr b) {
  int64_t n = a.len < b.len ? a.len : b.len;
  int c = memcmp(a.p, b.p, (size_t)n);
  if (c) return c;
  return a.len < b.len ? -1 : a.len > b.len ? 1 : 0;
}
#ifndef AEVIUM_FIRMWARE
static const char av_digits3[] =
  "000001002003004005006007008009010011012013014015016017018019020021022023024025026027028029030031032033034035036037038039040041042043044045046047048049"
  "050051052053054055056057058059060061062063064065066067068069070071072073074075076077078079080081082083084085086087088089090091092093094095096097098099"
  "100101102103104105106107108109110111112113114115116117118119120121122123124125126127128129130131132133134135136137138139140141142143144145146147148149"
  "150151152153154155156157158159160161162163164165166167168169170171172173174175176177178179180181182183184185186187188189190191192193194195196197198199"
  "200201202203204205206207208209210211212213214215216217218219220221222223224225226227228229230231232233234235236237238239240241242243244245246247248249"
  "250251252253254255256257258259260261262263264265266267268269270271272273274275276277278279280281282283284285286287288289290291292293294295296297298299"
  "300301302303304305306307308309310311312313314315316317318319320321322323324325326327328329330331332333334335336337338339340341342343344345346347348349"
  "350351352353354355356357358359360361362363364365366367368369370371372373374375376377378379380381382383384385386387388389390391392393394395396397398399"
  "400401402403404405406407408409410411412413414415416417418419420421422423424425426427428429430431432433434435436437438439440441442443444445446447448449"
  "450451452453454455456457458459460461462463464465466467468469470471472473474475476477478479480481482483484485486487488489490491492493494495496497498499"
  "500501502503504505506507508509510511512513514515516517518519520521522523524525526527528529530531532533534535536537538539540541542543544545546547548549"
  "550551552553554555556557558559560561562563564565566567568569570571572573574575576577578579580581582583584585586587588589590591592593594595596597598599"
  "600601602603604605606607608609610611612613614615616617618619620621622623624625626627628629630631632633634635636637638639640641642643644645646647648649"
  "650651652653654655656657658659660661662663664665666667668669670671672673674675676677678679680681682683684685686687688689690691692693694695696697698699"
  "700701702703704705706707708709710711712713714715716717718719720721722723724725726727728729730731732733734735736737738739740741742743744745746747748749"
  "750751752753754755756757758759760761762763764765766767768769770771772773774775776777778779780781782783784785786787788789790791792793794795796797798799"
  "800801802803804805806807808809810811812813814815816817818819820821822823824825826827828829830831832833834835836837838839840841842843844845846847848849"
  "850851852853854855856857858859860861862863864865866867868869870871872873874875876877878879880881882883884885886887888889890891892893894895896897898899"
  "900901902903904905906907908909910911912913914915916917918919920921922923924925926927928929930931932933934935936937938939940941942943944945946947948949"
  "950951952953954955956957958959960961962963964965966967968969970971972973974975976977978979980981982983984985986987988989990991992993994995996997998999";
#endif
/* The decimal digits of `v` written backward ending at `end`; gives where they start. */
static char* av_idigits(char* end, int64_t v) {
  uint64_t u = v < 0 ? 0 - (uint64_t)v : (uint64_t)v;
  char* p = end;
  while (u >= 100) { uint64_t q = u / 100; unsigned r = (unsigned)(u - q * 100); p -= 2; p[0] = (char)('0' + r / 10); p[1] = (char)('0' + r % 10); u = q; }
  if (u >= 10) { p -= 2; p[0] = (char)('0' + u / 10); p[1] = (char)('0' + u % 10); } else *--p = (char)('0' + u);
  if (v < 0) *--p = '-';
  return p;
}
static AvStr av_istr(int64_t v) {
#ifndef AEVIUM_FIRMWARE
  if (v >= 0 && v < 1000) { int n = v < 10 ? 1 : v < 100 ? 2 : 3; return (AvStr){ (char*)av_digits3 + v * 3 + 3 - n, n }; }
#endif
  char b[24]; char* p = av_idigits(b + sizeof b, v);
  return av_copy(p, b + sizeof b - p);
}
static AvStr av_bstr(bool v) { return v ? AV_S("true") : AV_S("false"); }
/* (here: aevium_math.h) */
/* Numbers as text, hosted and freestanding (without the C library, whose `strtod` and `%g` are only close
 * there). */
#define AV_BN 36
typedef struct { uint32_t w[AV_BN]; } AvBn;
static AV_TLS AvBn av_bn_r, av_bn_s, av_bn_mp, av_bn_mm, av_bn_t;
static AV_TLS char av_fm_digits[48];
static AV_TLS int av_fm_count, av_fm_k;
static void av_bn_set(AvBn* x, uint64_t v, int shift) {
  memset(x, 0, sizeof *x);
  int w = shift / 32, s = shift % 32;
  uint64_t lo = v << s, hi = s ? v >> (64 - s) : 0;
  x->w[w] = (uint32_t)lo; x->w[w + 1] = (uint32_t)(lo >> 32); x->w[w + 2] = (uint32_t)hi;
}
static void av_bn_mul10(AvBn* x) {
  uint64_t carry = 0;
  for (int i = 0; i < AV_BN; i++) { uint64_t p = (uint64_t)x->w[i] * 10u + carry; x->w[i] = (uint32_t)p; carry = p >> 32; }
}
static void av_bn_add(AvBn* x, const AvBn* y) {
  uint64_t carry = 0;
  for (int i = 0; i < AV_BN; i++) { uint64_t p = (uint64_t)x->w[i] + y->w[i] + carry; x->w[i] = (uint32_t)p; carry = p >> 32; }
}
static void av_bn_sub(AvBn* x, const AvBn* y) { /* x >= y */
  uint64_t borrow = 0;
  for (int i = 0; i < AV_BN; i++) {
    uint64_t a = x->w[i], b = (uint64_t)y->w[i] + borrow;
    if (a >= b) { x->w[i] = (uint32_t)(a - b); borrow = 0; } else { x->w[i] = (uint32_t)(a + 0x100000000ull - b); borrow = 1; }
  }
}
static int av_bn_cmp(const AvBn* x, const AvBn* y) {
  for (int i = AV_BN - 1; i >= 0; i--) if (x->w[i] != y->w[i]) return x->w[i] < y->w[i] ? -1 : 1;
  return 0;
}
static uint32_t av_bn_div10(AvBn* x) { /* x /= 10, the remainder given back */
  uint32_t rem = 0;
  for (int i = AV_BN - 1; i >= 0; i--) {
    uint32_t hi = x->w[i] >> 16, lo = x->w[i] & 0xFFFF; /* (in halves: no 64-bit division) */
    uint32_t a = (rem << 16) | hi, qa = a / 10; rem = a % 10;
    uint32_t b = (rem << 16) | lo, qb = b / 10; rem = b % 10;
    x->w[i] = (qa << 16) | qb;
  }
  return rem;
}
static int av_bn_is_zero(const AvBn* x) { for (int i = 0; i < AV_BN; i++) if (x->w[i]) return 0; return 1; }
/* The shortest digits of m * 2^e into av_fm_digits (the number is 0.DIGITS * 10^av_fm_k); `lower_closer`: the
 * number below is half as far away as the one above. */
static void av_fm_shortest(uint64_t m, int e, int lower_closer) {
  AvBn *r = &av_bn_r, *s = &av_bn_s, *mp = &av_bn_mp, *mm = &av_bn_mm, *t = &av_bn_t;
  int even = (m & 1) == 0;
  if (e >= 0) {
    if (!lower_closer) { av_bn_set(r, m, e + 1); av_bn_set(s, 2, 0); av_bn_set(mp, 1, e); av_bn_set(mm, 1, e); }
    else { av_bn_set(r, m, e + 2); av_bn_set(s, 4, 0); av_bn_set(mp, 1, e + 1); av_bn_set(mm, 1, e); }
  } else {
    if (!lower_closer) { av_bn_set(r, m, 1); av_bn_set(s, 1, 1 - e); av_bn_set(mp, 1, 0); av_bn_set(mm, 1, 0); }
    else { av_bn_set(r, m, 2); av_bn_set(s, 1, 2 - e); av_bn_set(mp, 2, 0); av_bn_set(mm, 1, 0); }
  }
  int bits = 0;
  for (uint64_t x = m; x; x >>= 1) bits++;
  bits += e;
  /* k: where the point goes, estimated never too large (log10(2) ~ 78913 / 2^18), then corrected */
  int k = bits - 1 >= 0 ? ((bits - 1) * 78913) >> 18 : -((-(bits - 1) * 78913 + 262143) >> 18);
  if (k >= 0) for (int i = 0; i < k; i++) av_bn_mul10(s);
  else for (int i = 0; i < -k; i++) { av_bn_mul10(r); av_bn_mul10(mp); av_bn_mul10(mm); }
  for (;;) {
    *t = *r; av_bn_add(t, mp);
    int c = av_bn_cmp(t, s);
    if (c > 0 || (c == 0 && even)) { av_bn_mul10(s); k++; } else break;
  }
  av_fm_k = k;
  av_fm_count = 0;
  for (;;) {
    av_bn_mul10(r); av_bn_mul10(mp); av_bn_mul10(mm);
    int d = 0;
    while (av_bn_cmp(r, s) >= 0) { av_bn_sub(r, s); d++; }
    int cl = av_bn_cmp(r, mm);
    int low = cl < 0 || (cl == 0 && even);
    *t = *r; av_bn_add(t, mp);
    int ch = av_bn_cmp(t, s);
    int high = ch > 0 || (ch == 0 && even);
    if (low || high) {
      if (low && high) { *t = *r; av_bn_add(t, r); if (av_bn_cmp(t, s) >= 0) d++; } /* the closer of the two */
      else if (high) d++;
      av_fm_digits[av_fm_count++] = (char)('0' + d);
      break;
    }
    av_fm_digits[av_fm_count++] = (char)('0' + d);
  }
}
/* The digits laid out as the other targets lay them out: plain from 1e-6 up to 1e21 (a whole number with
 * ".0"), with an exponent outside. */
static AvStr av_fm_layout(int neg) {
  char out[64]; int o = 0, n = av_fm_count, k = av_fm_k;
  if (neg) out[o++] = '-';
  if (k >= -5 && k <= 21) {
    if (k <= 0) {
      out[o++] = '0'; out[o++] = '.';
      for (int i = 0; i < -k; i++) out[o++] = '0';
      memcpy(out + o, av_fm_digits, (size_t)n); o += n;
    } else if (k >= n) {
      memcpy(out + o, av_fm_digits, (size_t)n); o += n;
      for (int i = 0; i < k - n; i++) out[o++] = '0';
      out[o++] = '.'; out[o++] = '0';
    } else {
      memcpy(out + o, av_fm_digits, (size_t)k); o += k;
      out[o++] = '.';
      memcpy(out + o, av_fm_digits + k, (size_t)(n - k)); o += n - k;
    }
    return av_copy(out, o);
  }
  out[o++] = av_fm_digits[0];
  if (n > 1) { out[o++] = '.'; memcpy(out + o, av_fm_digits + 1, (size_t)(n - 1)); o += n - 1; }
  int x = k - 1;
  out[o++] = 'e'; out[o++] = x < 0 ? '-' : '+';
  if (x < 0) x = -x;
  char rev[8]; int nr = 0;
  do { rev[nr++] = (char)('0' + x % 10); x /= 10; } while (x);
  while (nr) out[o++] = rev[--nr];
  return av_copy(out, o);
}
/* A decimal text as a `number`, for what the C library's strtod gets wrong or is not there for. Big numbers of
 * 32-bit words, `n` of them in use. */
#define AV_DN 180
typedef struct { int n; uint32_t w[AV_DN]; } AvDn;
static AV_TLS AvDn av_dn_a, av_dn_b;
static void av_dn_mul(AvDn* x, uint32_t by, uint32_t add) {
  uint64_t carry = add;
  for (int i = 0; i < x->n; i++) { uint64_t p = (uint64_t)x->w[i] * by + carry; x->w[i] = (uint32_t)p; carry = p >> 32; }
  if (carry) x->w[x->n++] = (uint32_t)carry;
}
static void av_dn_pow10(AvDn* x, int k) { while (k >= 9) { av_dn_mul(x, 1000000000u, 0); k -= 9; } while (k-- > 0) av_dn_mul(x, 10, 0); }
static void av_dn_shl(AvDn* x, int by) {
  int w = by / 32;
  av_dn_mul(x, 1u << (by % 32), 0);
  for (int i = x->n - 1; i >= 0; i--) x->w[i + w] = x->w[i];
  for (int i = 0; i < w; i++) x->w[i] = 0;
  x->n += w;
}
/* DIGITS * 10^k against m * 2^e: -1, 0, 1. DIGITS are the `n` from `p` on, a point skipped; `more`: others that
 * are not all 0 follow. */
static int av_dec_cmp(const char* p, int n, int more, int k, uint64_t m, int e) {
  AvDn *a = &av_dn_a, *b = &av_dn_b;
  a->n = 0;
  for (int i = 0; i < n; p++) if (*p != '.') { av_dn_mul(a, 10, (uint32_t)(*p - '0')); i++; }
  b->w[0] = (uint32_t)m; b->w[1] = (uint32_t)(m >> 32); b->n = b->w[1] ? 2 : 1;
  av_dn_pow10(k >= 0 ? a : b, k >= 0 ? k : -k);
  av_dn_shl(e >= 0 ? b : a, e >= 0 ? e : -e);
  if (a->n != b->n) return a->n < b->n ? -1 : 1;
  for (int i = a->n - 1; i >= 0; i--) if (a->w[i] != b->w[i]) return a->w[i] < b->w[i] ? -1 : 1;
  return more;
}
/* The nearest number to a text of digits with an optional sign, point and exponent, halfway the even one. */
static double av_dec_read(const char* s, const char* end) {
  static const double ten[] = { 1e0, 1e1, 1e2, 1e3, 1e4, 1e5, 1e6, 1e7, 1e8, 1e9, 1e10, 1e11, 1e12, 1e13, 1e14, 1e15, 1e16, 1e17, 1e18, 1e19, 1e20, 1e21, 1e22 };
  int neg = s < end && *s == '-';
  if (s < end && (*s == '-' || *s == '+')) s++;
  const char* first = NULL;
  int64_t whole = 0, all = 0; /* digits before the point and in all, from the first that is not 0 on; before it after the point: less than 0 */
  int point = 0, n = 0, more = 0; uint64_t m = 0;
  for (; s < end && (*s == '.' || (*s >= '0' && *s <= '9')); s++) {
    if (*s == '.') { point = 1; continue; }
    if (!first) { if (*s == '0') { if (point) whole--; continue; } first = s; }
    if (!point) whole++;
    all++;
    if (all <= 19) m = m * 10 + (uint64_t)(*s - '0');
    if (all <= 800) n++; else if (*s != '0') more = 1;
  }
  int64_t ex = 0;
  if (s < end) { /* `e` */
    s++; int eneg = *s == '-';
    if (*s == '-' || *s == '+') s++;
    for (; s < end; s++) if (ex < 1000000000000000ll) ex = ex * 10 + (*s - '0');
    if (eneg) ex = -ex;
  }
  /* The value is 0.DIGITS * 10^top */
  int64_t top = whole + ex;
  if (!first || top < -324) return neg ? -0.0 : 0.0;
  if (top > 310) return neg ? -INFINITY : INFINITY;
  int k = (int)top - (all < 19 ? (int)all : 19);
  double v = (double)m;
  int e = k;
  while (e > 22) { v *= 1e22; e -= 22; }
  while (e < -22) { v /= 1e22; e += 22; }
  if (e >= 0) v *= ten[e]; else v /= ten[-e];
  if (all <= 15 && k >= -22 && k <= 22) return neg ? -v : v;
  uint64_t u; memcpy(&u, &v, 8);
  if (u > 0x7FEFFFFFFFFFFFFFull) u = 0x7FEFFFFFFFFFFFFFull;
  /* A few units of the last place from it at most: stepped to the nearest */
  while (u < 0x7FF0000000000000ull) {
    int x = (int)(u >> 52); uint64_t f = u & 0x000FFFFFFFFFFFFFull;
    uint64_t g = x ? f | 0x0010000000000000ull : f;
    int p = x ? x - 1075 : -1074, kk = (int)top - n;
    int up = av_dec_cmp(first, n, more, kk, g * 2 + 1, p - 1);
    if (up > 0 || (up == 0 && (g & 1))) { u++; continue; }
    if (u == 0) break;
    int down = f == 0 && x > 1 ? av_dec_cmp(first, n, more, kk, g * 4 - 1, p - 2) : av_dec_cmp(first, n, more, kk, g * 2 - 1, p - 1);
    if (down < 0 || (down == 0 && (g & 1))) u--; else break;
  }
  memcpy(&v, &u, 8);
  return neg ? -v : v;
}
/* The same with the C library where it does this right: all but texts of hundreds of digits (Windows' strtod looks at
 * 768 of them only). `s` ends with a 0. */
static double av_dec(const char* s, int64_t n) {
#ifndef AEVIUM_FREESTANDING
  if (n < 700) return strtod(s, NULL);
#endif
  return av_dec_read(s, s + n);
}
static AvStr av_free_fstr(double v) {
  uint64_t a; memcpy(&a, &v, 8);
  int neg = (int)(a >> 63), ex = (int)((a >> 52) & 0x7FF);
  uint64_t f = a & 0x000FFFFFFFFFFFFFull;
  if ((a << 1) == 0) return neg ? AV_S("-0.0") : AV_S("0.0");
  uint64_t m = ex == 0 ? f : f | 0x0010000000000000ull;
  int e = ex == 0 ? -1074 : ex - 1075;
  /* A whole number below 10^21: all its digits */
  if (ex >= 0x3FF && ex < 0x3FF + 70 && (e >= 0 || (m & ((1ull << -e) - 1)) == 0)) {
    AvBn* x = &av_bn_r;
    if (e >= 0) av_bn_set(x, m, e); else av_bn_set(x, m >> -e, 0);
    char rev[48]; int n = 0;
    while (!av_bn_is_zero(x) || n == 0) rev[n++] = (char)('0' + av_bn_div10(x));
    if (n <= 21) {
      for (int i = 0; i < n; i++) av_fm_digits[i] = rev[n - 1 - i];
      av_fm_count = n; av_fm_k = n;
      return av_fm_layout(neg);
    }
  }
  av_fm_shortest(m, e, f == 0 && ex > 1);
  return av_fm_layout(neg);
}
static AvStr av_free_f32str(float v) {
  uint32_t a; memcpy(&a, &v, 4);
  int neg = (int)(a >> 31), ex = (int)((a >> 23) & 0xFF);
  uint64_t f = a & 0x7FFFFF;
  if ((a << 1) == 0) return neg ? AV_S("-0.0") : AV_S("0.0");
  uint64_t m = ex == 0 ? f : f | 0x800000;
  av_fm_shortest(m, ex == 0 ? -149 : ex - 150, f == 0 && ex > 1);
  return av_fm_layout(neg);
}
static AvStr av_fstr(double v) {
  if (v != v) return AV_S("nan");
  if (v == INFINITY) return AV_S("inf");
  if (v == -INFINITY) return AV_S("-inf");
#ifndef AEVIUM_FREESTANDING
  /* A whole number: printf's digits are exact */
  if (v == floor(v) && fabs(v) < 1e21) {
    char b[64];
    int n = snprintf(b, sizeof b, "%.1f", v);
    return av_copy(b, n);
  }
#endif
  /* The shortest digits that read back as the same value, laid out as JavaScript does. */
  return av_free_fstr(v);
}
/* Sized numbers. */
static AvStr av_ustr(uint64_t v) { char b[32]; int n = snprintf(b, sizeof b, "%llu", (unsigned long long)v); return av_copy(b, n); }
/* An `f32` as text: the shortest digits that read back as the same 32-bit value. */
static AvStr av_f32str(float v) {
  if (v != v || v == INFINITY || v == -INFINITY || v == 0) return av_fstr((double)v);
#ifdef AEVIUM_FREESTANDING
  return av_free_f32str(v);
#else
  /* Its shortest digits, read back as a `number` and printed as one, as the interpreter does. */
  uint32_t a; memcpy(&a, &v, 4);
  int ex = (int)((a >> 23) & 0xFF);
  uint64_t f = a & 0x7FFFFF;
  av_fm_shortest(ex == 0 ? f : f | 0x800000, ex == 0 ? -149 : ex - 150, f == 0 && ex > 1);
  char b[80]; int o = 0;
  if (a >> 31) b[o++] = '-';
  b[o++] = '0'; b[o++] = '.';
  memcpy(b + o, av_fm_digits, (size_t)av_fm_count); o += av_fm_count;
  snprintf(b + o, sizeof b - (size_t)o, "e%d", av_fm_k);
  return av_fstr(av_dec(b, (int64_t)strlen(b)));
#endif
}
/* The low 64 bits of a float without its fraction; infinity and not-a-number are 0. */
static int64_t av_f2i(double v) {
  if (v > -9223372036854775808.0 && v < 9223372036854775808.0) return (int64_t)v;
  uint64_t a; memcpy(&a, &v, 8);
  int by = (int)((a >> 52) & 0x7FF) - 1075;
  uint64_t r = by > 63 ? 0 : ((a & 0x000FFFFFFFFFFFFFull) | 0x0010000000000000ull) << by;
  return (int64_t)(a >> 63 ? 0 - r : r);
}
static uint64_t av_udiv(uint64_t a, uint64_t b) { if (b == 0) av_panic("attempt to divide by zero"); return a / b; }
static uint64_t av_urem(uint64_t a, uint64_t b) { if (b == 0) av_panic("attempt to calculate the remainder with a divisor of zero"); return a % b; }
static AvStr av_qstr(AvStr s) {
  AvBuf b = { 0 };
  av_buf_add(&b, AV_S("\""));
  for (int64_t i = 0; i < s.len; i++) {
    char c = s.p[i];
    char tmp[8];
    switch (c) {
      case '"': av_buf_add(&b, AV_S("\\\"")); break;
      case '\\': av_buf_add(&b, AV_S("\\\\")); break;
      case '\n': av_buf_add(&b, AV_S("\\n")); break;
      case '\t': av_buf_add(&b, AV_S("\\t")); break;
      case '\r': av_buf_add(&b, AV_S("\\r")); break;
      default:
        if ((unsigned char)c < 0x20) { snprintf(tmp, sizeof tmp, "\\u%04x", c); av_buf_add(&b, (AvStr){ tmp, 6 }); }
        else av_buf_add(&b, (AvStr){ &s.p[i], 1 });
    }
  }
  av_buf_add(&b, AV_S("\""));
  return av_buf_str(&b);
}
static int64_t av_u8len(unsigned char c) { return c < 0x80 ? 1 : c < 0xE0 ? 2 : c < 0xF0 ? 3 : 4; }
static int64_t av_slen_count(AvStr s) {
  const unsigned char* p = (const unsigned char*)s.p;
  int64_t i = 0, more = 0;
  for (; i + 8 <= s.len; i += 8) {
    uint64_t w;
    memcpy(&w, p + i, 8);
    if (w & 0x8080808080808080ull) more += (int64_t)((((w & ~(w << 1) & 0x8080808080808080ull) >> 7) * 0x0101010101010101ull) >> 56);
  }
  for (; i < s.len; i++) more += (p[i] & 0xC0) == 0x80;
  return s.len - more;
}
/* Character positions. */
#ifndef AEVIUM_FREESTANDING
#define AV_SX 1
#define AV_SX_N 4
#define AV_SX_MIN 64 /* bytes: shorter strings are walked from the start */
#define AV_SX_NEAR 32 /* characters: so are the first ones of a long string */
typedef struct { const char* p; int64_t len, k, i, n; unsigned gen; int ok; } AvSx;
static AV_TLS AvSx av_sx[AV_SX_N];
static AvSx* av_sx_get(AvStr s) {
  unsigned g = av_sx_gen;
  int j = 0;
  while (j < AV_SX_N && !(av_sx[j].p == s.p && av_sx[j].len == s.len && av_sx[j].gen == g)) j++;
  AvSx e;
  if (j < AV_SX_N) { if (j == 0) return &av_sx[0]; e = av_sx[j]; }
  else { j = AV_SX_N - 1; e.p = s.p; e.len = s.len; e.k = 0; e.i = 0; e.n = -1; e.gen = g; e.ok = 1; }
  memmove(&av_sx[1], &av_sx[0], (size_t)j * sizeof e);
  av_sx[0] = e;
  return &av_sx[0];
}
#endif
static int64_t av_slen(AvStr s) {
#ifdef AV_SX
  if (s.len >= AV_SX_MIN) { AvSx* e = av_sx_get(s); if (e->n < 0) e->n = av_slen_count(s); return e->n; }
#endif
  return av_slen_count(s);
}
/* The bytes of the character at byte `i` of `s`: never more than are left (text made of raw memory may end in
 * the middle of one). */
static inline int64_t av_u8at(AvStr s, int64_t i) { int64_t n = av_u8len((unsigned char)s.p[i]); return n > s.len - i ? s.len - i : n; }
/* The byte where character `ch` starts, walking from the start (`i += av_u8len(byte)`) while inside the
 * string; `*got`: the character reached (`ch`, or fewer at the end). */
static int64_t av_char_byte(AvStr s, int64_t ch, int64_t* got) {
  const unsigned char* p = (const unsigned char*)s.p;
  int64_t k = 0, i = 0;
#ifdef AV_SX
  if (s.len >= AV_SX_MIN && ch >= AV_SX_NEAR) {
    AvSx* e = av_sx_get(s);
    int ok = 1;
    if (ch >= e->k) { k = e->k; i = e->i; ok = e->ok; }
    else if (e->ok && e->k - ch < ch) {
      k = e->k; i = e->i;
      while (k > ch) { do i--; while ((p[i] & 0xC0) == 0x80); k--; }
      ok = 1;
    }
    while (i < s.len && k < ch) {
      int64_t n = av_u8len(p[i]);
      if (ok && (p[i] & 0xC0) == 0x80) ok = 0;
      if (ok && n > 1) {
        if (i + n > s.len) ok = 0;
        else for (int64_t m = 1; m < n; m++) if ((p[i + m] & 0xC0) != 0x80) { ok = 0; break; }
      }
      i += n; k++;
    }
    if (i > s.len) i = s.len;
    e->k = k; e->i = i; e->ok = ok;
    *got = k;
    return i;
  }
#endif
  while (i < s.len && k < ch) { i += av_u8len(p[i]); k++; }
  *got = k;
  return i > s.len ? s.len : i;
}
static AvStr av_sidx(AvStr s, int64_t idx) {
  if (idx >= 0) {
    int64_t k, i = av_char_byte(s, idx, &k);
    if (k == idx && i < s.len) return (AvStr){ s.p + i, av_u8at(s, i) };
  }
  av_panicf("string index out of bounds: the length is %lld but the index is %lld", (long long)av_slen(s), (long long)idx);
  return s;
}
/* Case mapping: ASCII plus the two-byte UTF-8 letters (accented Latin, Greek, Cyrillic). */
static int av_case_cp(int c, int up) {
  if (c < 0x80) return up ? ((c >= 'a' && c <= 'z') ? c - 32 : c) : ((c >= 'A' && c <= 'Z') ? c + 32 : c);
  if (up) {
    if ((c >= 0xE0 && c <= 0xFE && c != 0xF7)) return c - 32;
    if (c == 0xFF) return 0x178;
    if (c >= 0x3B1 && c <= 0x3C9 && c != 0x3C2) return c - 32;
    if (c == 0x3AC) return 0x386;
    if (c >= 0x3AD && c <= 0x3AF) return c - 37;
    if (c == 0x3CC) return 0x38C;
    if (c == 0x3CD || c == 0x3CE) return c - 63;
    if (c >= 0x430 && c <= 0x44F) return c - 32;
    if (c >= 0x450 && c <= 0x45F) return c - 80;
  } else {
    if ((c >= 0xC0 && c <= 0xDE && c != 0xD7)) return c + 32;
    if (c == 0x178) return 0xFF;
    if (c >= 0x391 && c <= 0x3A9 && c != 0x3A2) return c + 32;
    if (c == 0x386) return 0x3AC;
    if (c >= 0x388 && c <= 0x38A) return c + 37;
    if (c == 0x38C) return 0x3CC;
    if (c == 0x38E || c == 0x38F) return c + 63;
    if (c >= 0x410 && c <= 0x42F) return c + 32;
    if (c >= 0x400 && c <= 0x40F) return c + 80;
  }
  if (c >= 0x100 && c <= 0x17F && c != 0x130 && c != 0x131 && c != 0x138 && c != 0x149 && c != 0x178 && c != 0x17F) {
    int odd_upper = (c >= 0x139 && c <= 0x148) || (c >= 0x179 && c <= 0x17E);
    int is_upper = odd_upper ? (c & 1) : !(c & 1);
    if (up && !is_upper) return c - 1;
    if (!up && is_upper) return c + 1;
  }
  return c;
}
#ifdef AV_CASE_FULL
static int avc_decode(const unsigned char* p, int64_t len, int64_t i, uint32_t* cp) {
  unsigned char c = p[i];
  int n = c >= 0xC2 && c <= 0xDF ? 2 : c >= 0xE0 && c <= 0xEF ? 3 : c >= 0xF0 && c <= 0xF4 ? 4 : 0;
  if (!n || i + n > len) return 0;
  uint32_t v = n == 2 ? (c & 0x1F) : n == 3 ? (c & 0x0F) : (c & 0x07);
  for (int k = 1; k < n; k++) { if ((p[i + k] & 0xC0) != 0x80) return 0; v = (v << 6) | (p[i + k] & 0x3F); }
  if ((n == 3 && v < 0x800) || (n == 4 && (v < 0x10000 || v > 0x10FFFF)) || (v >= 0xD800 && v <= 0xDFFF)) return 0;
  *cp = v;
  return n;
}
/* The character before byte j: its start, or -1 (none, or not well-formed); *cp is its number. */
static int64_t avc_before(const unsigned char* p, int64_t j, uint32_t* cp) {
  if (j <= 0) return -1;
  int64_t k = j - 1;
  while (k > 0 && j - k < 4 && (p[k] & 0xC0) == 0x80) k--;
  if (p[k] < 0x80) { *cp = p[k]; return k; }
  return avc_decode(p, j, k, cp) == j - k ? k : -1;
}
static int avc_final_sigma(const unsigned char* p, int64_t len, int64_t i, int64_t e) {
  uint32_t c; int64_t j = i, k;
  for (;;) { k = avc_before(p, j, &c); if (k < 0) return 0; if (!avc_is_ign(c)) break; j = k; }
  if (!avc_is_cased(c)) return 0;
  for (j = e; j < len;) {
    int n = p[j] < 0x80 ? (c = p[j], 1) : avc_decode(p, len, j, &c);
    if (!n) return 1;
    if (!avc_is_ign(c)) return !avc_is_cased(c);
    j += n;
  }
  return 1;
}
static AvStr av_case(AvStr s, int up) {
  AvBuf b = { 0 };
  const unsigned char* p = (const unsigned char*)s.p;
  for (int64_t i = 0; i < s.len;) {
    unsigned char c0 = p[i];
    if (c0 < 0x80) {
      char u = (char)(up ? ((c0 >= 'a' && c0 <= 'z') ? c0 - 32 : c0) : ((c0 >= 'A' && c0 <= 'Z') ? c0 + 32 : c0));
      av_buf_add(&b, (AvStr){ &u, 1 });
      i++;
      continue;
    }
    uint32_t cp, m[3];
    int n = avc_decode(p, s.len, i, &cp);
    if (!n) { av_buf_add(&b, (AvStr){ s.p + i, 1 }); i++; continue; }
    int k;
    if (!up && cp == 0x3A3) { m[0] = avc_final_sigma(p, s.len, i, i + n) ? 0x3C2 : 0x3C3; k = 1; }
    else k = avc_map(cp, up, m);
    if (!k) av_buf_add(&b, (AvStr){ s.p + i, n });
    for (int q = 0; q < k; q++) {
      char u[4]; int l;
      uint32_t v = m[q];
      if (v < 0x80) { u[0] = (char)v; l = 1; }
      else if (v < 0x800) { u[0] = (char)(0xC0 | (v >> 6)); u[1] = (char)(0x80 | (v & 0x3F)); l = 2; }
      else if (v < 0x10000) { u[0] = (char)(0xE0 | (v >> 12)); u[1] = (char)(0x80 | ((v >> 6) & 0x3F)); u[2] = (char)(0x80 | (v & 0x3F)); l = 3; }
      else { u[0] = (char)(0xF0 | (v >> 18)); u[1] = (char)(0x80 | ((v >> 12) & 0x3F)); u[2] = (char)(0x80 | ((v >> 6) & 0x3F)); u[3] = (char)(0x80 | (v & 0x3F)); l = 4; }
      av_buf_add(&b, (AvStr){ u, l });
    }
    i += n;
  }
  return av_buf_str(&b);
}
#else
static AvStr av_case(AvStr s, int up) {
  AvBuf b = { 0 };
  for (int64_t i = 0; i < s.len;) {
    unsigned char c0 = (unsigned char)s.p[i];
    if (c0 >= 0xC2 && c0 <= 0xDF && i + 1 < s.len) {
      int c = ((c0 & 0x1F) << 6) | ((unsigned char)s.p[i + 1] & 0x3F);
      if (up && c == 0xDF) { av_buf_add(&b, AV_S("SS")); i += 2; continue; }
      int m = av_case_cp(c, up);
      char u[2] = { (char)(0xC0 | (m >> 6)), (char)(0x80 | (m & 0x3F)) };
      av_buf_add(&b, (AvStr){ u, 2 });
      i += 2;
    } else if (c0 < 0x80) {
      char u = (char)av_case_cp(c0, up);
      av_buf_add(&b, (AvStr){ &u, 1 });
      i += 1;
    } else {
      int64_t n = av_u8len(c0); if (i + n > s.len) n = s.len - i;
      av_buf_add(&b, (AvStr){ s.p + i, n });
      i += n;
    }
  }
  return av_buf_str(&b);
}
#endif
static AvStr av_upper(AvStr s) { return av_case(s, 1); }
static AvStr av_lower(AvStr s) { return av_case(s, 0); }
/* The length in bytes of the Unicode space that starts at p (0: none does). */
static int av_space_at(const char* p, int64_t left) {
  const unsigned char* u = (const unsigned char*)p;
  if (left < 1) return 0;
  if (u[0] < 0x80) return u[0] == ' ' || (u[0] >= 9 && u[0] <= 13);
  if (left >= 2 && u[0] == 0xC2) return u[1] == 0x85 || u[1] == 0xA0 ? 2 : 0;
  if (left < 3) return 0;
  if (u[0] == 0xE1) return u[1] == 0x9A && u[2] == 0x80 ? 3 : 0;
  if (u[0] == 0xE3) return u[1] == 0x80 && u[2] == 0x80 ? 3 : 0;
  if (u[0] != 0xE2) return 0;
  if (u[1] == 0x80) return u[2] <= 0x8A || u[2] == 0xA8 || u[2] == 0xA9 || u[2] == 0xAF ? 3 : 0;
  return u[1] == 0x81 && u[2] == 0x9F ? 3 : 0;
}
static AvStr av_trim_start(AvStr s) {
  int n;
  while ((n = av_space_at(s.p, s.len)) > 0) { s.p += n; s.len -= n; }
  return s;
}
static AvStr av_trim_end(AvStr s) {
  while (s.len > 0) {
    int64_t at = s.len - 1;
    while (at > 0 && ((unsigned char)s.p[at] & 0xC0) == 0x80) at--;
    if (av_space_at(s.p + at, s.len - at) != s.len - at) break;
    s.len = at;
  }
  return s;
}
static AvStr av_trim(AvStr s) { return av_trim_end(av_trim_start(s)); }
static int64_t av_find(AvStr s, AvStr t, int64_t from) {
  if (t.len == 0) return from;
  if (t.len > s.len - from) return -1;
  const char* p = s.p + from; const char* last = s.p + (s.len - t.len); char c = t.p[0];
  while (p <= last) {
#ifndef AEVIUM_FREESTANDING
    p = memchr(p, c, (size_t)(last - p) + 1);
    if (!p) return -1;
#else
    if (*p != c) { p++; continue; }
#endif
    if (t.len == 1 || memcmp(p + 1, t.p + 1, (size_t)t.len - 1) == 0) return p - s.p;
    p++;
  }
  return -1;
}
static bool av_contains(AvStr s, AvStr t) { return av_find(s, t, 0) >= 0; }
static bool av_starts(AvStr s, AvStr t) { return s.len >= t.len && memcmp(s.p, t.p, (size_t)t.len) == 0; }
static bool av_ends(AvStr s, AvStr t) { return s.len >= t.len && memcmp(s.p + s.len - t.len, t.p, (size_t)t.len) == 0; }
static int64_t av_sindex(AvStr s, AvStr t) {
  int64_t i = av_find(s, t, 0);
  return i < 0 ? -1 : av_slen((AvStr){ s.p, i });
}
static AvStr av_replace(AvStr s, AvStr from, AvStr to) {
  if (from.len == 0) return s;
  AvBuf b = { 0 };
  int64_t i = 0, j;
  while ((j = av_find(s, from, i)) >= 0) {
    av_buf_add(&b, (AvStr){ s.p + i, j - i });
    av_buf_add(&b, to);
    i = j + from.len;
  }
  av_buf_add(&b, (AvStr){ s.p + i, s.len - i });
  return av_buf_str(&b);
}
static AvStr av_repeat(AvStr s, int64_t n) {
  if (n < 0) av_panicf("cannot repeat a string a negative number of times (%lld)%.0lld", (long long)n, 0);
  if (n == 0 || s.len == 0) return AV_S("");
  /* The whole size first: one that memory cannot have stops here, before any of it is filled */
  if (n > (INT64_MAX - 1) / s.len) av_gc_oom();
  AvBuf b = { 0 };
  b.cap = n * s.len;
  b.p = av_alloc_raw(av_room(b.cap, 1));
  for (int64_t i = 0; i < n; i++) av_buf_add(&b, s);
  return av_buf_str(&b);
}
static int64_t av_parse_int(AvStr s) {
  AvStr t = av_trim(s);
  int64_t i = 0, v = 0;
  int neg = 0;
  if (i < t.len && (t.p[i] == '+' || t.p[i] == '-')) neg = t.p[i++] == '-';
  if (i >= t.len) goto bad;
  if (t.len - i <= 18) {
    for (; i < t.len; i++) {
      unsigned d = (unsigned)(unsigned char)t.p[i] - '0';
      if (d > 9) goto bad;
      v = v * 10 + (int64_t)d;
    }
    return neg ? -v : v;
  }
  /* Counted as a negative number, which reaches one further than a positive one. */
  for (; i < t.len; i++) {
    if (t.p[i] < '0' || t.p[i] > '9') goto bad;
    int d = t.p[i] - '0';
    if (v < (INT64_MIN + d) / 10) goto bad;
    v = v * 10 - d;
  }
  if (!neg && v == INT64_MIN) goto bad;
  return neg ? v : -v;
bad: {
    AvStr q = av_qstr(s);
    AvStr parts[3] = { AV_S("cannot parse "), q, AV_S(" as an integer") };
    av_panic_str(av_cat(3, parts));
    return 0;
  }
}
static double av_parse_float(AvStr s) {
  AvStr t = av_trim(s);
  char* tmp = (char*)av_copy(t.p, t.len).p;
  /* What every target reads: digits with an optional `.`, fraction and exponent, or `inf`, `infinity`, `nan`. */
  int ok = t.len > 0;
  double v = 0;
  {
    int64_t i = 0, digits = 0;
    if (i < t.len && (t.p[i] == '+' || t.p[i] == '-')) i++;
    char w[10] = { 0 };
    int64_t wl = 0;
    for (int64_t k = i; k < t.len && wl < 9; k++) w[wl++] = (char)((t.p[k] >= 'A' && t.p[k] <= 'Z') ? t.p[k] + 32 : t.p[k]);
    int word = (t.len - i == wl) && (strcmp(w, "inf") == 0 || strcmp(w, "infinity") == 0 || strcmp(w, "nan") == 0);
    if (word) v = w[0] == 'n' ? NAN : t.p[0] == '-' ? -INFINITY : INFINITY;
    else {
      while (i < t.len && t.p[i] >= '0' && t.p[i] <= '9') { i++; digits++; }
      if (i < t.len && t.p[i] == '.') { i++; while (i < t.len && t.p[i] >= '0' && t.p[i] <= '9') { i++; digits++; } }
      if (digits && i < t.len && (t.p[i] == 'e' || t.p[i] == 'E')) {
        i++;
        if (i < t.len && (t.p[i] == '+' || t.p[i] == '-')) i++;
        int64_t ed = 0;
        while (i < t.len && t.p[i] >= '0' && t.p[i] <= '9') { i++; ed++; }
        if (!ed) ok = 0;
      }
      if (!digits || i != t.len) ok = 0;
      if (ok) v = av_dec(tmp, t.len);
    }
  }
  if (!ok) {
    AvStr parts[3] = { AV_S("cannot parse "), av_qstr(s), AV_S(" as a number") };
    av_panic_str(av_cat(3, parts));
  }
  return v;
}
#ifndef AEVIUM_FREESTANDING
static int av_in_getc(void);
#endif
static AvStr av_input(AvStr prompt) {
  av_write(prompt);
  av_flush();
  AvBuf b = { 0 };
  int c;
#ifdef AEVIUM_FREESTANDING
  while ((c = getchar()) != EOF && c != '\n') { char ch = (char)c; av_buf_add(&b, (AvStr){ &ch, 1 }); }
#else
  AV_LOCK(av_in_mutex);
  while ((c = av_in_getc()) >= 0 && c != '\n') { char ch = (char)c; av_buf_add(&b, (AvStr){ &ch, 1 }); }
  AV_UNLOCK(av_in_mutex);
#endif
  if (b.len && b.p[b.len - 1] == '\r') b.len--;
  return av_buf_str(&b);
}

static AvArr* av_arr_lit(int64_t esz, int64_t n, const void* init) {
  AvArr* a = av_alloc(sizeof *a);
  a->esz = esz;
  a->len = n;
  a->cap = n < 4 ? 4 : n;
  a->data = av_alloc_elems(av_room(a->cap, esz), esz);
  if (n) memcpy(a->data, init, (size_t)(n * esz));
  return a;
}
/* (a program that no system runs under may go on after a panic) */
#if defined(AEVIUM_FREESTANDING) || (defined(_MSC_VER) && !defined(__clang__))
#define AV_STOPS
#define AV_NEVER() ((void)0)
#else
#define AV_STOPS __attribute__((noreturn))
#define AV_NEVER() __builtin_unreachable()
#endif
static AV_NOINLINE AV_COLD AV_STOPS void av_arr_oob(AvArr* a, int64_t i) {
  av_panicf("index out of bounds: the length is %lld but the index is %lld", (long long)a->len, (long long)i);
  AV_NEVER();
}
static AV_INLINE void* av_arr_at(AvArr* a, int64_t i) {
  if ((uint64_t)i >= (uint64_t)a->len) av_arr_oob(a, i); /* (a call of a cold function: the rare way) */
  return a->data + i * a->esz;
}
/* The same where the generated code knows the element's C type (`sz` is its `sizeof`) and its place `k`, which is
 * noted only when the index is out of range. */
static AV_INLINE void* av_arr_atk(AvFrame* f, int k, AvArr* a, int64_t i, size_t sz) {
  if ((uint64_t)i >= (uint64_t)a->len) { f->at = k; av_arr_oob(a, i); }
  return a->data + i * (int64_t)sz;
}
/* An index of an array whose length `n` was read before the loop. */
static AV_NOINLINE AV_COLD AV_STOPS void av_ck_oob(int64_t n, int64_t i) {
  av_panicf("index out of bounds: the length is %lld but the index is %lld", (long long)n, (long long)i);
  AV_NEVER();
}
static AV_INLINE int64_t av_ck(AvFrame* f, int k, int64_t n, int64_t i) {
  if ((uint64_t)i >= (uint64_t)n) { f->at = k; av_ck_oob(n, i); }
  return i;
}
/* Within 2^30 of 0: sums and products of such numbers do not overflow (compiler/facts.av `FACTOR_LIMIT`). */
#define AV_WITHIN(x) ((uint64_t)((x) + (INT64_C(1) << 30)) <= (UINT64_C(1) << 31))
/* A `ref`: a plain address, or an array and an index that are looked up again at each use. */
typedef struct { void* p; AvArr* a; int64_t i; int64_t off; } AvRef;
static inline void* av_ref_at(AvRef r) { return r.a ? (char*)av_arr_at(r.a, r.i) + r.off : r.p; }
static inline AvRef av_ref_elem(AvArr* a, int64_t i, int64_t off) { av_arr_at(a, i); return (AvRef){ NULL, a, i, off }; }
static inline AvRef av_ref_in(AvRef r, int64_t off) { if (r.a) r.off += off; else r.p = (char*)r.p + off; return r; }
static void av_arr_push(AvArr* a, const void* v) {
  if (a->len == a->cap) {
    char* nd = av_alloc_elems(av_room(a->cap * 2, a->esz), a->esz);
    memcpy(nd, a->data, (size_t)(a->len * a->esz));
    a->data = nd;
    a->cap *= 2;
  }
  char* d = a->data + a->len * a->esz;
  if (a->esz == 16) memcpy(d, v, 16); else if (a->esz == 8) memcpy(d, v, 8); else memcpy(d, v, (size_t)a->esz);
  av_wb(v, (size_t)a->esz);
  a->len++;
}
/* `xs.reserve(n)`: room for at least `n` elements in all. */
static void av_arr_reserve(AvArr* a, int64_t n) {
  if (n < 0) av_panicf("the capacity of an array cannot be negative, not %lld%.0lld", (long long)n, 0LL);
  if (n <= a->cap) return;
  char* nd = av_alloc_elems(av_room(n, a->esz), a->esz);
  memcpy(nd, a->data, (size_t)(a->len * a->esz));
  a->data = nd;
  a->cap = n;
}
static void* av_arr_pop(AvArr* a) {
  if (a->len == 0) av_panic("cannot pop from an empty array");
  a->len--;
  return a->data + a->len * a->esz;
}
/* A popped element that may hold addresses: copied out, and its slot cleared for the collector. */
static AV_TLS int64_t av_pop_buf[8];
static void* av_arr_pop_z(AvArr* a) {
  if (a->len == 0) av_panic("cannot pop from an empty array");
  a->len--;
  char* p = a->data + a->len * a->esz;
  void* out = a->esz <= (int64_t)sizeof av_pop_buf ? (void*)av_pop_buf : av_alloc((size_t)a->esz);
  memcpy(out, p, (size_t)a->esz);
  memset(p, 0, (size_t)a->esz);
  return out;
}
/* `xs.clear()` of elements that may hold addresses: the used slots zero. */
static void av_arr_clear_z(AvArr* a) { memset(a->data, 0, (size_t)(a->len * a->esz)); a->len = 0; }
static void av_arr_reverse(AvArr* a) {
  char* tmp = av_alloc((size_t)a->esz);
  for (int64_t i = 0, j = a->len - 1; i < j; i++, j--) {
    memcpy(tmp, a->data + i * a->esz, (size_t)a->esz);
    memcpy(a->data + i * a->esz, a->data + j * a->esz, (size_t)a->esz);
    memcpy(a->data + j * a->esz, tmp, (size_t)a->esz);
  }
  /* Elements moved inside one block: a part already looked at may get one from a part not yet */
  av_wb(a->data, (size_t)(a->len * a->esz));
}
static int av_cmp_i64(const void* x, const void* y) { int64_t a = *(const int64_t*)x, b = *(const int64_t*)y; return a < b ? -1 : a > b; }
static int av_cmp_f64(const void* x, const void* y) { double a = *(const double*)x, b = *(const double*)y; return a < b ? -1 : a > b; }
static int av_cmp_str(const void* x, const void* y) { return av_str_cmp(*(const AvStr*)x, *(const AvStr*)y); }
static void av_sort(AvArr* a, int (*cmp)(const void*, const void*)) { qsort(a->data, (size_t)a->len, (size_t)a->esz, cmp); av_wb(a->data, (size_t)(a->len * a->esz)); }
/* `xs.sort()` of whole numbers: equal numbers are the same, so any order of them is the one qsort gives. */
static void av_sort_i64(AvArr* a) {
  int64_t n = a->len; uint64_t* s = (uint64_t*)a->data;
  if (n < 2) return;
  if (n < 48) {
    int64_t* v = (int64_t*)a->data;
    for (int64_t i = 1; i < n; i++) { int64_t x = v[i], j = i; while (j > 0 && v[j - 1] > x) { v[j] = v[j - 1]; j--; } v[j] = x; }
    return;
  }
  /* The second block holds no addresses and no program code runs here: hosted, malloc'd and freed at once */
#ifndef AEVIUM_FREESTANDING
  uint64_t* t = (uint64_t*)malloc((size_t)n * 8);
  if (!t) av_gc_oom();
#else
  uint64_t* t = (uint64_t*)av_alloc_raw((size_t)n * 8);
#endif
  uint64_t* from = s; uint64_t* to = t;
  const uint64_t flip = (uint64_t)1 << 63;
  for (int sh = 0; sh < 64; sh += 8) {
    int64_t count[256] = { 0 };
    for (int64_t i = 0; i < n; i++) count[((from[i] ^ flip) >> sh) & 255]++;
    if (count[((from[0] ^ flip) >> sh) & 255] == n) continue;
    int64_t at = 0;
    for (int d = 0; d < 256; d++) { int64_t c = count[d]; count[d] = at; at += c; }
    for (int64_t i = 0; i < n; i++) { uint64_t x = from[i]; to[count[((x ^ flip) >> sh) & 255]++] = x; }
    uint64_t* w = from; from = to; to = w;
  }
  if (from != s) memcpy(s, from, (size_t)n * 8);
#ifndef AEVIUM_FREESTANDING
  free(t);
#endif
}
static int64_t av_sum_i64(AvArr* a) { int64_t s = 0; for (int64_t i = 0; i < a->len; i++) s = av_add(s, ((int64_t*)a->data)[i]); return s; }
/* The total of an array of sized numbers (`kind`: 0 i8, 1 i16, 2 i32, 3 u8, 4 u16, 5 u32). */
static int64_t av_sum_sized(AvArr* a, int kind) {
  int64_t s = 0;
  for (int64_t i = 0; i < a->len; i++) {
    switch (kind) {
      case 0: s += ((int8_t*)a->data)[i]; break; case 1: s += ((int16_t*)a->data)[i]; break;
      case 2: s += ((int32_t*)a->data)[i]; break; case 3: s += ((uint8_t*)a->data)[i]; break;
      case 4: s += ((uint16_t*)a->data)[i]; break; default: s += ((uint32_t*)a->data)[i]; break;
    }
  }
  return s;
}
static double av_sum_f32(AvArr* a) { double s = 0; for (int64_t i = 0; i < a->len; i++) s += ((float*)a->data)[i]; return s; }
/* What an addition rounds away is kept in *lost (compiler/modules.av `__fsum`). */
static void av_sum_add(double* sum, double* lost, double x) {
  double next = *sum + x, part = next - *sum;
  *lost += (*sum - (next - part)) + (x - part); *sum = next;
}
static double av_sum_end(double sum, double lost) { return lost - lost != 0 ? sum : sum + lost; }
static double av_sum_f64(AvArr* a) { double s = 0, l = 0; for (int64_t i = 0; i < a->len; i++) av_sum_add(&s, &l, ((double*)a->data)[i]); return av_sum_end(s, l); }
static int64_t av_index_raw(AvArr* a, const void* v) {
  for (int64_t i = 0; i < a->len; i++) if (memcmp(a->data + i * a->esz, v, (size_t)a->esz) == 0) return i;
  return -1;
}
static int64_t av_index_str(AvArr* a, AvStr v) {
  for (int64_t i = 0; i < a->len; i++) if (av_str_eq(((AvStr*)a->data)[i], v)) return i;
  return -1;
}
static int64_t av_index_f64(AvArr* a, double v) {
  for (int64_t i = 0; i < a->len; i++) if (((double*)a->data)[i] == v) return i;
  return -1;
}
static AvStr av_join(AvArr* a, AvStr sep, AvStr (*f)(const void*)) {
  AvBuf b = { 0 };
  for (int64_t i = 0; i < a->len; i++) {
    if (i) av_buf_add(&b, sep);
    av_buf_add(&b, f(a->data + i * a->esz));
  }
  return av_buf_str(&b);
}
static AvArr* av_split(AvStr s, AvStr sep) {
  if (sep.len == 1) {
    const char c = sep.p[0];
    const char* e = s.p + s.len;
    int64_t n = 1;
    for (const char* q = s.p; q < e; q++) {
#ifndef AEVIUM_FREESTANDING
      q = memchr(q, c, (size_t)(e - q));
      if (!q) break;
#else
      if (*q != c) continue;
#endif
      n++;
    }
    AvArr* r = av_alloc(sizeof *r);
    r->esz = sizeof(AvStr);
    r->len = n;
    r->cap = n < 4 ? 4 : n;
    r->data = av_alloc_elems(av_room(r->cap, r->esz), r->esz);
    AvStr* d = (AvStr*)r->data;
    const char* from = s.p;
    for (int64_t k = 0; k + 1 < n; k++) {
#ifndef AEVIUM_FREESTANDING
      const char* q = memchr(from, c, (size_t)(e - from));
#else
      const char* q = from;
      while (*q != c) q++;
#endif
      d[k] = (AvStr){ from, q - from };
      from = q + 1;
    }
    d[n - 1] = (AvStr){ from, e - from };
    av_wb(r->data, (size_t)(n * r->esz));
    return r;
  }
  AvArr* r = av_arr_lit(sizeof(AvStr), 0, NULL);
  if (sep.len == 0) {
    for (int64_t i = 0; i < s.len;) { int64_t n = av_u8at(s, i); AvStr c = { s.p + i, n }; av_arr_push(r, &c); i += n; }
    return r;
  }
  int64_t i = 0, j;
  while ((j = av_find(s, sep, i)) >= 0) { AvStr part = { s.p + i, j - i }; av_arr_push(r, &part); i = j + sep.len; }
  AvStr last = { s.p + i, s.len - i };
  av_arr_push(r, &last);
  return r;
}
static AvArr* av_chars(AvStr s) { return av_split(s, AV_S("")); }

static void* av_dup(const void* v, size_t n) { void* p = av_alloc(n); memcpy(p, v, n); return p; }
/* More string methods (character positions, like the interpreter). */
static int64_t av_clampi(int64_t i, int64_t len) { if (i < 0) { i += len; if (i < 0) i = 0; } return i > len ? len : i; }
static int64_t av_byte_at(AvStr s, int64_t ch) { int64_t k; return av_char_byte(s, ch, &k); }
static AvStr av_sslice(AvStr s, int64_t a, int64_t b, int has_b) {
  int64_t n = av_slen(s); a = av_clampi(a, n); b = has_b ? av_clampi(b, n) : n; if (b < a) b = a;
  int64_t x = av_byte_at(s, a), y = av_byte_at(s, b);
  return av_copy(s.p + x, y - x);
}
static int64_t av_slastindex(AvStr s, AvStr t) {
  int64_t best = -1;
  for (int64_t i = 0; i + t.len <= s.len; i++) if (memcmp(s.p + i, t.p, (size_t)t.len) == 0) best = i;
  return best < 0 ? -1 : av_slen((AvStr){ s.p, best });
}
static AvStr av_pad(AvStr s, int64_t want, AvStr fill, int start) {
  int64_t have = av_slen(s);
  if (want <= have || fill.len == 0) return s;
  AvBuf b = { 0 };
  if (!start) av_buf_add(&b, s);
  int64_t i = 0;
  for (int64_t k = 0; k < want - have; k++) {
    int64_t n = av_u8at(fill, i);
    av_buf_add(&b, (AvStr){ fill.p + i, n });
    i += n; if (i >= fill.len) i = 0;
  }
  if (start) av_buf_add(&b, s);
  return av_buf_str(&b);
}
static AvArr* av_lines(AvStr s) {
  AvArr* a = av_arr_lit(sizeof(AvStr), 0, NULL);
  int64_t start = 0;
  for (int64_t i = 0; i <= s.len; i++) {
    if (i == s.len || s.p[i] == '\n') {
      int64_t end = i; if (end > start && s.p[end - 1] == '\r') end--;
      if (!(i == s.len && end == start)) { AvStr line = av_copy(s.p + start, end - start); av_arr_push(a, &line); }
      start = i + 1;
    }
  }
  return a;
}

static void* av_arr_first_p(AvArr* a) { return a->len ? a->data : NULL; }
static void* av_arr_last_p(AvArr* a) { return a->len ? a->data + (a->len - 1) * a->esz : NULL; }
static void* av_dup_opt(const void* v, size_t n) { if (!v) return NULL; void* p = av_alloc(n); memcpy(p, v, n); return p; }
/* An `integer || null` copied out of a Map: -128 . */
#ifndef AEVIUM_FIRMWARE
#define AV_SI8(n) (n), (n) + 1, (n) + 2, (n) + 3, (n) + 4, (n) + 5, (n) + 6, (n) + 7
#define AV_SI64(n) AV_SI8(n), AV_SI8((n) + 8), AV_SI8((n) + 16), AV_SI8((n) + 24), AV_SI8((n) + 32), AV_SI8((n) + 40), AV_SI8((n) + 48), AV_SI8((n) + 56)
static const int64_t av_small_i64[1152] = { AV_SI64(-128), AV_SI64(-64), AV_SI64(0), AV_SI64(64), AV_SI64(128), AV_SI64(192),
  AV_SI64(256), AV_SI64(320), AV_SI64(384), AV_SI64(448), AV_SI64(512), AV_SI64(576), AV_SI64(640), AV_SI64(704), AV_SI64(768),
  AV_SI64(832), AV_SI64(896), AV_SI64(960) };
#endif
static int64_t* av_box_int_opt(const void* v) {
  if (!v) return NULL;
  int64_t x; memcpy(&x, v, sizeof x);
#ifndef AEVIUM_FIRMWARE
  if ((uint64_t)x + 128 < 1152) return (int64_t*)&av_small_i64[x + 128];
#endif
  int64_t* p = av_alloc(sizeof x); *p = x; return p;
}
static void* av_ptr_opt(const void* v) { return v ? *(void* const*)v : NULL; }
static AvArr* av_arr_slice(AvArr* a, int64_t s, int64_t e, int has_e) {
  s = av_clampi(s, a->len); e = has_e ? av_clampi(e, a->len) : a->len; if (e < s) e = s;
  return av_arr_lit(a->esz, e - s, a->data + s * a->esz);
}
static AvArr* av_arr_concat(AvArr* a, AvArr* b) {
  AvArr* r = av_arr_lit(a->esz, a->len, a->data);
  for (int64_t i = 0; i < b->len; i++) av_arr_push(r, b->data + i * b->esz);
  return r;
}
static void av_arr_insert(AvArr* a, int64_t i, const void* v) {
  if (i < 0 || i > a->len) { char b[128]; snprintf(b, sizeof b, "index out of bounds: the length is %lld but the index is %lld", (long long)a->len, (long long)i); av_panic(b); }
  av_arr_push(a, v);
  memmove(a->data + (i + 1) * a->esz, a->data + i * a->esz, (size_t)((a->len - 1 - i) * a->esz));
  memcpy(a->data + i * a->esz, v, (size_t)a->esz);
  av_wb(a->data + i * a->esz, (size_t)((a->len - i) * a->esz));
}
static void* av_arr_remove(AvArr* a, int64_t i) {
  if (i < 0 || i >= a->len) { char b[128]; snprintf(b, sizeof b, "index out of bounds: the length is %lld but the index is %lld", (long long)a->len, (long long)i); av_panic(b); }
  void* out = av_dup(a->data + i * a->esz, (size_t)a->esz);
  memmove(a->data + i * a->esz, a->data + (i + 1) * a->esz, (size_t)((a->len - 1 - i) * a->esz));
  a->len--;
  av_wb(a->data + i * a->esz, (size_t)((a->len - i) * a->esz));
  memset(a->data + a->len * a->esz, 0, (size_t)a->esz); /* (the slot left behind) */
  return out;
}
static void* av_arr_minmax(AvArr* a, int (*cmp)(const void*, const void*), int want_max) {
  if (a->len == 0) av_panic(want_max ? "cannot take the max of an empty array" : "cannot take the min of an empty array");
  char* best = a->data;
  for (int64_t i = 1; i < a->len; i++) {
    int c = cmp(a->data + i * a->esz, best);
    if (want_max ? c > 0 : c < 0) best = a->data + i * a->esz;
  }
  return best;
}

/* The processor's random number instructions. `av_entropy_cpu(0)`: the instructions this processor
 * has and this program can run: 1 rdseed, 2 rdrand (x86, by cpuid), 4 rndrrs, 8 rndr. */
#if defined(_MSC_VER) && !defined(__clang__) && (defined(_M_X64) || defined(_M_IX86))
#include <intrin.h>
#include <immintrin.h>
#define AV_ENT_MSVC 1
#endif
#if defined(__aarch64__) && defined(__linux__) && !defined(AEVIUM_FREESTANDING)
#include <sys/auxv.h>
#endif
static int av_entropy_has = -1;
int64_t av_entropy_cpu(int64_t op) {
  if (av_entropy_has < 0) {
    int has = 0;
#if defined(AV_ENT_MSVC)
    int r[4];
    __cpuid(r, 0);
    int top = r[0];
    __cpuid(r, 1);
    if ((r[2] >> 30) & 1) has |= 2;
    if (top >= 7) { __cpuidex(r, 7, 0); if ((r[1] >> 18) & 1) has |= 1; }
#elif (defined(__x86_64__) || defined(__i386__)) && defined(__GNUC__)
    uint32_t a, b, c, d, top;
    __asm__ volatile("cpuid" : "=a"(a), "=b"(b), "=c"(c), "=d"(d) : "a"(0u), "c"(0u));
    top = a;
    __asm__ volatile("cpuid" : "=a"(a), "=b"(b), "=c"(c), "=d"(d) : "a"(1u), "c"(0u));
    if ((c >> 30) & 1u) has |= 2;
    if (top >= 7) {
      __asm__ volatile("cpuid" : "=a"(a), "=b"(b), "=c"(c), "=d"(d) : "a"(7u), "c"(0u));
      if ((b >> 18) & 1u) has |= 1;
    }
#elif defined(__aarch64__) && defined(__GNUC__) && defined(AEVIUM_FREESTANDING)
    uint64_t isar0;
    __asm__ volatile("mrs %0, s3_0_c0_c6_0" : "=r"(isar0));
    if (((isar0 >> 60) & 15u) >= 1) has |= 12;
#elif defined(__aarch64__) && defined(__linux__)
    if (getauxval(AT_HWCAP2) & (1ul << 16)) has |= 12;
#endif
    av_entropy_has = has;
  }
  if (op == 0) return av_entropy_has;
  if (op < 1 || op > 4 || !(av_entropy_has & (1 << (op - 1)))) return 0;
  int tries = (op == 1 || op == 3) ? 1000 : 10;
  for (int i = 0; i < tries; i++) {
#if defined(AV_ENT_MSVC) && defined(_M_X64)
    unsigned __int64 v = 0;
    int ok = op == 1 ? _rdseed64_step(&v) : _rdrand64_step(&v);
    if (ok) return (int64_t)v;
    _mm_pause();
#elif defined(AV_ENT_MSVC)
    unsigned int v = 0;
    int ok = op == 1 ? _rdseed32_step(&v) : _rdrand32_step(&v);
    if (ok) return (int64_t)v;
    _mm_pause();
#elif defined(__x86_64__) && defined(__GNUC__)
    /* `rdseed %rax` 48 0f c7 f8, `rdrand %rax` 48 0f c7 f0: as bytes, so no assembler option is needed */
    uint64_t v; unsigned char ok;
    if (op == 1) __asm__ volatile(".byte 0x48, 0x0f, 0xc7, 0xf8\n\tsetc %1" : "=a"(v), "=qm"(ok) : : "cc");
    else __asm__ volatile(".byte 0x48, 0x0f, 0xc7, 0xf0\n\tsetc %1" : "=a"(v), "=qm"(ok) : : "cc");
    if (ok) return (int64_t)v;
    __asm__ volatile("pause");
#elif defined(__i386__) && defined(__GNUC__)
    uint32_t v; unsigned char ok;
    if (op == 1) __asm__ volatile(".byte 0x0f, 0xc7, 0xf8\n\tsetc %1" : "=a"(v), "=qm"(ok) : : "cc");
    else __asm__ volatile(".byte 0x0f, 0xc7, 0xf0\n\tsetc %1" : "=a"(v), "=qm"(ok) : : "cc");
    if (ok) return (int64_t)v;
    __asm__ volatile("pause");
#elif defined(__aarch64__) && defined(__GNUC__)
    /* RNDRRS s3_3_c2_c4_1, RNDR s3_3_c2_c4_0: NZCV 0000 when they gave a number, Z when not */
    uint64_t v, ok;
    if (op == 3) __asm__ volatile("mrs %0, s3_3_c2_c4_1\n\tcset %1, ne" : "=r"(v), "=r"(ok) : : "cc");
    else __asm__ volatile("mrs %0, s3_3_c2_c4_0\n\tcset %1, ne" : "=r"(v), "=r"(ok) : : "cc");
    if (ok) return (int64_t)v;
#endif
  }
  return 0;
}
#ifdef AEVIUM_FREESTANDING
/* A kernel's processor source: rdseed, else rdrand, every word through the health tests of
 * SP 800-90B 4.4 with the cutoffs for half the word's bits claimed. */
typedef struct { int64_t samples; uint64_t rct_v; int rct_n; uint64_t apt_v; int apt_n; int apt_seen; } AvEntHealth;
static int av_ent_feed(AvEntHealth* h, uint64_t s, int rct_cut, int apt_cut) {
  h->samples++;
  if (h->rct_n > 0 && s == h->rct_v) h->rct_n++;
  else { h->rct_v = s; h->rct_n = 1; }
  if (h->rct_n >= rct_cut) return 1;
  if (h->apt_seen == 0) { h->apt_v = s; h->apt_n = 1; h->apt_seen = 1; return 0; }
  if (s == h->apt_v) h->apt_n++;
  h->apt_seen++;
  if (h->apt_n >= apt_cut) return 2;
  if (h->apt_seen == 512) h->apt_seen = 0;
  return 0;
}
static int av_kent_op = 0;          /* the instruction in use (1 .. 4), 0 none chosen yet (each call works on its
                                     * own copy: another core may stop the instruction meanwhile) */
static int av_kent_dropped = 0;     /* bits (1 << op) of the instructions stopped */
static AvEntHealth av_kent;
static char av_kent_why[240];
static uint64_t av_kernel_cpu_word(int* bytes) {
  static const char* names[] = { "", "rdseed", "rdrand", "rndrrs", "rndr" };
  int words = sizeof(void*) == 8 ? 8 : 4;
  int rct = words == 8 ? 2 : 3, apt = words == 8 ? 2 : 3;
  for (;;) {
    int now = av_kent_op;
    if (now == 0) {
      int has = (int)av_entropy_cpu(0);
      for (int op = 1; op <= 4 && now == 0; op++) {
        if ((has & (1 << (op - 1))) && !(av_kent_dropped & (1 << op))) now = op;
      }
      if (now == 0) {
        if (av_kent_dropped == 0) av_panic("no random source: this processor has no random number instruction (x86: rdseed or rdrand; arm64: rndrrs or rndr) and the kernel set none with random.setSource");
        char b[320]; snprintf(b, sizeof b, "no random source left: %s; and the kernel set none with random.setSource", av_kent_why); av_panic(b);
      }
      memset(&av_kent, 0, sizeof av_kent);
      av_kent_op = now;
    }
    uint64_t w = (uint64_t)av_entropy_cpu(now);
    const char* why = NULL;
    int r = w == 0 ? 3 : av_ent_feed(&av_kent, w, rct, apt);
    if (r == 1) why = "the repetition count test failed (the same word twice in a row)";
    else if (r == 2) why = "the adaptive proportion test failed (one word too often in a window)";
    else if (r == 3) why = now == 1 || now == 3 ? "it gave no number in 1000 tries, or gave 0" : "it gave no number in 10 tries, or gave 0";
    if (why) {
      size_t at = strlen(av_kent_why);
      snprintf(av_kent_why + at, sizeof av_kent_why - at, "%s%s stopped: %s", at ? "; " : "", names[now], why);
      av_kent_dropped |= 1 << now;
      av_kent_op = 0;
      continue;
    }
    if (av_kent.samples <= 1024) continue;
    *bytes = words;
    return w;
  }
}
/* The hash seed of a kernel: a tested word when the processor has an instruction, else `av_hash_fallback`. */
static uint64_t av_kernel_hash_seed(void) {
  if ((av_entropy_cpu(0) & 15) == 0) return 0;
  int b = 0;
  return av_kernel_cpu_word(&b);
}
#endif

/* Map / Set: insertion-ordered hash tables (keys: integer, string, boolean, or an `any`). */
enum { AV_KEY_INT = 0, AV_KEY_STR = 1, AV_KEY_BOOL = 2, AV_KEY_ANY = 3 };
/* `keys` / `vals`: the entries in the order they were added; `len` of them are live. */
typedef struct { int kind; AvArr* keys; AvArr* vals; int64_t* index; int64_t cap; int64_t len; int64_t tomb; uint8_t* dead; int64_t deadcap; } AvMap;
/* AV_KEY_ANY, a `Map<any, V>` / `Set<any>`: keys of type `AvJ*`, below the values of type `any`. */
static uint64_t av_key_any_hash(const void* k);
static bool av_key_any_eq(const void* a, const void* b);
/* The secret the hashes of Map, Set and JSON object keys start from. */
static uint64_t av_hseed;
static void av_hash_init(void);
/* Firmware draws the secret at the first use of a Map or Set, when the counters already run. */
#ifdef AEVIUM_FIRMWARE
#define AV_HSEED() (av_hseed ? av_hseed : (av_hash_init(), av_hseed))
#else
#define AV_HSEED() av_hseed
#endif
static uint64_t av_hmix(uint64_t x) { x ^= x >> 33; x *= 0xff51afd7ed558ccdull; x ^= x >> 33; x *= 0xc4ceb9fe1a85ec53ull; x ^= x >> 33; return x; }
static uint64_t av_str_hash(const char* p, int64_t n) {
  uint64_t h = AV_HSEED() ^ 1469598103934665603ull;
  for (int64_t i = 0; i < n; i++) { h ^= (unsigned char)p[i]; h *= 1099511628211ull; }
  return av_hmix(h);
}
/* The seed of programs without a system (freestanding, firmware, kernels): a counter, addresses
 * and the processor's cycle counter. A hosted program takes the system's random numbers. */
#if defined(AEVIUM_FREESTANDING)
static uint64_t av_hash_fallback(void) {
  static uint64_t ctr;
  int local = 0;
  uint64_t x = 0x9e3779b97f4a7c15ull + ++ctr;
  x = av_hmix(x ^ (uint64_t)(uintptr_t)&local) ^ (uint64_t)(uintptr_t)&ctr;
#if (defined(__x86_64__) || defined(__i386__)) && defined(__GNUC__)
  { uint32_t lo, hi; __asm__ volatile("rdtsc" : "=a"(lo), "=d"(hi)); x = av_hmix(x ^ (((uint64_t)hi << 32) | lo)); }
#elif defined(__aarch64__) && defined(__GNUC__)
  { uint64_t t; __asm__ volatile("mrs %0, cntvct_el0" : "=r"(t)); x = av_hmix(x ^ t); }
#elif defined(__arm__) && defined(AEVIUM_FIRMWARE)
  x = av_hmix(x ^ *(volatile uint32_t*)0xE000E018u);
#elif defined(__riscv) && defined(AEVIUM_FIRMWARE)
  { unsigned long t; __asm__ volatile("csrr %0, mcycle" : "=r"(t)); x = av_hmix(x ^ t); }
#endif
  x = av_hmix(x);
  return x ? x : 1;
}
#endif

#if !defined(AEVIUM_FREESTANDING)
#include <errno.h>
#if defined(_WIN32)
__declspec(dllimport) unsigned char __stdcall SystemFunction036(void* buffer, unsigned long length);
#if defined(_MSC_VER)
#pragma comment(lib, "advapi32.lib")
#endif
#else
#include <fcntl.h>
#include <sys/stat.h>
#if defined(__linux__)
#include <sys/syscall.h>
#endif
#endif
#if defined(__APPLE__) || defined(__FreeBSD__) || defined(__OpenBSD__) || defined(__NetBSD__) || defined(__sun) || defined(__wasi__)
#define AV_GETENTROPY 1
int getentropy(void* buffer, size_t length);
#endif
static void av_os_random_fail(const char* call) {
  char b[220];
  snprintf(b, sizeof b, "random: %s gave no random bytes (errno %d), so the program stops (there is no weaker source to fall back on)", call, errno);
  av_panic(b);
}
#if !defined(_WIN32) && !defined(AV_GETENTROPY)
static void av_urandom(unsigned char* p, int64_t n) {
  int fd;
  do { fd = open("/dev/urandom", O_RDONLY | O_CLOEXEC); } while (fd < 0 && errno == EINTR);
  if (fd < 0) av_os_random_fail("open(\"/dev/urandom\")");
  struct stat st;
  if (fstat(fd, &st) != 0 || !S_ISCHR(st.st_mode)) {
    close(fd);
    av_panic("random: /dev/urandom is not a character device, so its bytes cannot be trusted; the program stops");
  }
  int64_t done = 0;
  while (done < n) {
    ssize_t got = read(fd, p + done, (size_t)(n - done));
    if (got > 0) done += got;
    else if (got < 0 && errno == EINTR) continue;
    else { close(fd); av_os_random_fail("read(\"/dev/urandom\")"); }
  }
  close(fd);
}
#endif
static void av_os_random(unsigned char* p, int64_t n) {
  if (n <= 0) return;
#if defined(_WIN32)
  for (int64_t done = 0; done < n;) {
    unsigned long k = (unsigned long)(n - done > 0x40000000 ? 0x40000000 : n - done);
    if (!SystemFunction036(p + done, k)) av_panic("random: RtlGenRandom (SystemFunction036, Windows) failed, so there are no random bytes; the program stops (there is no weaker source to fall back on)");
    done += k;
  }
#elif defined(__linux__) && defined(SYS_getrandom)
  for (int64_t done = 0; done < n;) {
    long got = syscall(SYS_getrandom, p + done, (size_t)(n - done), 0);
    if (got > 0) done += got;
    else if (got < 0 && errno == EINTR) continue;
    /* A kernel older than 3.17 has no getrandom: /dev/urandom is all there is */
    else if (got < 0 && errno == ENOSYS && done == 0) { av_urandom(p, n); return; }
    else av_os_random_fail("getrandom (Linux)");
  }
#elif defined(AV_GETENTROPY)
  for (int64_t done = 0; done < n; done += 256) {
    size_t k = (size_t)(n - done > 256 ? 256 : n - done);
    if (getentropy(p + done, k) != 0) av_os_random_fail("getentropy");
  }
#else
  av_urandom(p, n);
#endif
}
#endif /* !AEVIUM_FREESTANDING */
static void av_hash_init(void) {
#if defined(AEVIUM_FREESTANDING)
  av_hseed = av_kernel_hash_seed();
  if (av_hseed == 0) av_hseed = av_hash_fallback();
#else
  /* hosted: 64 bits from the system's source; without one the program stops, no clock fallback */
  av_os_random((unsigned char*)&av_hseed, (int64_t)sizeof av_hseed);
  if (av_hseed == 0) av_hseed = 1;
#endif
}
static uint64_t av_key_hash(const AvMap* m, const void* k) {
  if (m->kind == AV_KEY_ANY) return av_key_any_hash(k);
  if (m->kind == AV_KEY_STR) { const AvStr* s = k; return av_str_hash(s->p, s->len); }
  uint64_t x = m->kind == AV_KEY_INT ? (uint64_t)*(const int64_t*)k : (uint64_t)*(const bool*)k;
  return av_hmix(x ^ AV_HSEED());
}
static bool av_key_eq(const AvMap* m, const void* a, const void* b) {
  if (m->kind == AV_KEY_ANY) return av_key_any_eq(a, b);
  if (m->kind == AV_KEY_STR) return av_str_eq(*(const AvStr*)a, *(const AvStr*)b);
  if (m->kind == AV_KEY_INT) return *(const int64_t*)a == *(const int64_t*)b;
  return *(const bool*)a == *(const bool*)b;
}
static void av_map_reindex(AvMap* m) {
  /* With places of deleted entries, room for as many new ones again: else a full map that loses and gains
   * one entry at a time would make its index again at every new entry. */
  int64_t cap = 8; while (cap < (m->tomb ? m->len * 4 + 2 : m->len * 2 + 2)) cap *= 2;
  if (!m->index || cap != m->cap) { m->index = av_alloc_raw(av_room(cap, sizeof(int64_t))); m->cap = cap; } /* reuse when the size is unchanged */
  for (int64_t i = 0; i < cap; i++) m->index[i] = -1;
  m->tomb = 0;
  for (int64_t i = 0; i < m->keys->len; i++) {
    if (m->dead && m->dead[i]) continue;
    uint64_t s = av_key_hash(m, m->keys->data + i * m->keys->esz) & (uint64_t)(cap - 1);
    while (m->index[s] >= 0) s = (s + 1) & (uint64_t)(cap - 1);
    m->index[s] = i;
  }
}
/* The holes out: the live entries moved down in their order (what reading them in order needs). */
static void av_map_dense(AvMap* m) {
  if (m->keys->len == m->len) return;
  int64_t ks = m->keys->esz, vs = m->vals ? m->vals->esz : 0, n = m->keys->len, j = 0;
  for (int64_t i = 0; i < n; i++) {
    if (m->dead[i]) continue;
    if (j != i) {
      memcpy(m->keys->data + j * ks, m->keys->data + i * ks, (size_t)ks);
      if (m->vals) memcpy(m->vals->data + j * vs, m->vals->data + i * vs, (size_t)vs);
    }
    j++;
  }
  memset(m->keys->data + j * ks, 0, (size_t)((n - j) * ks)); m->keys->len = j;
  av_wb(m->keys->data, (size_t)(j * ks));
  if (m->vals) { memset(m->vals->data + j * vs, 0, (size_t)((n - j) * vs)); m->vals->len = j; av_wb(m->vals->data, (size_t)(j * vs)); }
  memset(m->dead, 0, (size_t)n);
  av_map_reindex(m);
}
static AvMap* av_map_new(int kind, int64_t ksz, int64_t vsz) {
  AvMap* m = av_alloc(sizeof *m); m->kind = kind; m->len = 0; m->index = NULL; m->cap = 0; m->tomb = 0; m->dead = NULL; m->deadcap = 0;
  m->keys = av_arr_lit(ksz, 0, NULL); m->vals = vsz ? av_arr_lit(vsz, 0, NULL) : NULL;
  av_map_reindex(m); return m;
}
static int64_t av_map_find(AvMap* m, const void* k) {
  uint64_t s = av_key_hash(m, k) & (uint64_t)(m->cap - 1);
  while (m->index[s] != -1) {
    int64_t i = m->index[s];
    if (i >= 0 && av_key_eq(m, m->keys->data + i * m->keys->esz, k)) return i;
    s = (s + 1) & (uint64_t)(m->cap - 1);
  }
  return -1;
}
static void* av_map_get(AvMap* m, const void* k) { int64_t i = av_map_find(m, k); return i < 0 ? NULL : m->vals->data + i * m->vals->esz; }
/* av_map_find for a `Map<string, V>` / `Map<integer, V>` (and Sets) whose key type cgen knows: no kind. */
static inline int64_t av_map_find_str(AvMap* m, AvStr k) {
  uint64_t mask = (uint64_t)(m->cap - 1), s = av_str_hash(k.p, k.len) & mask;
  const AvStr* keys = (const AvStr*)m->keys->data;
  for (;;) {
    int64_t i = m->index[s];
    if (i == -1) return -1;
    if (i >= 0 && av_str_eq(keys[i], k)) return i;
    s = (s + 1) & mask;
  }
}
static inline int64_t av_map_find_int(AvMap* m, int64_t k) {
  uint64_t mask = (uint64_t)(m->cap - 1), s = av_hmix((uint64_t)k ^ AV_HSEED()) & mask;
  const int64_t* keys = (const int64_t*)m->keys->data;
  for (;;) {
    int64_t i = m->index[s];
    if (i == -1) return -1;
    if (i >= 0 && keys[i] == k) return i;
    s = (s + 1) & mask;
  }
}
static inline void* av_map_get_str(AvMap* m, AvStr k) { int64_t i = av_map_find_str(m, k); return i < 0 ? NULL : m->vals->data + i * m->vals->esz; }
static inline void* av_map_get_int(AvMap* m, int64_t k) { int64_t i = av_map_find_int(m, k); return i < 0 ? NULL : m->vals->data + i * m->vals->esz; }
static void av_map_set(AvMap* m, const void* k, const void* v) {
  int64_t i = av_map_find(m, k); /* (AV_KEY_ANY: a value that is no key stops in av_key_any_hash) */
  if (i >= 0) { if (m->vals) { memcpy(m->vals->data + i * m->vals->esz, v, (size_t)m->vals->esz); av_wb(v, (size_t)m->vals->esz); } return; }
  av_arr_push(m->keys, k); if (m->vals) av_arr_push(m->vals, v); m->len++;
  int64_t at = m->keys->len - 1;
  if (m->dead) {
    if (at >= m->deadcap) {
      int64_t c = m->deadcap * 2; if (c <= at) c = at + 1;
      uint8_t* d = av_alloc_raw((size_t)c); memset(d, 0, (size_t)c); memcpy(d, m->dead, (size_t)m->deadcap); m->dead = d; m->deadcap = c;
    }
    m->dead[at] = 0;
  }
  if ((m->len + m->tomb) * 2 + 2 > m->cap) { av_map_reindex(m); return; }
  uint64_t s = av_key_hash(m, k) & (uint64_t)(m->cap - 1);
  while (m->index[s] >= 0) s = (s + 1) & (uint64_t)(m->cap - 1);
  if (m->index[s] == -2) m->tomb--;
  m->index[s] = at;
}
static bool av_map_delete(AvMap* m, const void* k) {
  int64_t i = av_map_find(m, k);
  if (i < 0) return false;
  uint64_t s = av_key_hash(m, m->keys->data + i * m->keys->esz) & (uint64_t)(m->cap - 1);
  while (m->index[s] != i) s = (s + 1) & (uint64_t)(m->cap - 1);
  m->index[s] = -2; m->tomb++;
  int64_t ks = m->keys->esz, vs = m->vals ? m->vals->esz : 0;
  memset(m->keys->data + i * ks, 0, (size_t)ks);
  if (m->vals) memset(m->vals->data + i * vs, 0, (size_t)vs);
  m->len--;
  if (i == m->keys->len - 1) {
    /* The last entry: no hole; holes just before it stay holes */
    m->keys->len--; if (m->vals) m->vals->len--;
  } else {
    if (!m->dead || m->deadcap < m->keys->len) {
      int64_t c = m->keys->len * 2 + 8;
      uint8_t* d = av_alloc_raw((size_t)c); memset(d, 0, (size_t)c); if (m->dead) memcpy(d, m->dead, (size_t)m->deadcap); m->dead = d; m->deadcap = c;
    }
    m->dead[i] = 1;
  }
  /* Holes are given back when they outnumber the live entries. */
  if (m->keys->len - m->len > m->len + 16) av_map_dense(m);
  else if (m->tomb * 4 > m->cap) av_map_reindex(m);
  return true;
}
static void av_map_clear(AvMap* m) {
  memset(m->keys->data, 0, (size_t)(m->keys->len * m->keys->esz));
  if (m->dead) memset(m->dead, 0, (size_t)m->deadcap);
  m->keys->len = 0;
  if (m->vals) { memset(m->vals->data, 0, (size_t)(m->vals->len * m->vals->esz)); m->vals->len = 0; }
  m->len = 0; av_map_reindex(m);
}
static AvArr* av_map_keys(AvMap* m) { av_map_dense(m); return av_arr_lit(m->keys->esz, m->len, m->keys->data); }
static AvArr* av_map_values(AvMap* m) { av_map_dense(m); return m->vals ? av_arr_lit(m->vals->esz, m->len, m->vals->data) : av_map_keys(m); }
static AvMap* av_set_from(int kind, AvArr* a) { AvMap* s = av_map_new(kind, a->esz, 0); for (int64_t i = 0; i < a->len; i++) av_map_set(s, a->data + i * a->esz, NULL); return s; }

/* JSON output (same text as the interpreter's `json.stringify`). */
static void av_json_nl(AvBuf* b, int64_t ind, int64_t depth) {
  if (ind <= 0) return;
  av_buf_add(b, AV_S("\n"));
  for (int64_t i = 0; i < ind * depth; i++) av_buf_add(b, AV_S(" "));
}
static void av_json_num(AvBuf* b, double x) {
  if (!isfinite(x)) { av_buf_add(b, AV_S("null")); return; }
  AvStr s = av_fstr(x);
  if (s.len > 2 && s.p[s.len - 2] == '.' && s.p[s.len - 1] == '0') s.len -= 2;
  av_buf_add(b, s);
}
static void av_json_str(AvBuf* b, AvStr s) {
  av_buf_add(b, AV_S("\""));
  int64_t run = 0;
  for (int64_t i = 0; i < s.len; i++) {
    unsigned char c = (unsigned char)s.p[i];
    if (c >= 0x20 && c != '"' && c != '\\') continue;
    if (i > run) av_buf_add(b, (AvStr){ s.p + run, i - run });
    run = i + 1;
    switch (c) {
      case '"': av_buf_add(b, AV_S("\\\"")); break;
      case '\\': av_buf_add(b, AV_S("\\\\")); break;
      case '\n': av_buf_add(b, AV_S("\\n")); break;
      case '\r': av_buf_add(b, AV_S("\\r")); break;
      case '\t': av_buf_add(b, AV_S("\\t")); break;
      case '\b': av_buf_add(b, AV_S("\\b")); break;
      case '\f': av_buf_add(b, AV_S("\\f")); break;
      default: { char u[8]; snprintf(u, sizeof u, "\\u%04x", c); av_buf_add(b, (AvStr){ u, 6 }); }
    }
  }
  if (s.len > run) av_buf_add(b, (AvStr){ s.p + run, s.len - run });
  av_buf_add(b, AV_S("\""));
}
/* A whole number's digits added to the buffer (JSON output; no string made). */
static void av_buf_int(AvBuf* b, int64_t v) { char t[24]; char* p = av_idigits(t + sizeof t, v); av_buf_add(b, (AvStr){ p, t + sizeof t - p }); }

/* `T | null` of plain values: a heap copy. */

/* Function values: a C function taking `env` first, plus that environment. */
/* `copy` makes a copy of the lambda's environment for another task. */
typedef struct { void* fn; void* env; const char* nosend; void* (*copy)(void*); } AvFn;
static AvFn* av_fn_new(void* fn, void* env) { AvFn* f = av_alloc(sizeof *f); f->fn = fn; f->env = env; f->nosend = NULL; f->copy = NULL; return f; }
static AvFn* av_fn_nosend(AvFn* f, const char* why) { f->nosend = why; return f; }
static AvFn* av_fn_copier(AvFn* f, void* (*copy)(void*)) { f->copy = copy; return f; }

/* `xs.sort(f)`: av_sortf_N, written for each element type by cgen's `sortWith`. */

/* The parts below that need an operating system are left out of freestanding programs. */
#ifndef AEVIUM_FREESTANDING

/* The system takes text up to its first 0, so "secret\0.txt" would name the file `secret`: every path,
 * program, argument and environment entry goes through here. */
static bool av_has_nul(AvStr s) { return s.len && memchr(s.p, 0, (size_t)s.len); }
static void av_no_nul(AvStr s) {
  if (av_has_nul(s)) av_panic("a path, program, argument or environment entry contains the character U+0000, where the system would cut it off");
}
#include <errno.h>
#include <time.h>
#include <sys/stat.h>
#ifdef _WIN32
#include <direct.h>
__declspec(dllimport) void __stdcall Sleep(unsigned long);
/* Text from Windows is read as UTF-16 and turned into UTF-8. */
__declspec(dllimport) unsigned short* __stdcall GetCommandLineW(void);
__declspec(dllimport) unsigned long __stdcall GetEnvironmentVariableW(const unsigned short*, unsigned short*, unsigned long);
__declspec(dllimport) int __stdcall SetEnvironmentVariableW(const unsigned short*, const unsigned short*);
__declspec(dllimport) unsigned short* __stdcall GetEnvironmentStringsW(void);
__declspec(dllimport) int __stdcall FreeEnvironmentStringsW(unsigned short*);
__declspec(dllimport) int __stdcall WideCharToMultiByte(unsigned int, unsigned long, const unsigned short*, int, char*, int, const char*, int*);
__declspec(dllimport) int __stdcall MultiByteToWideChar(unsigned int, unsigned long, const char*, int, unsigned short*, int);
/* UTF-8 text as UTF-16 with a 0 after it (for the `...W` functions). */
static unsigned short* av_win_wide(const char* s, int64_t len) {
  av_no_nul((AvStr){ s, len });
  int n = len ? MultiByteToWideChar(65001, 0, s, (int)len, NULL, 0) : 0;
  unsigned short* w = av_alloc(((size_t)n + 1) * sizeof *w);
  if (n) MultiByteToWideChar(65001, 0, s, (int)len, w, n);
  w[n] = 0;
  return w;
}
#define av_win_wide_c(s) av_win_wide((s), (int64_t)strlen(s))
static AvStr av_from_wide(const unsigned short* w, int n) {
  int len = n ? WideCharToMultiByte(65001, 0, w, n, NULL, 0, NULL, NULL) : 0;
  char* s = av_alloc((size_t)len + 1);
  if (len) WideCharToMultiByte(65001, 0, w, n, s, len, NULL, NULL);
  s[len] = 0;
  return (AvStr){ s, len };
}
/* The program's arguments, split the way the C library splits them. */
static AvArr* av_win_args(void) {
  AvArr* a = av_arr_lit(sizeof(AvStr), 0, NULL);
  const unsigned short* p = GetCommandLineW();
  if (!p) return a;
  /* The program's name: up to the closing quote or the first space, no escapes */
  if (*p == '"') { p++; while (*p && *p != '"') p++; if (*p) p++; }
  else while (*p && *p != ' ' && *p != '\t') p++;
  size_t cap = 0; while (p[cap]) cap++;
  unsigned short* buf = av_alloc((cap + 1) * sizeof *buf);
  for (;;) {
    while (*p == ' ' || *p == '\t') p++;
    if (!*p) break;
    int n = 0, quoted = 0;
    while (*p && (quoted || (*p != ' ' && *p != '\t'))) {
      if (*p == '\\') {
        int k = 0; while (*p == '\\') { k++; p++; }
        if (*p == '"') { for (int i = 0; i < k / 2; i++) buf[n++] = '\\'; if (k % 2) { buf[n++] = '"'; p++; } }
        else for (int i = 0; i < k; i++) buf[n++] = '\\';
      } else if (*p == '"') {
        p++;
        if (quoted && *p == '"') { buf[n++] = '"'; p++; } else quoted = !quoted;
      } else buf[n++] = *p++;
    }
    AvStr s = av_from_wide(buf, n); av_arr_push(a, &s);
  }
  return a;
}
/* An environment variable (NULL when it is not set). */
static AvStr* av_win_env(AvStr name) {
  if (av_has_nul(name)) return NULL;
  unsigned short* wname = av_win_wide(name.p, name.len);
  unsigned long n = GetEnvironmentVariableW(wname, NULL, 0);
  if (n == 0) return NULL;
  unsigned short* w = av_alloc((size_t)n * sizeof *w);
  unsigned long got = GetEnvironmentVariableW(wname, w, n);
  if (got >= n) return NULL;
  AvStr* r = av_alloc(sizeof(AvStr)); *r = av_from_wide(w, (int)got); return r;
}
#define av_mkdir_one(p) _mkdir(p)
#define av_rmdir(p) _rmdir(p)
#define av_getcwd(b, n) _getcwd(b, (int)(n))
#else
#include <dirent.h>
#define av_mkdir_one(p) mkdir(p, 0777)
#define av_rmdir(p) rmdir(p)
#define av_getcwd(b, n) getcwd(b, n)
#endif
/* A file of this program's own: a program it starts does not get it. */
static FILE* av_fopen(const char* path, const char* mode) {
#if defined(_WIN32) || defined(__wasi__)
  return fopen(path, mode);
#else
  char m[8]; snprintf(m, sizeof m, "%se", mode);
  return fopen(path, m);
#endif
}
static int av_argc = 0;
static char** av_argv = NULL;
#endif /* !AEVIUM_FREESTANDING (`internal.math` below is in freestanding programs too) */

static double av_sign(double x) { return (x > 0) ? 1.0 : (x < 0) ? -1.0 : x; }
static double av_fclamp(double x, double lo, double hi) { return fmin(fmax(x, lo), hi); }

#ifndef AEVIUM_FREESTANDING

static int64_t av_now(void) { struct timespec ts; timespec_get(&ts, TIME_UTC); return (int64_t)ts.tv_sec * 1000 + ts.tv_nsec / 1000000; }
#ifdef _WIN32
/* The C library's clock() of Windows is the time since the program started. */
static double av_clock(void) { return (double)clock() * 1000.0 / CLOCKS_PER_SEC; }
#else
/* Elsewhere clock() is the processor time used, which stands still while the program sleeps or waits: a
 * steady clock instead. */
static double av_clock(void) { struct timespec ts; clock_gettime(CLOCK_MONOTONIC, &ts); return (double)ts.tv_sec * 1000.0 + (double)ts.tv_nsec / 1e6; }
#endif
static void av_sleep(int64_t ms) {
  av_flush();
  if (ms <= 0) return;
#ifdef _WIN32
  Sleep((unsigned long)ms);
#else
  struct timespec ts = { (time_t)(ms / 1000), (long)(ms % 1000) * 1000000L };
  nanosleep(&ts, NULL);
#endif
}

static AvArr* av_args(void) {
#ifdef _WIN32
  return av_win_args();
#else
  AvArr* a = av_arr_lit(sizeof(AvStr), 0, NULL);
  for (int i = 1; i < av_argc; i++) { AvStr s = av_utf8_lossy(av_argv[i], (int64_t)strlen(av_argv[i])); av_arr_push(a, &s); }
  return a;
#endif
}
static char* av_cpath_any(AvStr p) { char* s = av_alloc_raw((size_t)p.len + 1); memcpy(s, p.p, (size_t)p.len); s[p.len] = 0; return s; }
static AvStr* av_process_env(AvStr name) {
#ifdef _WIN32
  return av_win_env(name);
#else
  if (av_has_nul(name)) return NULL;
  const char* n = av_cpath_any(name);
  AvStr* r = NULL;
  AV_LOCK(av_env_mutex);
  const char* v = getenv(n);
  if (v) { r = av_alloc(sizeof(AvStr)); *r = av_utf8_lossy(v, (int64_t)strlen(v)); }
  AV_UNLOCK(av_env_mutex);
  return r;
#endif
}
static void av_exit(int64_t code) { av_flush(); exit((int)code); }
static AvStr av_cwd(void) { char b[4096]; if (!av_getcwd(b, sizeof b)) return AV_S(""); return av_utf8_lossy(b, (int64_t)strlen(b)); }
static AvStr av_platform(void) {
#if defined(_WIN32)
  return AV_S("windows");
#elif defined(__APPLE__)
  return AV_S("macos");
#else
  return AV_S("linux");
#endif
}
static AvStr av_arch(void) {
#if defined(__wasm32__) || defined(__wasm__)
  return AV_S("wasm32");
#elif defined(__x86_64__) || defined(_M_X64)
  return AV_S("x86_64");
#elif defined(__i386__) || defined(_M_IX86)
  return AV_S("x86");
#elif defined(__aarch64__) || defined(_M_ARM64)
  return AV_S("aarch64");
#elif defined(__riscv) && __riscv_xlen == 64
  return AV_S("riscv64");
#elif defined(__riscv)
  return AV_S("riscv32");
#elif defined(__arm__) || defined(_M_ARM)
  return AV_S("arm");
#elif defined(__powerpc64__)
  return AV_S("powerpc64");
#else
  return AV_S("unknown");
#endif
}

/* files: messages match the interpreter. */
static char* av_cpath(AvStr p) { av_no_nul(p); return av_cpath_any(p); }
static void av_fs_fail(const char* what, AvStr path) {
  const char* why = errno == ENOENT ? "no such file or folder" : (errno == EACCES || errno == EPERM) ? "permission denied" : errno == EEXIST ? "it already exists" : strerror(errno);
  char b[1024]; snprintf(b, sizeof b, "%s `%.*s`: %s", what, (int)path.len, path.p, why);
  av_panic(b);
}
static bool av_is_dir(AvStr p) { struct stat st; return !av_has_nul(p) && stat(av_cpath(p), &st) == 0 && (st.st_mode & S_IFMT) == S_IFDIR; }
static bool av_exists(AvStr p) { struct stat st; return !av_has_nul(p) && stat(av_cpath(p), &st) == 0; }
static AvStr av_read_file_raw(AvStr p) {
  if (av_is_dir(p)) { char b[1024]; snprintf(b, sizeof b, "cannot read `%.*s`: it is a folder", (int)p.len, p.p); av_panic(b); }
  FILE* f = av_fopen(av_cpath(p), "rb");
  if (!f) av_fs_fail("cannot read", p);
  AvBuf b = { 0 }; char chunk[65536]; size_t n;
  while ((n = fread(chunk, 1, sizeof chunk, f)) > 0) av_buf_add(&b, (AvStr){ chunk, (int64_t)n });
  fclose(f);
  AvStr s = av_buf_str(&b);
  return av_copy(s.p, s.len);
}
/* A text file must be UTF-8 (the interpreter and the own x86 runtime refuse anything else, with this
 * message). */
static AvStr av_read_file(AvStr p) {
  AvStr s = av_read_file_raw(p);
  if (!av_utf8_valid(s.p, s.len)) { char b[1024]; snprintf(b, sizeof b, "cannot read `%.*s`: stream did not contain valid UTF-8", (int)p.len, p.p); av_panic(b); }
  return s;
}
static void av_write_file_mode(AvStr p, AvStr text, const char* mode) {
  FILE* f = av_fopen(av_cpath(p), mode);
  if (!f) av_fs_fail("cannot write", p);
  fwrite(text.p, 1, (size_t)text.len, f);
  fclose(f);
}
static void av_mkdir(AvStr p) {
  char* s = av_cpath(p);
  for (char* q = s + 1; *q; q++) {
    if (*q == '/' || *q == '\\') { char c = *q; *q = 0; av_mkdir_one(s); *q = c; }
  }
  if (av_mkdir_one(s) != 0 && errno != EEXIST) av_fs_fail("cannot create folder", p);
}
static int av_real_dir(const char* path);
static void av_remove(AvStr p) {
  /* A link to a folder is a file on Linux and macOS, unlinked */
  const char* c = av_cpath(p);
  int kind = av_real_dir(c), r = -1;
  if (kind == 1) r = av_rmdir(c);
  else if (kind == 0) {
    r = remove(c);
    if (r != 0) { int e = errno; r = av_rmdir(c); if (r != 0) errno = e; }
  }
  if (r != 0) av_fs_fail("cannot remove", p);
}
static AvArr* av_list_dir(const char* path);
static AvArr* av_read_dir(AvStr p) {
  AvArr* names = av_list_dir(av_cpath(p));
  if (!names) av_fs_fail("cannot read folder", p);
  /* Text a program may have: a name on Linux can be any bytes */
  AvStr* s = (AvStr*)names->data;
  for (int64_t i = 0; i < names->len; i++) s[i] = av_utf8_lossy(s[i].p, s[i].len);
  av_sort(names, av_cmp_str);
  return names;
}

/* Standard input: read ahead into a buffer of its own, as raw bytes (as the interpreter and x86 read
 * it). */
#ifdef _WIN32
__declspec(dllimport) int __stdcall ReadFile(void*, void*, unsigned long, unsigned long*, void*);
__declspec(dllimport) unsigned long __stdcall GetFileType(void*);
__declspec(dllimport) int __stdcall PeekNamedPipe(void*, void*, unsigned long, unsigned long*, unsigned long*, unsigned long*);
__declspec(dllimport) int __stdcall PeekConsoleInputW(void*, void*, unsigned long, unsigned long*);
#elif !defined(__wasi__)
#include <poll.h>
#endif
static char av_in_buf[16384];
static int64_t av_in_at = 0, av_in_end = 0;
/* Reads more of standard input into the buffer (all of it used): how many bytes, 0 at the end. */
static int64_t av_in_fill(void) {
  av_in_at = av_in_end = 0;
#ifdef _WIN32
  void* h = GetStdHandle((unsigned long)-10);
  unsigned long n = 0, mode = 0;
  if (!ReadFile(h, av_in_buf, sizeof av_in_buf, &n, NULL)) n = 0;
  /* A console: Ctrl+Z at the start is the end of the input */
  if (n && av_in_buf[0] == 26 && GetConsoleMode(h, &mode)) n = 0;
#else
  ssize_t n;
  do n = read(0, av_in_buf, sizeof av_in_buf); while (n < 0 && errno == EINTR);
  if (n < 0) n = 0;
#endif
  av_in_end = (int64_t)n;
  return av_in_end;
}
/* The next byte of standard input, -1 at the end. */
static int av_in_getc(void) {
  if (av_in_at == av_in_end && !av_in_fill()) return -1;
  return (unsigned char)av_in_buf[av_in_at++];
}
/* Up to n bytes of standard input into `to`: all n unless the input ends. */
static int64_t av_in_take(char* to, int64_t n) {
  int64_t got = 0;
  while (got < n) {
    if (av_in_at == av_in_end && !av_in_fill()) break;
    int64_t k = av_in_end - av_in_at;
    if (k > n - got) k = n - got;
    memcpy(to + got, av_in_buf + av_in_at, (size_t)k);
    av_in_at += k; got += k;
  }
  return got;
}
/* Whether standard input can be read without waiting, waiting at most until `deadline` (av_clock
 * milliseconds). */
static int av_in_ready(double deadline) {
  if (av_in_at < av_in_end) return 1;
#ifdef _WIN32
  void* h = GetStdHandle((unsigned long)-10);
  unsigned long kind = GetFileType(h), mode = 0;
  int console = kind == 2 && GetConsoleMode(h, &mode);
  if (kind != 3 && !console) return 1;
  for (;;) {
    if (kind == 3) {
      unsigned long avail = 0;
      if (!PeekNamedPipe(h, NULL, 0, NULL, &avail, NULL) || avail) return 1;
    } else {
      /* INPUT_RECORD: 20 bytes; a key event (type 1) has bKeyDown at 4 and its character at 14 */
      unsigned char recs[20 * 512]; unsigned long got = 0;
      if (!PeekConsoleInputW(h, recs, 512, &got)) got = 0;
      for (unsigned long i = 0; i < got; i++) {
        const unsigned char* r = recs + i * 20;
        if ((r[0] | r[1] << 8) == 1 && (r[4] | r[5] | r[6] | r[7]) && (r[14] | r[15] << 8) == 13) return 1;
      }
    }
    if (av_clock() >= deadline) return 0;
    Sleep(1);
  }
#elif defined(__wasi__)
  (void)deadline;
  return 1;
#else
  for (;;) {
    double left = deadline - av_clock();
    struct pollfd p = { 0, POLLIN, 0 };
    int r = poll(&p, 1, left <= 0 ? 0 : (int)left + 1);
    if (r >= 0 || errno != EINTR) return r > 0;
  }
#endif
}

static AvStr av_read_all(void) {
  av_flush();
  AvBuf b = { 0 }; char chunk[65536]; int64_t n;
  AV_LOCK(av_in_mutex);
  while ((n = av_in_take(chunk, sizeof chunk)) > 0) av_buf_add(&b, (AvStr){ chunk, n });
  AV_UNLOCK(av_in_mutex);
  AvStr s = av_buf_str(&b);
  return av_utf8_lossy(s.p, s.len); /* (bytes that are not UTF-8 become U+FFFD, as on every target) */
}
#endif /* !AEVIUM_FREESTANDING */

static void av_fixed_set(void* dst, AvArr* src, int64_t n, int64_t esz) {
  if (!src) { memset(dst, 0, (size_t)(n * esz)); return; }
  if (src->len != n) av_panicf("a fixed-size array holds %lld elements, but %lld were given", n, src->len);
  memcpy(dst, src->data, (size_t)(n * esz));
  av_wb(dst, (size_t)(n * esz));
}
/* `mem.writeU64`, `mem.writeUsize`, `mem.copy` in hosted programs: the address may be in a block of the heap
 * and the word an address of another, so the collector is told (`av_wb`). */
static uint64_t av_mem_write_u64(uintptr_t at, uint64_t v) { *(volatile uint64_t*)at = v; av_wb(&v, sizeof v); return v; }
static uintptr_t av_mem_write_usize(uintptr_t at, uintptr_t v) { *(volatile uintptr_t*)at = v; av_wb(&v, sizeof v); return v; }
static void* av_mem_copy(void* dst, const void* src, size_t n) { memmove(dst, src, n); av_wb(dst, n); return dst; }
static void* av_fixed_at(void* base, int64_t n, int64_t i, int64_t esz) {
  if (i < 0 || i >= n) av_panicf("index out of bounds: the length is %lld but the index is %lld", n, i);
  return (char*)base + i * esz;
}

static void* av_raw_alloc(int64_t n) {
  void* p = malloc((size_t)(n > 0 ? n : 1));
#ifdef AEVIUM_FREESTANDING
  /* A fixed heap: garbage goes before the answer is "out of memory", as on the own x86 backend */
  if (!p) { AV_RT_LOCK(); av_gc_collect(); AV_RT_UNLOCK(); p = malloc((size_t)(n > 0 ? n : 1)); }
#endif
  if (!p) av_panic("out of memory");
  return p;
}

static AvArr* av_bytes(const char* p, int64_t n) { return av_arr_lit(1, n, p); }
static AvArr* av_to_bytes(AvStr s) { return av_bytes(s.p, s.len); }
static AvStr av_from_bytes(AvArr* a) { return av_utf8_lossy((const char*)a->data, a->len); }
#ifndef AEVIUM_FREESTANDING
static AvArr* av_read_file_bytes(AvStr p) { AvStr s = av_read_file_raw(p); return av_bytes(s.p, s.len); }
/* `fs.readBytes(path, at, max)`: at most `max` bytes (all when negative) from position `at`. */
static AvArr* av_read_file_part(AvStr p, int64_t at, int64_t max) {
  if (at < 0) { char b[1024]; snprintf(b, sizeof b, "cannot read `%.*s`: the position is negative", (int)p.len, p.p); av_panic(b); }
  if (av_is_dir(p)) { char b[1024]; snprintf(b, sizeof b, "cannot read `%.*s`: it is a folder", (int)p.len, p.p); av_panic(b); }
  FILE* f = av_fopen(av_cpath(p), "rb");
  if (!f) av_fs_fail("cannot read", p);
#ifdef _WIN32
  int bad = _fseeki64(f, at, SEEK_SET);
#else
  int bad = fseeko(f, (off_t)at, SEEK_SET);
#endif
  AvBuf b = { 0 }; char chunk[65536]; size_t n;
  while (!bad && max != 0 && (n = fread(chunk, 1, max > 0 && max < (int64_t)sizeof chunk ? (size_t)max : sizeof chunk, f)) > 0) {
    av_buf_add(&b, (AvStr){ chunk, (int64_t)n });
    if (max > 0) max -= (int64_t)n;
  }
  fclose(f);
  AvStr s = av_buf_str(&b);
  return av_bytes(s.p, s.len);
}
static void av_write_file_bytes(AvStr p, AvArr* a) { av_write_file_mode(p, (AvStr){ (const char*)a->data, a->len }, "wb"); }
#endif /* !AEVIUM_FREESTANDING */
static AvArr* av_float_bytes(double x) { return av_bytes((const char*)&x, 8); }
static double av_float_from_bytes(AvArr* a) {
  if (a->len != 8) { char b[96]; snprintf(b, sizeof b, "floatFromBytes needs 8 bytes, but got %lld", (long long)a->len); av_panic(b); }
  double x; memcpy(&x, a->data, 8); return x;
}
#ifndef AEVIUM_FREESTANDING
static AvStr* av_read_line(void) {
  av_flush();
  /* Byte by byte: `fgets` + `strlen` cut a line at a NUL byte and lost the rest of it */
  AvBuf b = { 0 }; int got = 0, c;
  AV_LOCK(av_in_mutex);
  while ((c = av_in_getc()) >= 0) {
    got = 1;
    if (c == '\n') break;
    char ch = (char)c; av_buf_add(&b, (AvStr){ &ch, 1 });
  }
  AV_UNLOCK(av_in_mutex);
  if (!got) return NULL;
  AvStr s = av_buf_str(&b);
  while (s.len && s.p[s.len - 1] == '\r') s.len--;
  /* Bytes that are not UTF-8 become U+FFFD, as on every target: such a line is not the end of the input. */
  s = av_utf8_lossy(s.p, s.len);
  return av_dup(&s, sizeof s);
}
/* `process.readBytes(n, ms)`: with a time limit (ms 0 or more) what is there by then (at least one byte; []
 * at the end), NULL when nothing came. */
static AvArr* av_read_bytes(int64_t n, int64_t ms) {
  av_flush();
  if (n < 0) n = 0;
  if (ms >= 0 && n > 0) {
    double deadline = av_clock() + (double)ms;
    AV_LOCK(av_in_mutex);
    if (!av_in_ready(deadline)) { AV_UNLOCK(av_in_mutex); return NULL; }
    if (av_in_at == av_in_end) av_in_fill();
    int64_t k = av_in_end - av_in_at;
    if (k > n) k = n;
    AvArr* r = av_bytes(av_in_buf + av_in_at, k);
    av_in_at += k;
    AV_UNLOCK(av_in_mutex);
    return r;
  }
  char* buf = av_alloc_raw(av_room(n, 1) + 1);
  AV_LOCK(av_in_mutex);
  n = av_in_take(buf, n);
  AV_UNLOCK(av_in_mutex);
  return av_bytes(buf, n);
}
#endif /* !AEVIUM_FREESTANDING */

static int64_t av_code_at(AvStr s, int64_t idx) {
  AvStr c = av_sidx(s, idx);
  const unsigned char* p = (const unsigned char*)c.p;
  if (c.len == 1) return p[0];
  if (c.len == 2) return ((p[0] & 0x1F) << 6) | (p[1] & 0x3F);
  if (c.len == 3) return ((p[0] & 0x0F) << 12) | ((p[1] & 0x3F) << 6) | (p[2] & 0x3F);
  return ((int64_t)(p[0] & 0x07) << 18) | ((p[1] & 0x3F) << 12) | ((p[2] & 0x3F) << 6) | (p[3] & 0x3F);
}
static AvStr av_from_code(int64_t c) {
  if (c < 0 || c > 0x10FFFF || (c >= 0xD800 && c <= 0xDFFF)) { char b[64]; snprintf(b, sizeof b, "invalid character code %lld", (long long)c); av_panic(b); }
  char u[4]; int n;
  if (c < 0x80) { u[0] = (char)c; n = 1; }
  else if (c < 0x800) { u[0] = (char)(0xC0 | (c >> 6)); u[1] = (char)(0x80 | (c & 0x3F)); n = 2; }
  else if (c < 0x10000) { u[0] = (char)(0xE0 | (c >> 12)); u[1] = (char)(0x80 | ((c >> 6) & 0x3F)); u[2] = (char)(0x80 | (c & 0x3F)); n = 3; }
  else { u[0] = (char)(0xF0 | (c >> 18)); u[1] = (char)(0x80 | ((c >> 12) & 0x3F)); u[2] = (char)(0x80 | ((c >> 6) & 0x3F)); u[3] = (char)(0x80 | (c & 0x3F)); n = 4; }
  return av_copy(u, n);
}
static AvStr av_format_fixed(double x, int64_t digits) {
  if (isnan(x)) return AV_S("nan");
  if (isinf(x)) return x > 0 ? AV_S("inf") : AV_S("-inf");
  int d = digits < 0 ? 0 : digits > 20 ? 20 : (int)digits;
  if (x == 0) x = 0;
  /* JS `toFixed`: the exact value, half away from zero */
  double a = fabs(x);
  if (a < 4503599627370496.0) {
    double p2 = 1; for (int k = 0; k < d; k++) p2 *= 2;
    double s0 = a * p2, s1 = s0 * 2;
    if (s1 - floor(s1) == 0 && s0 - floor(s0) != 0) {
      char t[64]; int m = snprintf(t, sizeof t, "%.*f", d + 1, a);
      m--;
      if (t[m - 1] == '.') m--;
      int i = m;
      for (;;) {
        if (i == 0) { memmove(t + 1, t, m); t[0] = '1'; m++; break; }
        i--;
        if (t[i] == '.') continue;
        if (t[i] == '9') { t[i] = '0'; continue; }
        t[i]++; break;
      }
      char o[72]; int n = snprintf(o, sizeof o, "%s%.*s", x < 0 ? "-" : "", m, t);
      return av_copy(o, n);
    }
  }
  char b[400]; int n = snprintf(b, sizeof b, "%.*f", d, x);
  return av_copy(b, n);
}
static int av_is_sep(char c) { return c == '/' || c == '\\'; }
static int64_t av_last_sep(AvStr p) { for (int64_t i = p.len - 1; i >= 0; i--) if (av_is_sep(p.p[i])) return i; return -1; }
static AvStr av_path_basename(AvStr p) { int64_t i = av_last_sep(p); return (AvStr){ p.p + i + 1, p.len - i - 1 }; }
/* `C:` at the start, as `av_has_drive` below, which freestanding code does not have. */
static int av_path_drive(AvStr p) { return p.len >= 2 && p.p[1] == ':' && ((p.p[0] >= 'a' && p.p[0] <= 'z') || (p.p[0] >= 'A' && p.p[0] <= 'Z')); }
/* `p` with `/` for every `\` (results of `internal.path` always use `/`): `p` itself when it has none. */
static AvStr av_path_slashes(AvStr p) {
  int64_t i = 0;
  while (i < p.len && p.p[i] != '\\') i++;
  if (i == p.len) return p;
  char* o = av_alloc((size_t)p.len + 1);
  for (int64_t k = 0; k < p.len; k++) o[k] = p.p[k] == '\\' ? '/' : p.p[k];
  o[p.len] = 0;
  return (AvStr){ o, p.len };
}
/* Everything before the last part, without the separators in front of it; a root stays a root. */
static AvStr av_path_dirname(AvStr p) {
  AvStr q = av_path_slashes(p);
  int64_t d = av_path_drive(q) ? 2 : 0, i = av_last_sep(q);
  if (i < 0) return AV_S(".");
  int64_t j = i;
  while (j > d && q.p[j - 1] == '/') j--;
  if (j > d) return (AvStr){ q.p, j };
  /* Only a root before the last part: two separators before a name are a network path */
  if (d == 0 && i == 1 && i + 1 < q.len) return (AvStr){ q.p, 2 };
  if (d == 0) return AV_S("/");
  return av_cat(2, (AvStr[]){ (AvStr){ q.p, 2 }, AV_S("/") });
}
static AvStr av_path_extension(AvStr p) {
  AvStr b = av_path_basename(p);
  for (int64_t i = b.len - 1; i > 0; i--) if (b.p[i] == '.') return (AvStr){ b.p + i, b.len - i };
  return AV_S("");
}
/* `dir` and a name read from it, joined as `fs.walk` gives them. */
static AvStr av_walk_join(AvStr a, AvStr b) {
  if (a.len == 0 || (b.len > 0 && av_is_sep(b.p[0])) || (b.len > 1 && b.p[1] == ':')) return b;
  while (a.len > 0 && av_is_sep(a.p[a.len - 1])) a.len--;
  AvStr parts[3] = { a, AV_S("/"), b };
  return av_cat(3, parts);
}
/* `path.join`: an empty part adds nothing, an absolute `b` is the result (P2). */
static AvStr av_path_join(AvStr a, AvStr b) {
  if (b.len == 0) return av_path_slashes(a);
  if (a.len == 0 || av_is_sep(b.p[0]) || av_path_drive(b)) return av_path_slashes(b);
  while (a.len > 0 && av_is_sep(a.p[a.len - 1])) a.len--;
  return av_path_slashes(av_cat(3, (AvStr[]){ a, AV_S("/"), b }));
}
static int64_t av_floor_div(int64_t a, int64_t b) { int64_t q = a / b; return (a % b != 0 && ((a < 0) != (b < 0))) ? q - 1 : q; }
static AvStr av_iso(int64_t ms) {
  int64_t days = av_floor_div(ms, 86400000), rem = ms - days * 86400000;
  int64_t z = days + 719468, era = av_floor_div(z, 146097), doe = z - era * 146097;
  int64_t yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
  int64_t doy = doe - (365 * yoe + yoe / 4 - yoe / 100), mp = (5 * doy + 2) / 153;
  int64_t d = doy - (153 * mp + 2) / 5 + 1, m = mp < 10 ? mp + 3 : mp - 9, y = yoe + era * 400 + (m <= 2 ? 1 : 0);
  char b[64];
  int n = snprintf(b, sizeof b, "%04lld-%02lld-%02lldT%02lld:%02lld:%02lld.%03lldZ", (long long)y, (long long)m, (long long)d,
                   (long long)(rem / 3600000), (long long)(rem / 60000 % 60), (long long)(rem / 1000 % 60), (long long)(rem % 1000));
  return av_copy(b, n);
}

static AvStr av_from_code(int64_t c);
/* JSON input: parse to a tree, then convert to typed values (generated code). */
enum { AVJ_NULL, AVJ_BOOL, AVJ_NUM, AVJ_STR, AVJ_ARR, AVJ_OBJ, AVJ_REF };
/* `AVJ_REF`: any other value held in an `any` - an object, array, map or closure - with the function that
 * prints it, which also tells the types apart. */
/* `elem`: for a typed array held in an `any`, the function that gives one element as an `any`. */
typedef struct AvJ { int kind; bool b; int is_int; int64_t i; double num; AvStr s; struct AvJ** items; AvStr* keys; int64_t n; void* ref; AvStr (*show)(void*); struct AvJ* (*elem)(void*); const void* aux; } AvJ;
typedef struct { struct AvJ* (*k)(void*); struct AvJ* (*v)(void*); void (*tk)(struct AvJ*, void*); void (*tv)(struct AvJ*, void*); } AvMapConv;
/* `soft`: text that is well formed but not accepted, such as a lone surrogate. */
typedef struct { const char* p; int64_t len, pos; int soft; int bail; } AvJP;
static void av_json_fail(AvJP* jp) {
  int64_t line = 1, col = 1;
  for (int64_t k = 0; k < jp->pos && k < jp->len; k++) { if (jp->p[k] == '\n') { line++; col = 1; } else if (((unsigned char)jp->p[k] & 0xC0) != 0x80) col++; }
  char b[96]; snprintf(b, sizeof b, "invalid JSON (line %lld, column %lld)", (long long)line, (long long)col);
  av_panic(b);
}
static void av_json_ws(AvJP* jp) { while (jp->pos < jp->len && (jp->p[jp->pos] == ' ' || jp->p[jp->pos] == '\n' || jp->p[jp->pos] == '\t' || jp->p[jp->pos] == '\r')) jp->pos++; }
static int av_json_hex4(AvJP* jp) {
  if (jp->pos + 4 > jp->len) av_json_fail(jp);
  int v = 0;
  for (int k = 0; k < 4; k++) {
    char c = jp->p[jp->pos++]; int d = (c >= '0' && c <= '9') ? c - '0' : (c >= 'a' && c <= 'f') ? c - 'a' + 10 : (c >= 'A' && c <= 'F') ? c - 'A' + 10 : -1;
    if (d < 0) { jp->pos--; av_json_fail(jp); }
    v = v * 16 + d;
  }
  return v;
}
static AvStr av_json_string(AvJP* jp) {
  jp->pos++; /* opening quote */
  int64_t run = jp->pos;
  while (jp->pos < jp->len) {
    unsigned char c = (unsigned char)jp->p[jp->pos];
    if (c == '"') { AvStr s = av_copy(jp->p + run, jp->pos - run); jp->pos++; return s; }
    if (c < 0x20 || c == '\\') break;
    jp->pos++;
  }
  AvBuf b = { 0 };
  av_buf_add(&b, (AvStr){ jp->p + run, jp->pos - run });
  for (;;) {
    if (jp->pos >= jp->len) av_json_fail(jp);
    unsigned char c = (unsigned char)jp->p[jp->pos];
    if (c == '"') { jp->pos++; break; }
    if (c < 0x20) av_json_fail(jp);
    if (c != '\\') { av_buf_add(&b, (AvStr){ jp->p + jp->pos, 1 }); jp->pos++; continue; }
    jp->pos++;
    if (jp->pos >= jp->len) av_json_fail(jp);
    char e = jp->p[jp->pos++];
    const char* one = e == 'n' ? "\n" : e == 't' ? "\t" : e == 'r' ? "\r" : e == 'b' ? "\b" : e == 'f' ? "\f" : e == '"' ? "\"" : e == '\\' ? "\\" : e == '/' ? "/" : NULL;
    if (one) { av_buf_add(&b, (AvStr){ one, 1 }); continue; }
    if (e != 'u') { jp->pos--; av_json_fail(jp); }
    int64_t cp = av_json_hex4(jp);
    /* A surrogate half must be one of a pair (a high half, then `\u` and a low half). */
    if (cp >= 0xD800 && cp <= 0xDBFF) {
      if (!(jp->pos + 1 < jp->len && jp->p[jp->pos] == '\\' && jp->p[jp->pos + 1] == 'u')) { jp->soft = 1; cp = 0xFFFD; }
      else {
        jp->pos += 2;
        int lo = av_json_hex4(jp);
        if (lo < 0xDC00 || lo > 0xDFFF) { jp->soft = 1; cp = 0xFFFD; }
        else cp = 0x10000 + ((cp - 0xD800) << 10) + (lo - 0xDC00);
      }
    } else if (cp >= 0xDC00 && cp <= 0xDFFF) {
      jp->soft = 1; cp = 0xFFFD;
    }
    av_buf_add(&b, av_from_code(cp));
  }
  AvStr s = av_buf_str(&b);
  return av_copy(s.p, s.len);
}
/* A key given twice in one object: the last value wins and stays at the first one's place. */
static void av_json_dedupe(AvJ* j) {
  int64_t n = j->n; if (n < 2) return;
  int64_t cap = 16; while (cap < 2 * n) cap *= 2;
  int64_t* tab = av_alloc((size_t)cap * sizeof(int64_t));
  for (int64_t k = 0; k < cap; k++) tab[k] = -1;
  int64_t out = 0;
  for (int64_t i = 0; i < n; i++) {
    uint64_t h = av_str_hash(j->keys[i].p, j->keys[i].len);
    h &= (uint64_t)(cap - 1);
    int64_t found = -1;
    while (tab[h] >= 0) { if (av_str_eq(j->keys[tab[h]], j->keys[i])) { found = tab[h]; break; } h = (h + 1) & (uint64_t)(cap - 1); }
    if (found >= 0) { j->items[found] = j->items[i]; }
    else { tab[h] = out; j->keys[out] = j->keys[i]; j->items[out] = j->items[i]; out++; }
  }
  j->n = out;
}
static AvJ* av_json_value(AvJP* jp, int depth) {
  if (depth > 512) av_json_fail(jp);
  av_json_ws(jp);
  if (jp->pos >= jp->len) av_json_fail(jp);
  AvJ* j = av_alloc(sizeof *j); memset(j, 0, sizeof *j);
  char c = jp->p[jp->pos];
  if (c == '"') { j->kind = AVJ_STR; j->s = av_json_string(jp); return j; }
  if (c == '{' || c == '[') {
    int obj = c == '{'; char close = obj ? '}' : ']';
    j->kind = obj ? AVJ_OBJ : AVJ_ARR;
    jp->pos++;
    int64_t cap = 0;
    av_json_ws(jp);
    if (jp->pos < jp->len && jp->p[jp->pos] == close) { jp->pos++; return j; }
    for (;;) {
      if (j->n == cap) {
        cap = cap ? cap * 2 : 8;
        AvJ** ni = av_alloc((size_t)cap * sizeof(AvJ*)); if (j->n) memcpy(ni, j->items, (size_t)j->n * sizeof(AvJ*)); j->items = ni;
        if (obj) { AvStr* nk = av_alloc((size_t)cap * sizeof(AvStr)); if (j->n) memcpy(nk, j->keys, (size_t)j->n * sizeof(AvStr)); j->keys = nk; }
      }
      if (obj) {
        av_json_ws(jp);
        if (jp->pos >= jp->len || jp->p[jp->pos] != '"') av_json_fail(jp);
        j->keys[j->n] = av_json_string(jp);
        av_json_ws(jp);
        if (jp->pos >= jp->len || jp->p[jp->pos] != ':') av_json_fail(jp);
        jp->pos++;
      }
      j->items[j->n] = av_json_value(jp, depth + 1);
      j->n++;
      av_json_ws(jp);
      if (jp->pos >= jp->len) av_json_fail(jp);
      if (jp->p[jp->pos] == ',') { jp->pos++; continue; }
      if (jp->p[jp->pos] == close) { jp->pos++; if (obj) av_json_dedupe(j); return j; }
      av_json_fail(jp);
    }
  }
  if (jp->len - jp->pos >= 4 && memcmp(jp->p + jp->pos, "true", 4) == 0) { j->kind = AVJ_BOOL; j->b = true; jp->pos += 4; return j; }
  if (jp->len - jp->pos >= 5 && memcmp(jp->p + jp->pos, "false", 5) == 0) { j->kind = AVJ_BOOL; jp->pos += 5; return j; }
  if (jp->len - jp->pos >= 4 && memcmp(jp->p + jp->pos, "null", 4) == 0) { j->kind = AVJ_NULL; jp->pos += 4; return j; }
  /* Number */
  int64_t start = jp->pos; int is_int = 1, digits = 0;
  if (jp->pos < jp->len && jp->p[jp->pos] == '-') jp->pos++;
  while (jp->pos < jp->len && jp->p[jp->pos] >= '0' && jp->p[jp->pos] <= '9') {
    if (digits == 1 && jp->p[jp->pos - 1] == '0') av_json_fail(jp); /* no leading zeros */
    jp->pos++; digits++;
  }
  if (!digits) av_json_fail(jp);
  if (jp->pos < jp->len && jp->p[jp->pos] == '.') { is_int = 0; jp->pos++; digits = 0; while (jp->pos < jp->len && jp->p[jp->pos] >= '0' && jp->p[jp->pos] <= '9') { jp->pos++; digits++; } if (!digits) av_json_fail(jp); }
  if (jp->pos < jp->len && (jp->p[jp->pos] == 'e' || jp->p[jp->pos] == 'E')) {
    is_int = 0; jp->pos++;
    if (jp->pos < jp->len && (jp->p[jp->pos] == '+' || jp->p[jp->pos] == '-')) jp->pos++;
    digits = 0; while (jp->pos < jp->len && jp->p[jp->pos] >= '0' && jp->p[jp->pos] <= '9') { jp->pos++; digits++; } if (!digits) av_json_fail(jp);
  }
  if (is_int && jp->pos - start <= 18) {
    const char* q = jp->p + start; int neg = *q == '-'; uint64_t acc = 0;
    for (q += neg; q < jp->p + jp->pos; q++) acc = acc * 10 + (uint64_t)(*q - '0');
    /* (a whole number has no -0: that is a `number`) */
    j->kind = AVJ_NUM; j->is_int = !(neg && acc == 0); j->i = neg ? (int64_t)(0 - acc) : (int64_t)acc; j->num = neg ? -(double)acc : (double)acc;
    return j;
  }
  /* The whole number is read, however long */
  int64_t n = jp->pos - start; char* nb = av_alloc((size_t)n + 1);
  memcpy(nb, jp->p + start, (size_t)n); nb[n] = 0;
  j->kind = AVJ_NUM; j->num = av_dec(nb, n);
  j->is_int = 0;
  if (is_int) {
    /* (no `errno`: this parser is also built freestanding) a whole number that fits 64 bits is read exactly */
    const char* q = nb; int neg = 0; uint64_t acc = 0; int fits = 1;
    if (*q == '-') { neg = 1; q++; }
    for (; *q; q++) { uint64_t dg = (uint64_t)(*q - '0'); if (acc > (~(uint64_t)0 - dg) / 10) { fits = 0; break; } acc = acc * 10 + dg; }
    if (fits && (neg ? acc <= 9223372036854775808ULL : acc <= 9223372036854775807ULL)) { j->is_int = 1; j->i = neg ? (int64_t)(0 - acc) : (int64_t)acc; }
  }
  if (j->is_int) { }
  else if (j->num == floor(j->num) && fabs(j->num) < 9007199254740992.0 && !(j->num == 0 && jp->p[start] == '-')) { j->is_int = 1; j->i = (int64_t)j->num; } /* (`2.0` in JSON is the whole number 2: it prints `2`, as on the other targets) */
  return j;
}
static AvJ* av_json_parse(AvStr text) {
  AvJP jp = { text.p, text.len, 0 };
  AvJ* j = av_json_value(&jp, 0);
  av_json_ws(&jp);
  if (jp.pos != jp.len) av_json_fail(&jp);
  if (jp.soft) av_panic("invalid JSON");
  return j;
}
/* Where a value is in the JSON text, for the messages: `$`, then `.key` or `[i]` a level. The text is
 * made only when a message needs it. */
typedef struct AvJPath { const struct AvJPath* up; AvStr key; int64_t idx; } AvJPath;
static AvStr av_json_path_text(const AvJPath* p) {
  if (!p) return AV_S("$");
  AvStr up = av_json_path_text(p->up);
  if (p->idx < 0) return av_cat(3, (AvStr[]){ up, AV_S("."), p->key });
  return av_cat(4, (AvStr[]){ up, AV_S("["), av_istr(p->idx), AV_S("]") });
}
static void av_json_bad(const char* what, const AvJPath* path, AvJ* j) {
  static const char* kinds[] = { "null", "boolean", "number", "string", "array", "object" };
  char tail[64]; snprintf(tail, sizeof tail, ", found %s", kinds[j->kind]);
  av_panic_str(av_cat(5, (AvStr[]){ AV_S("JSON does not match: expected "), (AvStr){ what, (int64_t)strlen(what) }, AV_S(" at "), av_json_path_text(path), (AvStr){ tail, (int64_t)strlen(tail) } }));
}
static AvJ* av_json_field(AvJ* o, AvStr key) { for (int64_t k = o->n - 1; k >= 0; k--) if (av_str_eq(o->keys[k], key)) return o->items[k]; return NULL; }
static void av_json_missing(const AvJPath* path, AvStr key) { av_panic_str(av_cat(2, (AvStr[]){ AV_S("JSON does not match: missing field "), av_json_path_text(&(AvJPath){ path, key, -1 }) })); }
static int64_t av_jd_int(AvJ* j, const AvJPath* path) {
  if (j->kind != AVJ_NUM) av_json_bad("integer", path, j);
  if (j->is_int) return j->i;
  if (j->num != floor(j->num) || fabs(j->num) >= 9007199254740992.0) av_panic_str(av_cat(3, (AvStr[]){ AV_S("JSON does not match: expected integer at "), av_json_path_text(path), AV_S(", found a number with a fraction") }));
  return (int64_t)j->num;
}
static double av_jd_num(AvJ* j, const AvJPath* path) { if (j->kind != AVJ_NUM) av_json_bad("number", path, j); return j->num; }
static bool av_jd_bool(AvJ* j, const AvJPath* path) { if (j->kind != AVJ_BOOL) av_json_bad("boolean", path, j); return j->b; }
static AvStr av_jd_str(AvJ* j, const AvJPath* path) { if (j->kind != AVJ_STR) av_json_bad("string", path, j); return j->s; }
/* `json.parse` into a known type straight from the text. */
static bool av_jq_at(AvJP* jp, int d, char c) {
  av_json_ws(jp);
  if (d > 512 || jp->pos >= jp->len || jp->p[jp->pos] != c) { jp->bail = 1; return false; }
  return true;
}
/* After a value in an array or object: `,` (true) or the closing byte (false, read); else bail (false). */
static bool av_jq_more(AvJP* jp, char close) {
  av_json_ws(jp);
  if (jp->pos < jp->len && jp->p[jp->pos] == ',') { jp->pos++; return true; }
  if (jp->pos < jp->len && jp->p[jp->pos] == close) jp->pos++; else jp->bail = 1;
  return false;
}
/* A number's text as av_json_value reads it (start in *start; whether whole); false (bail) on anything else. */
static bool av_jq_token(AvJP* jp, int d, int64_t* start, int* whole) {
  av_json_ws(jp);
  if (d > 512 || jp->pos >= jp->len) { jp->bail = 1; return false; }
  int64_t i = jp->pos, digits = 0; const char* p = jp->p; *start = i; *whole = 1;
  if (i < jp->len && p[i] == '-') i++;
  int64_t first = i;
  while (i < jp->len && p[i] >= '0' && p[i] <= '9') { i++; digits++; }
  if (!digits || (digits > 1 && p[first] == '0')) { jp->bail = 1; return false; }
  if (i < jp->len && p[i] == '.') { *whole = 0; i++; digits = 0; while (i < jp->len && p[i] >= '0' && p[i] <= '9') { i++; digits++; } if (!digits) { jp->bail = 1; return false; } }
  if (i < jp->len && (p[i] == 'e' || p[i] == 'E')) {
    *whole = 0; i++;
    if (i < jp->len && (p[i] == '+' || p[i] == '-')) i++;
    digits = 0; while (i < jp->len && p[i] >= '0' && p[i] <= '9') { i++; digits++; } if (!digits) { jp->bail = 1; return false; }
  }
  jp->pos = i;
  return true;
}
static int64_t av_jq_int(AvJP* jp, int d) {
  int64_t s; int whole;
  if (!av_jq_token(jp, d, &s, &whole)) return 0;
  if (!whole || jp->pos - s > 18) { jp->bail = 1; return 0; }
  const char* q = jp->p + s; int neg = *q == '-'; uint64_t acc = 0;
  for (q += neg; q < jp->p + jp->pos; q++) acc = acc * 10 + (uint64_t)(*q - '0');
  return neg ? (int64_t)(0 - acc) : (int64_t)acc;
}
static double av_jq_num(AvJP* jp, int d) {
  int64_t s; int whole;
  if (!av_jq_token(jp, d, &s, &whole)) return 0;
  int64_t n = jp->pos - s;
  if (whole && n <= 18) {
    const char* q = jp->p + s; int neg = *q == '-'; uint64_t acc = 0;
    for (q += neg; q < jp->p + jp->pos; q++) acc = acc * 10 + (uint64_t)(*q - '0');
    return neg ? -(double)acc : (double)acc;
  }
  if (n >= 64) { jp->bail = 1; return 0; }
  char nb[64]; memcpy(nb, jp->p + s, (size_t)n); nb[n] = 0;
  return av_dec(nb, n);
}
static bool av_jq_bool(AvJP* jp, int d) {
  av_json_ws(jp);
  if (d <= 512 && jp->len - jp->pos >= 4 && memcmp(jp->p + jp->pos, "true", 4) == 0) { jp->pos += 4; return true; }
  if (d <= 512 && jp->len - jp->pos >= 5 && memcmp(jp->p + jp->pos, "false", 5) == 0) { jp->pos += 5; return false; }
  jp->bail = 1; return false;
}
static AvStr av_jq_str(AvJP* jp, int d) { if (!av_jq_at(jp, d, '"')) return AV_S(""); return av_json_string(jp); }
static AvJ* av_jq_any(AvJP* jp, int d) { return av_json_value(jp, d); }
/* `null` here (read: true), for a `T | null`. */
static bool av_jq_null(AvJP* jp, int d) {
  av_json_ws(jp);
  if (d > 512) { jp->bail = 1; return false; }
  if (jp->len - jp->pos >= 4 && memcmp(jp->p + jp->pos, "null", 4) == 0) { jp->pos += 4; return true; }
  return false;
}
/* An object's key: the bytes in the text when it has no escape (only compared), else av_json_string's copy. */
static AvStr av_jq_key(AvJP* jp) {
  av_json_ws(jp);
  if (jp->pos >= jp->len || jp->p[jp->pos] != '"') { jp->bail = 1; return AV_S(""); }
  int64_t i = jp->pos + 1;
  while (i < jp->len && jp->p[i] != '"' && jp->p[i] != '\\' && (unsigned char)jp->p[i] >= 0x20) i++;
  AvStr k;
  if (i < jp->len && jp->p[i] == '"') { k = (AvStr){ (char*)jp->p + jp->pos + 1, i - jp->pos - 1 }; jp->pos = i + 1; }
  else k = av_json_string(jp);
  av_json_ws(jp);
  if (jp->pos >= jp->len || jp->p[jp->pos] != ':') { jp->bail = 1; return k; }
  jp->pos++;
  return k;
}
/* The end of a typed read: the value is right when nothing bailed and only space is left; else start again. */
static bool av_jq_done(AvJP* jp) {
  if (jp->bail) return false;
  av_json_ws(jp);
  return jp->pos == jp->len && !jp->soft;
}

/* Dates: `YYYY-MM-DD` or `YYYY-MM-DDTHH:MM:SS(.mmm)?Z?`. */
static int av_digits(const char* p, int n, int64_t* out) {
  int64_t v = 0;
  for (int i = 0; i < n; i++) { if (p[i] < '0' || p[i] > '9') return 0; v = v * 10 + (p[i] - '0'); }
  *out = v; return 1;
}
static int64_t av_parse_iso(AvStr s) {
  int64_t y = 0, mo = 0, d = 0, hh = 0, mi = 0, ss = 0, ms = 0, oh = 0, om = 0, osign = 1;
  int ok = s.len >= 10 && av_digits(s.p, 4, &y) && s.p[4] == '-' && av_digits(s.p + 5, 2, &mo) && s.p[7] == '-' && av_digits(s.p + 8, 2, &d);
  int64_t i = 10;
  if (ok && s.len > 10) {
    ok = s.len >= 19 && s.p[10] == 'T' && av_digits(s.p + 11, 2, &hh) && s.p[13] == ':' && av_digits(s.p + 14, 2, &mi) && s.p[16] == ':' && av_digits(s.p + 17, 2, &ss);
    i = 19;
    if (ok && i < s.len && s.p[i] == '.') {
      int n = 0; i++;
      while (i < s.len && n < 3 && s.p[i] >= '0' && s.p[i] <= '9') { ms = ms * 10 + (s.p[i] - '0'); i++; n++; }
      if (n == 0) ok = 0;
      for (; n < 3; n++) ms *= 10;
    }
    if (ok && i < s.len && s.p[i] == 'Z') i++;
    else if (ok && i + 6 <= s.len && (s.p[i] == '+' || s.p[i] == '-')) {
      /* `+02:00` means the clock there is two hours ahead of UTC. */
      ok = av_digits(s.p + i + 1, 2, &oh) && s.p[i + 3] == ':' && av_digits(s.p + i + 4, 2, &om);
      if (s.p[i] == '-') osign = -1;
      i += 6;
    }
  }
  /* A day the month doesn't have, like 30 February, is an error rather than "2 March" */
  int64_t mdays = mo == 2 ? (((y % 4 == 0 && y % 100 != 0) || y % 400 == 0) ? 29 : 28) : (mo == 4 || mo == 6 || mo == 9 || mo == 11) ? 30 : 31;
  if (!ok || i != s.len || mo < 1 || mo > 12 || d < 1 || d > mdays || hh > 23 || mi > 59 || ss > 59 || oh > 23 || om > 59) {
    av_panic_str(av_cat(3, (AvStr[]){ AV_S("invalid date `"), s, AV_S("` (expected YYYY-MM-DD or YYYY-MM-DDTHH:MM:SSZ)") }));
  }
  int64_t y2 = mo <= 2 ? y - 1 : y, era = av_floor_div(y2, 400), yoe = y2 - era * 400;
  int64_t doy = (153 * (mo > 2 ? mo - 3 : mo + 9) + 2) / 5 + d - 1, doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
  return (era * 146097 + doe - 719468) * 86400000 + hh * 3600000 + mi * 60000 + ss * 1000 + ms - osign * (oh * 3600000 + om * 60000);
}

#ifndef AEVIUM_FREESTANDING
/* Library functions: the same algorithms as compiler/interp.av and aevium_rt.mjs. */
#ifdef _WIN32
#include <process.h>
/* The few Windows functions used are declared here, as above, instead of including <windows.h>. */
typedef struct { unsigned long cb; char* reserved; char* desktop; char* title; unsigned long x, y, xsize, ysize, xchars, ychars, fill, flags; unsigned short show, cb2; unsigned char* reserved2; void* in; void* out; void* err; } AvStartupInfo;
typedef struct { void* process; void* thread; unsigned long pid, tid; } AvProcessInfo;
typedef struct { unsigned long length; void* descriptor; int inherit; } AvSecurity;
typedef struct { unsigned long attrs, created[2], accessed[2], written[2], size_high, size_low; } AvFileInfo;
__declspec(dllimport) int __stdcall CreateProcessW(const unsigned short*, unsigned short*, void*, void*, int, unsigned long, void*, const unsigned short*, AvStartupInfo*, AvProcessInfo*);
__declspec(dllimport) int __stdcall MultiByteToWideChar(unsigned int, unsigned long, const char*, int, unsigned short*, int);
__declspec(dllimport) unsigned long __stdcall WaitForSingleObject(void*, unsigned long);
__declspec(dllimport) int __stdcall GetExitCodeProcess(void*, unsigned long*);
__declspec(dllimport) int __stdcall CloseHandle(void*);
__declspec(dllimport) void* __stdcall CreateFileW(const unsigned short*, unsigned long, unsigned long, AvSecurity*, unsigned long, unsigned long, void*);
__declspec(dllimport) int __stdcall ReadFile(void*, void*, unsigned long, unsigned long*, void*);
__declspec(dllimport) int __stdcall WriteFile(void*, const void*, unsigned long, unsigned long*, void*);
__declspec(dllimport) unsigned long __stdcall SetFilePointer(void*, long, long*, unsigned long);
__declspec(dllimport) unsigned long __stdcall GetLastError(void);
__declspec(dllimport) void __stdcall SetLastError(unsigned long);
/* File names go to Windows as UTF-16: `av_win_wide`. */
__declspec(dllimport) int __stdcall MoveFileExW(const unsigned short*, const unsigned short*, unsigned long);
__declspec(dllimport) unsigned long __stdcall GetFileAttributesW(const unsigned short*);
__declspec(dllimport) int __stdcall GetFileAttributesExW(const unsigned short*, int, void*);
#define av_stat_t struct __stat64
#define av_stat(p, st) _stat64(p, st)
#define av_chdir(p) _chdir(p)
#define av_getpid() _getpid()
#else
#include <fcntl.h>
#ifndef __wasi__
#include <sys/wait.h>
#endif
extern char** environ;
#define av_stat_t struct stat
#define av_stat(p, st) stat(p, st)
#define av_chdir(p) chdir(p)
#ifdef __wasi__
#define av_getpid() 1 /* WASI has no process numbers: the program is alone in its sandbox */
#else
#define av_getpid() getpid()
#endif
#endif
static AvStr av_cs(const char* s) { return (AvStr){ s, (int64_t)strlen(s) }; }
#endif /* !AEVIUM_FREESTANDING (the math below needs no operating system) */

static uint64_t av_uabs(int64_t a) { return a < 0 ? 0 - (uint64_t)a : (uint64_t)a; }
static uint64_t av_gcd_u(uint64_t a, uint64_t b) { while (b) { uint64_t t = a % b; a = b; b = t; } return a; }
static int64_t av_gcd(int64_t a, int64_t b) { return (int64_t)av_gcd_u(av_uabs(a), av_uabs(b)); }
static int64_t av_lcm(int64_t a, int64_t b) { uint64_t p = av_uabs(a), q = av_uabs(b); return (p == 0 || q == 0) ? 0 : (int64_t)(p / av_gcd_u(p, q) * q); }
/* A * b % m for a, b < m < 2^63, by doubling (no 128-bit numbers needed). */
static uint64_t av_mulmod(uint64_t a, uint64_t b, uint64_t m) {
  uint64_t r = 0;
  while (b) { if (b & 1) { r += a; if (r >= m) r -= m; } a += a; if (a >= m) a -= m; b >>= 1; }
  return r;
}
static int64_t av_pow_mod(int64_t base, int64_t exponent, int64_t modulus) {
  if (exponent < 0 || modulus <= 0) {
    char b[160]; snprintf(b, sizeof b, "powMod needs an exponent of 0 or more and a modulus above 0 (got %lld and %lld)", (long long)exponent, (long long)modulus); av_panic(b);
  }
  int64_t first = base % modulus; if (first < 0) first += modulus;
  uint64_t m = (uint64_t)modulus, b = (uint64_t)first, e = (uint64_t)exponent, r = 1 % m;
  while (e) { if (e & 1) r = av_mulmod(r, b, m); b = av_mulmod(b, b, m); e >>= 1; }
  return (int64_t)r;
}

/* The per-target part of `internal.random` (lib/crypto/random.av); the sampling is Aevium code. */
#ifndef AEVIUM_FREESTANDING
static void av_random_set_source(AvFn* f) {
  (void)f;
  av_panic("random.setSource is for programs without an operating system (a kernel's random source): here random bytes come from the operating system");
}
/* The system's source: av_os_random, with the hash seed above. */
static void av_secure_fill(unsigned char* p, int64_t n) { av_os_random(p, n); }
#else
/* Random bytes without an operating system: the source the kernel set with `random.setSource`, else the
 * processor's instruction through the health tests, else the program stops: bytes for keys never come from a
 * guess. */
static AvFn* av_random_source = NULL;
static void av_random_set_source(AvFn* f) {
  static int rooted = 0;
  if (!rooted) { av_gc_root(&av_random_source, sizeof av_random_source); rooted = 1; }
  av_random_source = f;
}
static void av_secure_fill(unsigned char* p, int64_t n) {
  int64_t done = 0;
  if (av_random_source) {
    while (done < n) {
      AvArr* got = ((AvArr* (*)(void*, int64_t))av_random_source->fn)(av_random_source->env, n - done);
      if (!got || got->len <= 0) {
        char b[160]; snprintf(b, sizeof b, "the random source set with random.setSource gave no bytes (%lld of %lld so far)", (long long)done, (long long)n); av_panic(b);
      }
      int64_t k = got->len < n - done ? got->len : n - done;
      memcpy(p + done, got->data, (size_t)k);
      done += k;
    }
    return;
  }
  while (done < n) {
    int k = 0;
    uint64_t w = av_kernel_cpu_word(&k);
    for (int i = 0; i < k && done < n; i++) p[done++] = (unsigned char)(w >> (8 * i));
  }
}
#endif /* AEVIUM_FREESTANDING */
static AvArr* av_random_bytes(int64_t n) {
  if (n < 0) n = 0;
  AvArr* a = av_arr_lit(1, 0, NULL);
  a->data = av_alloc_raw(av_room(n, 1) + 1); a->cap = n + 1; a->len = n;
  av_secure_fill((unsigned char*)a->data, n);
  return a;
}
/* `Math.random()`: 53 random bits / 2^53, every multiple of 2^-53 below 1 equally likely (lib/crypto/randomDraw.av
 * `random`). */
static double av_secure_random(void) {
  unsigned char b[7];
  av_secure_fill(b, 7);
  uint64_t v = b[0] & 31u;
  for (int i = 1; i < 7; i++) v = v * 256u + b[i];
  return (double)v / 9007199254740992.0;
}

/* Text: also in freestanding programs, no operating system needed. */
#ifdef AEVIUM_FREESTANDING
/* `av_uabs` is with the math above, which freestanding programs have too. */
static AvStr av_cs(const char* s) { return (AvStr){ s, (int64_t)strlen(s) }; }
#endif
static void av_base_check(const char* what, int64_t base) {
  if (base < 2 || base > 36) { char b[96]; snprintf(b, sizeof b, "%s needs a base from 2 to 36 (got %lld)", what, (long long)base); av_panic(b); }
}
static AvStr av_to_base(int64_t n, int64_t base, int64_t digits) {
  av_base_check("toBase", base);
  char buf[1100]; int i = (int)sizeof buf; int64_t count = 0;
  uint64_t v = av_uabs(n);
  if (digits > 1024) digits = 1024;
  do { buf[--i] = "0123456789abcdefghijklmnopqrstuvwxyz"[v % (uint64_t)base]; v /= (uint64_t)base; count++; } while (v);
  while (count < digits) { buf[--i] = '0'; count++; }
  if (n < 0) buf[--i] = '-';
  return av_copy(buf + i, (int64_t)sizeof buf - i);
}
static int av_digit_of(char c) { return (c >= '0' && c <= '9') ? c - '0' : (c >= 'a' && c <= 'z') ? c - 'a' + 10 : (c >= 'A' && c <= 'Z') ? c - 'A' + 10 : 99; }
static int64_t av_from_base(AvStr s, int64_t base) {
  av_base_check("fromBase", base);
  int neg = s.len > 0 && s.p[0] == '-';
  int64_t i = (neg || (s.len > 0 && s.p[0] == '+')) ? 1 : 0;
  int ok = i < s.len;
  uint64_t limit = neg ? (uint64_t)1 << 63 : ((uint64_t)1 << 63) - 1, v = 0;
  for (; ok && i < s.len; i++) {
    uint64_t d = (uint64_t)av_digit_of(s.p[i]);
    if (d >= (uint64_t)base) { ok = 0; break; }
    if (v > (limit - d) / (uint64_t)base) av_panic_str(av_cat(3, (AvStr[]){ AV_S("`"), s, AV_S("` is too large for an integer") }));
    v = v * (uint64_t)base + d;
  }
  if (!ok) { char b[64]; snprintf(b, sizeof b, "` is not a base-%lld number", (long long)base); av_panic_str(av_cat(3, (AvStr[]){ AV_S("`"), s, av_cs(b) })); }
  return neg ? (int64_t)(0 - v) : (int64_t)v;
}
static AvStr av_to_hex(AvArr* a) {
  char* p = av_alloc_raw((size_t)a->len * 2 + 1);
  for (int64_t i = 0; i < a->len; i++) {
    unsigned char b = (unsigned char)a->data[i];
    p[2 * i] = "0123456789abcdef"[b >> 4]; p[2 * i + 1] = "0123456789abcdef"[b & 15];
  }
  p[a->len * 2] = 0;
  return (AvStr){ p, a->len * 2 };
}
static AvArr* av_from_hex(AvStr s) {
  if (s.len % 2 != 0) av_panic("invalid hexadecimal text: it needs two characters per byte");
  AvArr* a = av_arr_lit(1, 0, NULL);
  for (int64_t i = 0; i < s.len; i += 2) {
    int hi = av_digit_of(s.p[i]), lo = av_digit_of(s.p[i + 1]);
    if (hi > 15 || lo > 15) av_panic("invalid hexadecimal text: only 0-9 and a-f are allowed");
    unsigned char b = (unsigned char)((hi << 4) | lo);
    av_arr_push(a, &b);
  }
  return a;
}
static const char av_b64[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
static AvStr av_to_base64(AvArr* a) {
  const unsigned char* d = (const unsigned char*)a->data;
  char* p = av_alloc_raw((size_t)((a->len + 2) / 3 * 4) + 1);
  int64_t o = 0;
  for (int64_t i = 0; i < a->len; i += 3) {
    int64_t n = a->len - i < 3 ? a->len - i : 3;
    uint32_t v = ((uint32_t)d[i] << 16) | ((uint32_t)(n > 1 ? d[i + 1] : 0) << 8) | (uint32_t)(n > 2 ? d[i + 2] : 0);
    p[o++] = av_b64[v >> 18]; p[o++] = av_b64[(v >> 12) & 63];
    p[o++] = n > 1 ? av_b64[(v >> 6) & 63] : '='; p[o++] = n > 2 ? av_b64[v & 63] : '=';
  }
  p[o] = 0;
  return (AvStr){ p, o };
}
static AvArr* av_from_base64(AvStr s) {
  int64_t end = s.len;
  for (int k = 0; k < 2 && end > 0 && s.p[end - 1] == '='; k++) end--;
  AvArr* a = av_arr_lit(1, 0, NULL);
  uint32_t acc = 0; int bits = 0;
  for (int64_t i = 0; i < end; i++) {
    const char* at = s.p[i] ? strchr(av_b64, s.p[i]) : NULL;
    if (!at) av_panic("invalid Base64 text");
    acc = ((acc << 6) | (uint32_t)(at - av_b64)) & 0xFFFFFF;
    bits += 6;
    if (bits >= 8) { bits -= 8; unsigned char b = (unsigned char)(acc >> bits); av_arr_push(a, &b); }
  }
  if (end % 4 == 1) av_panic("invalid Base64 text");
  return a;
}
/* The code point that starts at byte `i`, and how many bytes it takes. */
static int64_t av_cp_at(AvStr s, int64_t i, int64_t* size) {
  const unsigned char* p = (const unsigned char*)s.p + i;
  int64_t n = av_u8len(p[0]);
  if (i + n > s.len || p[0] < 0x80) { *size = 1; return p[0]; }
  *size = n;
  if (n == 2) return ((p[0] & 0x1F) << 6) | (p[1] & 0x3F);
  if (n == 3) return ((p[0] & 0x0F) << 12) | ((p[1] & 0x3F) << 6) | (p[2] & 0x3F);
  return ((int64_t)(p[0] & 0x07) << 18) | ((p[1] & 0x3F) << 12) | ((p[2] & 0x3F) << 6) | (p[3] & 0x3F);
}
static AvArr* av_to_utf16(AvStr s) {
  AvArr* a = av_arr_lit(2, 0, NULL);
  for (int64_t i = 0, n = 1; i < s.len; i += n) {
    int64_t c = av_cp_at(s, i, &n);
    if (c >= 0x10000) {
      uint16_t hi = (uint16_t)(0xD800 + ((c - 0x10000) >> 10)), lo = (uint16_t)(0xDC00 + ((c - 0x10000) & 0x3FF));
      av_arr_push(a, &hi); av_arr_push(a, &lo);
    } else { uint16_t u = (uint16_t)c; av_arr_push(a, &u); }
  }
  return a;
}
static AvStr av_from_utf16(AvArr* a) {
  const uint16_t* u = (const uint16_t*)a->data;
  AvBuf b = { 0 };
  for (int64_t i = 0; i < a->len; i++) {
    int64_t c = u[i];
    if (c >= 0xD800 && c <= 0xDBFF && i + 1 < a->len && u[i + 1] >= 0xDC00 && u[i + 1] <= 0xDFFF) { c = 0x10000 + ((c - 0xD800) << 10) + (u[i + 1] - 0xDC00); i++; }
    else if (c >= 0xD800 && c <= 0xDFFF) c = 0xFFFD; /* half of a pair on its own */
    av_buf_add(&b, av_from_code(c));
  }
  AvStr s = av_buf_str(&b);
  return av_copy(s.p, s.len);
}
/* which: 0 digit, 1 letter, 2 letter or digit, 3 space, 4 upper case, 5 lower case. */
static bool av_text_is(AvStr s, int which) {
  if (s.len == 0) return false;
  for (int64_t i = 0, n = 1; i < s.len; i += n) {
    int64_t c = av_cp_at(s, i, &n);
    int digit = c >= '0' && c <= '9';
    int upper = av_case_cp((int)c, 0) != c || c == 0x130;
    int lower = av_case_cp((int)c, 1) != c || c == 0xDF || c == 0x131 || c == 0x138 || c == 0x149 || c == 0x17F || c == 0x390 || c == 0x3B0 || c == 0x3C2;
    int yes = which == 0 ? digit : which == 1 ? (upper || lower) : which == 2 ? (digit || upper || lower) : which == 3 ? (c == ' ' || (c >= 9 && c <= 13)) : which == 4 ? upper : lower;
    if (!yes) return false;
  }
  return true;
}
/* C libraries (`extern "lib" function`, `mem.c_string`, ...). */
/* The text conversions work in freestanding programs too. */
static int64_t av_c_string(AvStr s) {
  char* p = av_raw_alloc(s.len + 1);
  memcpy(p, s.p, (size_t)s.len); p[s.len] = 0;
  return (int64_t)(intptr_t)p;
}
static int64_t av_wide_string(AvStr s) {
  AvArr* a = av_to_utf16(s);
  uint16_t* p = av_raw_alloc((a->len + 1) * 2);
  memcpy(p, a->data, (size_t)a->len * 2); p[a->len] = 0;
  return (int64_t)(intptr_t)p;
}
static AvStr av_read_c_string(int64_t at) {
  const char* p = (const char*)(intptr_t)at;
  if (!p) av_panic("readCString: the address is 0");
  return av_copy(p, (int64_t)strlen(p));
}
static AvStr av_read_wide_string(int64_t at) {
  uint16_t* p = (uint16_t*)(intptr_t)at;
  if (!p) av_panic("read_wide_string: the address is 0");
  int64_t n = 0;
  while (p[n]) n++;
  AvArr a = { (char*)p, n, n, 2 };
  return av_from_utf16(&a);
}
#ifndef AEVIUM_FREESTANDING
/* A NUL-terminated copy of a string for one call into C (the collector frees it later). */
static const char* av_cstr_tmp(AvStr s) {
  char* p = av_alloc_raw((size_t)s.len + 1);
  memcpy(p, s.p, (size_t)s.len); p[s.len] = 0;
  return p;
}
#if defined(_WIN32) && !defined(_WIN64)
#define AV_STDCALL __stdcall
#else
#define AV_STDCALL
#endif
#if defined(AV_USES_DL) || (defined(AV_USES_NET) && defined(_WIN32))
#ifdef _WIN32
__declspec(dllimport) void* __stdcall LoadLibraryA(const char*);
__declspec(dllimport) int __stdcall SetDllDirectoryW(const unsigned short*);
__declspec(dllimport) void* __stdcall GetProcAddress(void*, const char*);
static void* av_dl_open(const char* lib) {
  char name[600];
  /* "c" is the system's C library, which is not the one inside the program */
  if (!strcmp(lib, "c")) lib = "ucrtbase.dll";
  /* Not from the current folder: a library there runs only when it is asked for by its path */
  SetDllDirectoryW(av_win_wide_c(""));
  void* h = LoadLibraryA(lib);
  if (!h && !strchr(lib, '.') && strlen(lib) < 500) { snprintf(name, sizeof name, "%s.dll", lib); h = LoadLibraryA(name); }
  return h;
}
static void* av_dl_find(void* h, const char* name) { return GetProcAddress(h, name); }
#else
#include <dlfcn.h>
static void* av_dl_open(const char* lib) {
  char name[600];
  /* "c": the program itself and the libraries it started with (the C library among them) */
  if (!strcmp(lib, "c")) return dlopen(NULL, RTLD_NOW);
  void* h = dlopen(lib, RTLD_NOW);
  if (h || strchr(lib, '/') || strstr(lib, ".so") || strlen(lib) > 500) return h;
#ifdef __APPLE__
  snprintf(name, sizeof name, "lib%s.dylib", lib);
  if ((h = dlopen(name, RTLD_NOW))) return h;
#endif
  snprintf(name, sizeof name, "lib%s.so", lib);
  if ((h = dlopen(name, RTLD_NOW))) return h;
  /* Without the development files only the versioned names exist: libm.so.6, libX11.so.6 */
  for (int v = 0; v < 10 && !h; v++) { snprintf(name, sizeof name, "lib%s.so.%d", lib, v); h = dlopen(name, RTLD_NOW); }
  return h;
}
static void* av_dl_find(void* h, const char* name) { return dlsym(h, name); }
#endif
/* The function `name` of the library `lib`; an error if either cannot be found. */
static void* av_dl_sym(const char* lib, const char* name) {
  static AV_TLS char msg[1300];
  void* h = av_dl_open(lib);
  if (!h) { snprintf(msg, sizeof msg, "could not load the C library `%.500s`", lib); av_panic(msg); }
  void* f = av_dl_find(h, name);
  if (!f) { snprintf(msg, sizeof msg, "the C library `%.500s` has no function `%.500s`", lib, name); av_panic(msg); }
  return f;
}
#endif

static int av_has_drive(AvStr p) { return p.len >= 2 && p.p[1] == ':' && ((p.p[0] >= 'a' && p.p[0] <= 'z') || (p.p[0] >= 'A' && p.p[0] <= 'Z')); }
static bool av_path_is_absolute(AvStr p) { return (p.len > 0 && av_is_sep(p.p[0])) || av_has_drive(p); }
static AvStr av_path_normalize(AvStr p) {
  int64_t d = av_has_drive(p) ? 2 : 0, lead = 0;
  while (d + lead < p.len && av_is_sep(p.p[d + lead])) lead++;
  /* Two separators at the very start are a network path: `//server/share` */
  AvStr root = lead == 0 ? AV_S("") : (lead == 2 && d == 0) ? AV_S("//") : AV_S("/");
  AvArr* parts = av_arr_lit(sizeof(AvStr), 0, NULL);
  int64_t start = d;
  for (int64_t i = d; i <= p.len; i++) {
    if (i < p.len && !av_is_sep(p.p[i])) continue;
    AvStr part = { p.p + start, i - start };
    start = i + 1;
    if (part.len == 0 || av_str_eq(part, AV_S("."))) continue;
    if (!av_str_eq(part, AV_S(".."))) av_arr_push(parts, &part);
    else if (parts->len && !av_str_eq(((AvStr*)parts->data)[parts->len - 1], AV_S(".."))) parts->len--;
    else if (root.len == 0) av_arr_push(parts, &part);
  }
  AvBuf b = { 0 };
  av_buf_add(&b, (AvStr){ p.p, d });
  av_buf_add(&b, root);
  for (int64_t i = 0; i < parts->len; i++) { if (i) av_buf_add(&b, AV_S("/")); av_buf_add(&b, ((AvStr*)parts->data)[i]); }
  if (b.len == 0) return AV_S(".");
  return av_copy(b.p, b.len);
}
static AvStr av_path_absolute(AvStr p) {
  if (av_path_is_absolute(p)) return av_path_normalize(p);
  return av_path_normalize(av_cat(3, (AvStr[]){ av_cwd(), AV_S("/"), p }));
}
static int64_t av_path_root_len(AvStr n) { int64_t r = av_has_drive(n) ? 2 : 0; while (r < n.len && n.p[r] == '/') r++; return r; }
static AvArr* av_path_parts(AvStr n, int64_t root) {
  AvStr rest = { n.p + root, n.len - root };
  if (rest.len == 0 || av_str_eq(rest, AV_S("."))) return av_arr_lit(sizeof(AvStr), 0, NULL);
  return av_split(rest, AV_S("/"));
}
static AvStr av_path_relative(AvStr from, AvStr to) {
  AvStr a = av_path_normalize(from), b = av_path_normalize(to);
  if (av_path_is_absolute(a) != av_path_is_absolute(b) || av_str_eq(a, AV_S("..")) || av_starts(a, AV_S("../"))) { a = av_path_absolute(from); b = av_path_absolute(to); }
  int64_t ra = av_path_root_len(a), rb = av_path_root_len(b);
  if (ra != rb || memcmp(a.p, b.p, (size_t)ra) != 0) return b;
  AvArr* pa = av_path_parts(a, ra); AvArr* pb = av_path_parts(b, rb);
  int64_t same = 0;
  while (same < pa->len && same < pb->len && av_str_eq(((AvStr*)pa->data)[same], ((AvStr*)pb->data)[same])) same++;
  AvBuf out = { 0 };
  for (int64_t i = same; i < pa->len; i++) { if (out.len) av_buf_add(&out, AV_S("/")); av_buf_add(&out, AV_S("..")); }
  for (int64_t i = same; i < pb->len; i++) { if (out.len) av_buf_add(&out, AV_S("/")); av_buf_add(&out, ((AvStr*)pb->data)[i]); }
  if (out.len == 0) return AV_S(".");
  return av_copy(out.p, out.len);
}
static AvStr av_path_stem(AvStr p) { AvStr b = av_path_basename(p); return (AvStr){ b.p, b.len - av_path_extension(p).len }; }
static AvStr av_path_join_all(AvArr* parts) {
  AvStr acc = AV_S("");
  for (int64_t i = 0; i < parts->len; i++) acc = av_path_join(acc, ((AvStr*)parts->data)[i]);
  return acc;
}

static bool av_is_file(AvStr p) { av_stat_t st; return !av_has_nul(p) && av_stat(av_cpath(p), &st) == 0 && (st.st_mode & S_IFMT) == S_IFREG; }
static void av_is_folder_fail(const char* what, AvStr p) { av_panic_str(av_cat(4, (AvStr[]){ av_cs(what), AV_S(" `"), p, AV_S("`: it is a folder") })); }
static int64_t av_file_size(AvStr p) {
  if (av_is_dir(p)) av_is_folder_fail("cannot read", p);
  av_stat_t st;
  if (av_stat(av_cpath(p), &st) != 0) av_fs_fail("cannot read", p);
  return (int64_t)st.st_size;
}
#ifdef _WIN32
static void av_win_errno(void) { unsigned long e = GetLastError(); errno = (e == 2 || e == 3) ? ENOENT : e == 5 ? EACCES : (e == 80 || e == 183) ? EEXIST : EIO; }
#endif
static int64_t av_file_modified(AvStr p) {
#ifdef _WIN32
  AvFileInfo info;
  if (!GetFileAttributesExW(av_win_wide(p.p, p.len), 0, &info)) { av_win_errno(); av_fs_fail("cannot read", p); }
  /* Windows counts in 100-nanosecond steps from the year 1601 */
  uint64_t t = ((uint64_t)info.written[1] << 32) | info.written[0];
  return (int64_t)(t / 10000) - 11644473600000LL;
#else
  struct stat st;
  if (stat(av_cpath(p), &st) != 0) av_fs_fail("cannot read", p);
#ifdef __APPLE__
  return (int64_t)st.st_mtimespec.tv_sec * 1000 + (int64_t)st.st_mtimespec.tv_nsec / 1000000; /* (with _DARWIN_C_SOURCE) */
#else
  return (int64_t)st.st_mtim.tv_sec * 1000 + (int64_t)st.st_mtim.tv_nsec / 1000000;
#endif
#endif
}
static void av_rename(AvStr from, AvStr to) {
#ifdef _WIN32
  if (!MoveFileExW(av_win_wide(from.p, from.len), av_win_wide(to.p, to.len), 3 /* replace an existing file; may copy across drives */)) { av_win_errno(); av_fs_fail("cannot rename", from); }
#else
  if (rename(av_cpath(from), av_cpath(to)) != 0) av_fs_fail("cannot rename", from);
#endif
}
static void av_copy_file(AvStr from, AvStr to) {
  if (av_is_dir(from)) av_is_folder_fail("cannot copy", from);
  FILE* in = av_fopen(av_cpath(from), "rb");
  if (!in) av_fs_fail("cannot copy", from);
  FILE* out = av_fopen(av_cpath(to), "wb");
  if (!out) { int e = errno; fclose(in); errno = e; av_fs_fail("cannot copy", from); }
  char chunk[65536]; size_t n;
  while ((n = fread(chunk, 1, sizeof chunk, in)) > 0) fwrite(chunk, 1, n, out);
  fclose(in); fclose(out);
}
static AvArr* av_read_lines(AvStr p) { return av_lines(av_read_file(p)); }
/* The names in a folder as the system has them (any bytes; unsorted), or NULL with `errno` set. */
static AvArr* av_list_dir(const char* path) {
  AvArr* a = av_arr_lit(sizeof(AvStr), 0, NULL);
#ifdef _WIN32
  size_t n = strlen(path);
  char* pat = av_alloc(n + 3); memcpy(pat, path, n); memcpy(pat + n, "/*", 3);
  struct _finddata_t fd; intptr_t h = _findfirst(pat, &fd);
  if (h == -1) { unsigned long at = GetFileAttributesW(av_win_wide_c(path)); if (errno == ENOENT && (at & 0x10) && at != 0xFFFFFFFFu) return a; return NULL; }
  do {
    if (strcmp(fd.name, ".") && strcmp(fd.name, "..")) { AvStr s = av_copy(fd.name, (int64_t)strlen(fd.name)); av_arr_push(a, &s); }
  } while (_findnext(h, &fd) == 0);
  _findclose(h);
#else
  DIR* d = opendir(path);
  if (!d) return NULL;
  struct dirent* e;
  while ((e = readdir(d))) {
    if (strcmp(e->d_name, ".") && strcmp(e->d_name, "..")) { AvStr s = av_copy(e->d_name, (int64_t)strlen(e->d_name)); av_arr_push(a, &s); }
  }
  closedir(d);
#endif
  return a;
}
/* 1: a real folder, 0: a file or a link (links are never followed), -1: nothing there. */
static int av_real_dir(const char* path) {
#ifdef _WIN32
  unsigned long attrs = GetFileAttributesW(av_win_wide_c(path));
  if (attrs == 0xFFFFFFFFu) { errno = ENOENT; return -1; }
  return (attrs & 0x10) && !(attrs & 0x400);
#else
  struct stat st;
  if (lstat(path, &st) != 0) return -1;
  return S_ISDIR(st.st_mode);
#endif
}
static void av_walk_into(AvStr dir, AvArr* out) {
  AvArr* names = av_list_dir(av_cpath(dir));
  if (!names) av_fs_fail("cannot read folder", dir);
  for (int64_t i = 0; i < names->len; i++) {
    AvStr path = av_walk_join(dir, ((AvStr*)names->data)[i]);
    path = av_copy(path.p, path.len);
    if (av_real_dir(path.p) == 1) av_walk_into(path, out); else { path = av_utf8_lossy(path.p, path.len); av_arr_push(out, &path); }
  }
}
static AvArr* av_walk(AvStr root) {
  av_no_nul(root);
  if (!av_is_dir(root)) {
    av_panic_str(av_cat(4, (AvStr[]){ AV_S("cannot read folder `"), root, AV_S("`: "), av_exists(root) ? AV_S("it is not a folder") : AV_S("no such file or folder") }));
  }
  AvArr* out = av_arr_lit(sizeof(AvStr), 0, NULL);
  av_walk_into(root, out);
  av_sort(out, av_cmp_str);
  return out;
}
static AvStr av_temp_dir(void) {
#ifdef _WIN32
  const char* names[] = { "TMP", "TEMP", "USERPROFILE" }; const char* found = "C:\\Windows\\Temp";
#else
  const char* names[] = { "TMPDIR" }; const char* found = "/tmp";
#endif
#ifdef _WIN32
  AvStr d = av_cs(found);
  for (size_t i = 0; i < sizeof names / sizeof names[0]; i++) { AvStr* v = av_win_env(av_cs(names[i])); if (v && v->len) { d = *v; break; } }
#else
  AvStr d = av_cs(found);
  for (size_t i = 0; i < sizeof names / sizeof names[0]; i++) { AvStr* v = av_process_env(av_cs(names[i])); if (v && v->len) { d = *v; break; } }
#endif
  while (d.len > 1 && av_is_sep(d.p[d.len - 1]) && !(d.len == 3 && av_has_drive(d))) d.len--;
  return av_copy(d.p, d.len);
}
static int av_lower_ascii(int c) { return (c >= 'A' && c <= 'Z') ? c + 32 : c; }
static int av_same_start(AvStr a, AvStr b, int64_t n) { for (int64_t i = 0; i < n; i++) if (av_lower_ascii(a.p[i]) != av_lower_ascii(b.p[i])) return 0; return 1; }
/* Whether `inner` is the folder `t` or a path inside it. */
static int av_path_holds(AvStr t, AvStr inner) {
  return inner.len >= t.len && av_same_start(inner, t, t.len) && (inner.len == t.len || inner.p[t.len] == '/');
}
/* Whether `remove_all` must not touch this path: nothing, a root folder, the folder for temporary files, or a
 * folder that the current working folder or the home folder is inside. */
static int av_remove_refused(AvStr path) {
  if (path.len == 0) return 1;
  AvStr t = av_path_absolute(path), tmp = av_path_absolute(av_temp_dir());
  if (t.p[t.len - 1] == '/' || (t.len == 2 && av_has_drive(t)) || av_path_holds(t, av_path_normalize(av_cwd()))) return 1;
#ifdef _WIN32
  AvStr* home = av_win_env(AV_S("USERPROFILE"));
#else
  AvStr* home = av_process_env(AV_S("HOME"));
#endif
  if (home && home->len && av_path_holds(t, av_path_absolute(*home))) return 1;
  return tmp.len == t.len && av_same_start(tmp, t, t.len);
}
/* `removeAll`: each folder is opened once without following a link, and what is in it is found and removed
 * through that open folder, never by its path again: whoever swaps a folder for a link meanwhile only gets
 * the link removed. */
#ifdef _WIN32
__declspec(dllimport) int __stdcall GetFileInformationByHandleEx(void*, int, void*, unsigned long);
__declspec(dllimport) int __stdcall SetFileInformationByHandle(void*, int, void*, unsigned long);
__declspec(dllimport) void* __stdcall GetModuleHandleA(const char*);
__declspec(dllimport) void* __stdcall GetProcAddress(void*, const char*);
typedef struct { unsigned short len, room; unsigned short* text; } AvNtText;
typedef struct { unsigned long size; void* dir; AvNtText* name; unsigned long attrs; void* sd; void* qos; } AvNtObject;
typedef struct { uintptr_t status, info; } AvNtStatus;
typedef long (__stdcall* AvNtOpenFile)(void**, unsigned long, AvNtObject*, AvNtStatus*, unsigned long, unsigned long);
typedef unsigned long (__stdcall* AvNtError)(long);
static unsigned long av_remove_open(void* h);
static unsigned long av_remove_in(void* dir) {
  /* ntdll.dll is in every program; the functions have no import library in every C compiler */
  void* nt = GetModuleHandleA("ntdll.dll");
  AvNtOpenFile open = (AvNtOpenFile)(void(*)(void))GetProcAddress(nt, "NtOpenFile");
  AvNtError error = (AvNtError)(void(*)(void))GetProcAddress(nt, "RtlNtStatusToDosError");
  if (!open || !error) return 50;
  AvArr* names = av_arr_lit(sizeof(AvStr), 0, NULL); /* (UTF-16 as the system has it, in the bytes of a string) */
  AvArr* dirs = av_arr_lit(1, 0, NULL);
  unsigned char* buf = av_alloc_raw(65536);
  /* 10 is FileIdBothDirectoryInfo: next at 0, attributes at 56, the name's length at 60, the name at 104. */
  while (GetFileInformationByHandleEx(dir, 10, buf, 65536)) {
    for (unsigned char* e = buf;;) {
      uint32_t next, attrs, n; memcpy(&next, e, 4); memcpy(&attrs, e + 56, 4); memcpy(&n, e + 60, 4);
      const unsigned short* t = (const unsigned short*)(e + 104);
      if (!(n == 2 && t[0] == '.') && !(n == 4 && t[0] == '.' && t[1] == '.')) {
        AvStr s = av_copy((const char*)t, (int64_t)n); unsigned char d = (attrs & 0x10) != 0;
        av_arr_push(names, &s); av_arr_push(dirs, &d);
      }
      if (!next) break;
      e += next;
    }
  }
  unsigned long why = GetLastError();
  if (why != 18 /* ERROR_NO_MORE_FILES */) return why;
  for (int64_t i = 0; i < names->len; i++) {
    AvStr s = ((AvStr*)names->data)[i];
    AvNtText name = { (unsigned short)s.len, (unsigned short)s.len, (unsigned short*)s.p };
    AvNtObject ob = { sizeof ob, dir, &name, 0, NULL, NULL };
    AvNtStatus st = { 0, 0 };
    void* h = NULL;
    /* DELETE | FILE_READ_ATTRIBUTES | SYNCHRONIZE, and FILE_LIST_DIRECTORY for a folder */
    long status = open(&h, dirs->data[i] ? 0x00110081u : 0x00110080u, &ob, &st, 7, 0x00204020u);
    if ((uint32_t)status == 0xC0000056u) continue; /* (STATUS_DELETE_PENDING: it is being removed) */
    if (status < 0) why = error(status);
    else { why = av_remove_open(h); CloseHandle(h); }
    /* 2, 3: gone already, somebody else removed it */
    if (why && why != 2 && why != 3) return why;
  }
  return 0;
}
/* Removes what the handle stands for, a folder with everything in it: 0, or the system's error. */
static unsigned long av_remove_open(void* h) {
  /* 9: FileAttributeTagInfo: the attributes, the reparse tag */
  uint32_t info[2] = { 0, 0 };
  if (!GetFileInformationByHandleEx(h, 9, info, sizeof info)) return GetLastError();
  if ((info[0] & 0x10) && !((info[0] & 0x400) && (info[1] & 0x20000000u))) {
    unsigned long why = av_remove_in(h);
    if (why) return why;
  }
  /* 21: FileDispositionInfoEx, DELETE | POSIX_SEMANTICS: the name is gone at once */
  unsigned long flags = 3;
  if (SetFileInformationByHandle(h, 21, &flags, sizeof flags)) return 0;
  unsigned long why = GetLastError();
  if (why != 1 && why != 50 && why != 87) return why;
  unsigned char yes = 1;
  return SetFileInformationByHandle(h, 4, &yes, 1) ? 0 : GetLastError();
}
static int av_remove_tree(AvStr p) {
  unsigned short* w = av_win_wide(p.p, p.len);
  /* OPEN_EXISTING, FILE_FLAG_BACKUP_SEMANTICS | FILE_FLAG_OPEN_REPARSE_POINT */
  void* h = CreateFileW(w, 0x00110081u, 7, NULL, 3, 0x02200000u, NULL);
  if (h == (void*)(intptr_t)-1 && GetLastError() == 5) h = CreateFileW(w, 0x00110080u, 7, NULL, 3, 0x02200000u, NULL);
  if (h == (void*)(intptr_t)-1) { av_win_errno(); return -1; }
  unsigned long why = av_remove_open(h);
  CloseHandle(h);
  if (!why) return 0;
  SetLastError(why);
  av_win_errno();
  return -1;
}
#else
static int av_remove_at(int dir, const char* name, int look);
static int av_remove_in(int fd) {
  int e = 0;
  DIR* d = fdopendir(fd);
  if (!d) { e = errno; close(fd); errno = e; return -1; }
  AvArr* names = av_arr_lit(sizeof(AvStr), 0, NULL); AvArr* looks = av_arr_lit(1, 0, NULL);
  struct dirent* t;
  while ((t = readdir(d))) {
    if (!strcmp(t->d_name, ".") || !strcmp(t->d_name, "..")) continue;
    unsigned char look = 1;
#ifdef DT_DIR
    look = t->d_type == DT_DIR || t->d_type == DT_UNKNOWN;
#endif
    AvStr s = av_copy(t->d_name, (int64_t)strlen(t->d_name));
    av_arr_push(names, &s); av_arr_push(looks, &look);
  }
  for (int64_t i = 0; i < names->len && !e; i++) {
    /* ENOENT: gone already, somebody else removed it */
    if (av_remove_at(fd, ((AvStr*)names->data)[i].p, looks->data[i]) != 0 && errno != ENOENT) e = errno;
  }
  closedir(d);
  errno = e;
  return e ? -1 : 0;
}
/* `look`: the entry may be a folder. */
static int av_remove_at(int dir, const char* name, int look) {
  if (look) {
    int fd = openat(dir, name, O_RDONLY | O_DIRECTORY | O_NOFOLLOW | O_CLOEXEC);
    if (fd >= 0) return av_remove_in(fd) != 0 ? -1 : unlinkat(dir, name, AT_REMOVEDIR);
    if (errno != ENOTDIR && errno != ELOOP) return -1; /* (else: a file, or a link) */
  }
  return unlinkat(dir, name, 0);
}
static int av_remove_tree(AvStr p) {
  /* `link/` would name what the link leads to */
  while (p.len > 1 && p.p[p.len - 1] == '/') p.len--;
  return av_remove_at(AT_FDCWD, av_cpath(p), 1);
}
#endif
/* fs.createFile: a new empty file; an error when anything is at the path already, a link too
 * (runtime/x86/fs.av). */
#ifdef _WIN32
__declspec(dllimport) int __stdcall ConvertStringSecurityDescriptorToSecurityDescriptorW(const unsigned short*, unsigned long, void**, unsigned long*);
__declspec(dllimport) void* __stdcall LocalFree(void*);
__declspec(dllimport) int __stdcall CreateDirectoryW(const unsigned short*, void*);
#endif
static void av_create_file(AvStr p, int64_t mode) {
  if (mode < 0 || mode > 0777) {
    char b[1024]; snprintf(b, sizeof b, "cannot create `%.*s`: %lld is not a mode for a new file (0 to 0o777)", (int)p.len, p.p, (long long)mode);
    av_panic(b);
  }
#ifdef _WIN32
  unsigned short* w = av_win_wide(p.p, p.len);
  AvSecurity sa = { sizeof sa, NULL, 0 };
  int own = (mode & 077) == 0;
  /* A file only its owner may use: the owner, the system and the administrators, nothing from the folder */
  if (own && !ConvertStringSecurityDescriptorToSecurityDescriptorW(av_win_wide_c("D:P(A;;FA;;;OW)(A;;FA;;;SY)(A;;FA;;;BA)"), 1, &sa.descriptor, NULL)) { av_win_errno(); av_fs_fail("cannot create", p); }
  /* GENERIC_WRITE, CREATE_NEW, FILE_ATTRIBUTE_NORMAL | FILE_FLAG_OPEN_REPARSE_POINT */
  void* h = CreateFileW(w, 0x40000000u, 7, own ? &sa : NULL, 1, 0x00200080u, NULL);
  if (h == (void*)(intptr_t)-1) av_win_errno();
  if (own) LocalFree(sa.descriptor);
  if (h == (void*)(intptr_t)-1) av_fs_fail("cannot create", p);
  CloseHandle(h);
#else
  int fd = open(av_cpath(p), O_WRONLY | O_CREAT | O_EXCL | O_NOFOLLOW | O_CLOEXEC, (mode_t)mode);
  if (fd < 0) av_fs_fail("cannot create", p);
  close(fd);
#endif
}
#ifndef __wasi__
/* fs.makeTempDir: a new folder with 128 random bits in its name, which only its owner may use. */
static AvStr av_make_temp_dir(AvStr name) {
  static const char hex[] = "0123456789abcdef";
  for (int64_t i = 0; i < name.len; i++) {
    if (av_is_sep(name.p[i]) || name.p[i] == ':' || name.p[i] == 0) {
      av_panic_str(av_cat(3, (AvStr[]){ AV_S("cannot make a temporary folder named `"), name, AV_S("`: the name must not contain `/`, `\\` or `:`") }));
    }
  }
  unsigned char r[16]; char t[33];
  av_os_random(r, sizeof r);
  for (int i = 0; i < 16; i++) { t[2 * i] = hex[r[i] >> 4]; t[2 * i + 1] = hex[r[i] & 15]; }
  t[32] = 0;
  AvStr p = av_cat(5, (AvStr[]){ av_temp_dir(), AV_S("/"), name, AV_S("-"), av_cs(t) });
#ifdef _WIN32
  AvSecurity sa = { sizeof sa, NULL, 0 };
  if (!ConvertStringSecurityDescriptorToSecurityDescriptorW(av_win_wide_c("D:P(A;OICI;FA;;;OW)(A;OICI;FA;;;SY)(A;OICI;FA;;;BA)"), 1, &sa.descriptor, NULL)) { av_win_errno(); av_fs_fail("cannot create folder", p); }
  int ok = CreateDirectoryW(av_win_wide(p.p, p.len), &sa);
  if (!ok) av_win_errno();
  LocalFree(sa.descriptor);
  if (!ok) av_fs_fail("cannot create folder", p);
#else
  if (mkdir(av_cpath(p), 0700) != 0) av_fs_fail("cannot create folder", p);
#endif
  return p;
}
#endif
static void av_remove_all(AvStr p, bool force) {
  if (p.len == 0) av_panic_str(AV_S("refusing to remove ``: the path is empty"));
  if (!force && av_remove_refused(p)) av_panic_str(av_cat(3, (AvStr[]){ AV_S("refusing to remove `"), p, AV_S("`: it is a root folder, the home folder, the folder for temporary files, the folder the program is running in, or a folder above one of these (`fs.removeAll(path, true)` removes it anyway)") }));
  if (av_remove_tree(p) != 0) av_fs_fail("cannot remove", p);
}

/* `process.writeBytes`: the bytes of an array as they are; a file or pipe of Windows gets no line ends added. */
static void av_write_bytes(AvArr* a) {
  if (!a->len) return;
#ifdef AEVIUM_FREESTANDING
  fwrite(a->data, 1, (size_t)a->len, stdout);
#else
  AV_OUT_LOCK();
  av_flush_held();
  fwrite(a->data, 1, (size_t)a->len, stdout);
  fflush(stdout);
  AV_OUT_UNLOCK();
#endif
}
static void av_write_err(AvStr s, int newline) {
  av_flush();
  fwrite(s.p, 1, (size_t)s.len, stderr);
  if (newline) fputc('\n', stderr);
  fflush(stderr);
}
static void av_set_env(AvStr name, AvStr value) {
  av_no_nul(name); av_no_nul(value);
  if (name.len == 0 || memchr(name.p, '=', (size_t)name.len)) {
    av_panic_str(av_cat(3, (AvStr[]){ AV_S("cannot set the environment variable `"), name, AV_S("`: the name must not be empty or contain `=`") }));
  }
#ifdef _WIN32
  /* As UTF-16: what Windows keeps, and what the programs this one starts get */
  _putenv_s(av_cpath(name), av_cpath(value));
  SetEnvironmentVariableW(av_win_wide(name.p, name.len), av_win_wide(value.p, value.len));
#else
  const char *n = av_cpath(name), *v = av_cpath(value);
  AV_LOCK(av_env_mutex); setenv(n, v, 1); AV_UNLOCK(av_env_mutex);
#endif
}
static void av_remove_env(AvStr name) {
  av_no_nul(name);
  if (name.len == 0 || memchr(name.p, '=', (size_t)name.len)) {
    av_panic_str(av_cat(3, (AvStr[]){ AV_S("cannot remove the environment variable `"), name, AV_S("`: the name must not be empty or contain `=`") }));
  }
#ifdef _WIN32
  _putenv_s(av_cpath(name), "");
  SetEnvironmentVariableW(av_win_wide(name.p, name.len), NULL);
#else
  const char* n = av_cpath(name);
  AV_LOCK(av_env_mutex); unsetenv(n); AV_UNLOCK(av_env_mutex);
#endif
}
/* An `env` entry of exec / spawn: `NAME=value` sets a variable for the program, `-NAME` removes an inherited
 * one. */
static int av_env_entry_ok(AvStr e) {
  if (e.len && e.p[0] == '-') return e.len > 1 && !memchr(e.p, '=', (size_t)e.len);
  const char* eq = e.len ? memchr(e.p, '=', (size_t)e.len) : NULL;
  return eq && eq != e.p;
}
static char** av_environment(void) {
#ifdef _WIN32
  return _environ;
#else
  return environ;
#endif
}
static AvArr* av_env_list(void) {
  AvArr* a = av_arr_lit(sizeof(AvStr), 0, NULL);
#ifdef _WIN32
  /* From Windows itself, as UTF-16: the C library's copy is in the system code page */
  unsigned short* all = GetEnvironmentStringsW();
  for (unsigned short* e = all; e && *e;) {
    int n = 0; while (e[n]) n++;
    if (e[0] != '=') { AvStr s = av_from_wide(e, n); av_arr_push(a, &s); }
    e += n + 1;
  }
  if (all) FreeEnvironmentStringsW(all);
#else
  AV_LOCK(av_env_mutex);
  for (char** e = av_environment(); e && *e; e++) {
    if ((*e)[0] == '=' || (*e)[0] == 0) continue;
    AvStr s = av_utf8_lossy(*e, (int64_t)strlen(*e)); av_arr_push(a, &s);
  }
  AV_UNLOCK(av_env_mutex);
#endif
  av_sort(a, av_cmp_str);
  return a;
}
static int64_t av_pid(void) { return (int64_t)av_getpid(); }
#if defined(_WIN32) || defined(__wasi__)
static int64_t av_uid(void) { return -1; } /* no user numbers there */
#else
static int64_t av_uid(void) { return (int64_t)getuid(); }
#endif
static bool av_is_terminal(int64_t stream) { return av_isatty(stream == 0 ? 0 : stream == 2 ? 2 : 1) != 0; }
static void av_change_dir(AvStr p) { if (av_chdir(av_cpath(p)) != 0) av_fs_fail("cannot change to folder", p); }

/* Running programs: started directly (no shell in between), so arguments arrive exactly as given. */
typedef struct { int started, not_found, code; long reason; AvStr out, err; } AvRun;
/* What is the same before every start of a program (`run`, `exec`, `spawn`), on every system: no text with a
 * U+0000, `env` entries written as they must be, and a folder that is there. */
static void av_check_start(AvStr cmd, AvArr* args, AvStr folder, AvArr* env) {
  av_no_nul(cmd);
  for (int64_t i = 0; i < args->len; i++) av_no_nul(((AvStr*)args->data)[i]);
  av_no_nul(folder);
  for (int64_t i = 0; env && i < env->len; i++) {
    AvStr e = ((AvStr*)env->data)[i];
    av_no_nul(e);
    if (!av_env_entry_ok(e)) av_panic_str(av_cat(5, (AvStr[]){ AV_S("cannot run `"), cmd, AV_S("`: the variable `"), e, AV_S("` is not written as `NAME=value`") }));
  }
  if (folder.len && !av_is_dir(folder)) av_panic_str(av_cat(5, (AvStr[]){ AV_S("cannot run `"), cmd, AV_S("`: the folder `"), folder, AV_S("` does not exist") }));
}
#ifndef __wasi__
/* A name for a temporary file that nobody can guess (128 random bits): the folder may be one that others
 * write to as well. The file is always made new (CREATE_NEW, O_EXCL). */
static char* av_temp_name(void) {
  static const char hex[] = "0123456789abcdef";
  unsigned char r[16]; char t[33];
  av_os_random(r, sizeof r);
  for (int i = 0; i < 16; i++) { t[2 * i] = hex[r[i] >> 4]; t[2 * i + 1] = hex[r[i] & 15]; }
  t[32] = 0;
  return av_cpath(av_cat(4, (AvStr[]){ av_temp_dir(), AV_S("/av-"), av_cs(t), AV_S(".tmp") }));
}
#endif
#ifdef _WIN32
/* One argument the way Windows programs take their command line apart again. */
static void av_quote_arg(AvBuf* b, AvStr a) {
  int plain = a.len > 0;
  for (int64_t i = 0; i < a.len; i++) if (a.p[i] == ' ' || a.p[i] == '\t' || a.p[i] == '"') plain = 0;
  if (plain) { av_buf_add(b, a); return; }
  av_buf_add(b, AV_S("\""));
  int64_t slashes = 0;
  for (int64_t i = 0; i < a.len; i++) {
    char c = a.p[i];
    if (c == '\\') { slashes++; continue; }
    /* Backslashes are only special in front of a quote: there each one is doubled */
    for (int64_t k = 0; k < (c == '"' ? slashes * 2 + 1 : slashes); k++) av_buf_add(b, AV_S("\\"));
    slashes = 0;
    av_buf_add(b, (AvStr){ &a.p[i], 1 });
  }
  for (int64_t k = 0; k < slashes * 2; k++) av_buf_add(b, AV_S("\\"));
  av_buf_add(b, AV_S("\""));
}
static void* av_temp_handle(void) {
  AvSecurity sa = { sizeof sa, NULL, 1 };
  void* h = (void*)(intptr_t)-1;
  /* Read + write, shared, always a new file, deleted by Windows when the last handle closes */
  for (int i = 0; i < 8 && h == (void*)(intptr_t)-1; i++) h = CreateFileW(av_win_wide_c(av_temp_name()), 0xC0000000u, 7, &sa, 1, 0x04000100u, NULL);
  return h;
}
static AvStr av_read_handle(void* h) {
  AvBuf b = { 0 }; char chunk[65536]; unsigned long n = 0;
  SetFilePointer(h, 0, NULL, 0);
  while (ReadFile(h, chunk, sizeof chunk, &n, NULL) && n > 0) av_buf_add(&b, (AvStr){ chunk, (int64_t)n });
  return av_utf8_lossy(b.p ? b.p : "", b.len);
}
/* The parent's variables plus `extra` (`NAME=value` entries, which win), as Windows wants them. */
/* Text as UTF-16 (what Windows uses) with a 0 after it, added to `b`. */
static void av_wide_add(AvBuf* b, unsigned int codepage, AvStr s) {
  int n = s.len ? MultiByteToWideChar(codepage, 0, s.p, (int)s.len, NULL, 0) : 0;
  unsigned short* w = av_alloc(((size_t)n + 1) * sizeof *w);
  if (n) MultiByteToWideChar(codepage, 0, s.p, (int)s.len, w, n);
  w[n] = 0;
  av_buf_add(b, (AvStr){ (const char*)w, ((int64_t)n + 1) * (int64_t)sizeof *w });
}
static unsigned short* av_wide(AvStr s) { av_no_nul(s); AvBuf b = { 0 }; av_wide_add(&b, 65001, s); return (unsigned short*)b.p; }
/* Do two names of environment variables match (Windows ignores the case of letters)? */
static int av_env_name_is(AvStr a, AvStr b) {
  if (a.len != b.len) return 0;
  for (int64_t i = 0; i < a.len; i++) {
    char x = a.p[i], y = b.p[i];
    if (x >= 'a' && x <= 'z') x = (char)(x - 32);
    if (y >= 'a' && y <= 'z') y = (char)(y - 32);
    if (x != y) return 0;
  }
  return 1;
}
static AvStr av_env_name_of(AvStr entry) {
  if (entry.len > 1 && entry.p[0] == '-') return (AvStr){ entry.p + 1, entry.len - 1 };
  for (int64_t i = 1; i < entry.len; i++) if (entry.p[i] == '=') return (AvStr){ entry.p, i };
  return entry;
}
/* The parent's variables, read as UTF-16 from Windows itself, and `extra`, as UTF-16 for CreateProcessW. */
static unsigned short* av_env_block(AvArr* extra) {
  AvBuf b = { 0 };
  unsigned short* all = GetEnvironmentStringsW();
  for (unsigned short* e = all; e && *e;) {
    int n = 0; while (e[n]) n++;
    AvStr name = av_env_name_of(av_from_wide(e, n));
    int replaced = 0;
    for (int64_t i = 0; i < extra->len; i++) if (av_env_name_is(av_env_name_of(((AvStr*)extra->data)[i]), name)) replaced = 1;
    if (!replaced) av_buf_add(&b, (AvStr){ (const char*)e, ((int64_t)n + 1) * 2 });
    e += n + 1;
  }
  if (all) FreeEnvironmentStringsW(all);
  for (int64_t i = 0; i < extra->len; i++) if (((AvStr*)extra->data)[i].p[0] != '-') av_wide_add(&b, 65001, ((AvStr*)extra->data)[i]);
  av_buf_add(&b, (AvStr){ "\0\0", 2 });
  return (unsigned short*)b.p;
}
/* Windows (as runtime/x86/process.av): CreateProcessW is always given the full path
 * of the program. */
__declspec(dllimport) unsigned long __stdcall GetFullPathNameW(const unsigned short*, unsigned long, unsigned short*, unsigned short**);
__declspec(dllimport) unsigned int __stdcall GetSystemDirectoryW(unsigned short*, unsigned int);
__declspec(dllimport) int __stdcall SetHandleInformation(void*, unsigned long, unsigned long);
__declspec(dllimport) int __stdcall DuplicateHandle(void*, void*, void*, void**, unsigned long, int, unsigned long);
__declspec(dllimport) void* __stdcall GetCurrentProcess(void);
__declspec(dllimport) int __stdcall InitializeProcThreadAttributeList(void*, unsigned long, unsigned long, size_t*);
__declspec(dllimport) int __stdcall UpdateProcThreadAttribute(void*, unsigned long, uintptr_t, void*, size_t, void*, size_t*);
__declspec(dllimport) void __stdcall DeleteProcThreadAttributeList(void*);
typedef struct { AvStartupInfo si; void* attrs; } AvStartupInfoEx;
typedef struct { AvStr program, line; } AvCommand; /* the full path of the program ("": there is none), the command line */
static int av_win_sep(char c) { return c == '/' || c == '\\'; }
/* The full path of the file `path` or of `path` with one of the endings, as Windows reads it: dots and spaces
 * at its end are gone, so `x.bat .` is seen to be `x.bat`. */
static AvStr av_win_program_at(AvStr path) {
  static const char* endings[] = { "", ".com", ".exe", ".bat", ".cmd", "" };
  int dotted = 0;
  for (int64_t i = path.len; i > 0 && !dotted && !av_win_sep(path.p[i - 1]); i--) dotted = path.p[i - 1] == '.';
  /* An ending in the name: the name itself first, else last */
  for (int k = dotted ? 0 : 1; k < (dotted ? 5 : 6); k++) {
    unsigned short* w = av_wide(av_concat(path, av_cs(endings[k])));
    unsigned long a = GetFileAttributesW(w);
    if (a == 0xFFFFFFFFu || (a & 0x10)) continue;
    unsigned long room = GetFullPathNameW(w, 0, NULL, NULL);
    unsigned short* full = av_alloc(((size_t)room + 1) * sizeof *full);
    unsigned long n = GetFullPathNameW(w, room + 1, full, NULL);
    if (n && n <= room) return av_from_wide(full, (int)n);
  }
  return AV_S("");
}
/* The full path of the program `cmd`: a name with a folder in it as given, a bare name in the folders of
 * `PATH` that say where they start only. */
static AvStr av_win_program(AvStr cmd) {
  for (int64_t i = 0; i < cmd.len; i++) if (av_win_sep(cmd.p[i]) || cmd.p[i] == ':') return av_win_program_at(cmd);
  AvStr* path = av_win_env(AV_S("PATH"));
  if (!path) return AV_S("");
  AvArr* dirs = av_split(*path, AV_S(";"));
  for (int64_t i = 0; i < dirs->len; i++) {
    /* A folder with a `;` in its name is written in quotes: the quotes go, such a folder is not found */
    AvStr d = av_replace(((AvStr*)dirs->data)[i], AV_S("\""), AV_S(""));
    if (d.len < 3 || !((d.p[1] == ':' && av_win_sep(d.p[2])) || (av_win_sep(d.p[0]) && av_win_sep(d.p[1])))) continue;
    AvStr found = av_win_program_at(av_cat(3, (AvStr[]){ d, AV_S("\\"), cmd }));
    if (found.len) return found;
  }
  return AV_S("");
}
/* Whether cmd.exe takes the ASCII character as it stands, outside quotes. */
static int av_batch_plain(unsigned char c) {
  return (c >= '0' && c <= ':') || (c >= '?' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c && strchr("#$*+-./\\_", c) != NULL);
}
/* The command line for cmd.exe that runs the batch file `program` with the arguments, each in quotes where
 * cmd.exe could read something in it. */
static AvStr av_batch_line(AvStr cmd, AvStr program, AvArr* args) {
  const char* why = NULL;
  for (int64_t i = 0; i < program.len; i++) if (strchr("\"%^", program.p[i])) why = "the path of a batch file cannot contain `%` or `^`";
  for (int64_t k = 0; k < args->len; k++) {
    AvStr a = ((AvStr*)args->data)[k];
    if (a.len && (memchr(a.p, 10, (size_t)a.len) || memchr(a.p, 13, (size_t)a.len))) why = "an argument for a batch file cannot contain a line break";
  }
  if (why) av_panic_str(av_cat(4, (AvStr[]){ AV_S("cannot run `"), cmd, AV_S("`: "), av_cs(why) }));
  AvBuf b = { 0 };
  /* /e:ON: `%%cd:~,%` needs the extensions; /v:OFF: `!` means nothing; /d: no AutoRun commands */
  av_buf_add(&b, AV_S("cmd.exe /e:ON /v:OFF /d /c \"\""));
  av_buf_add(&b, program);
  av_buf_add(&b, AV_S("\""));
  for (int64_t k = 0; k < args->len; k++) {
    AvStr a = ((AvStr*)args->data)[k];
    const unsigned char* p = (const unsigned char*)a.p;
    int quote = a.len == 0 || p[a.len - 1] == '\\';
    /* U+0080 to U+009F, C2 80 to C2 9F, are quoted too */
    for (int64_t i = 0; i < a.len; i++) if (p[i] < 128 ? !av_batch_plain(p[i]) : p[i] == 0xC2 && i + 1 < a.len && p[i + 1] < 0xA0) quote = 1;
    av_buf_add(&b, quote ? AV_S(" \"") : AV_S(" "));
    int64_t slashes = 0;
    for (int64_t i = 0; i < a.len; i++) {
      if (p[i] == '\\') slashes++;
      else {
        if (p[i] == '"') { for (; slashes; slashes--) av_buf_add(&b, AV_S("\\")); av_buf_add(&b, AV_S("\"")); }
        else if (p[i] == '%') av_buf_add(&b, AV_S("%%cd:~,"));
        slashes = 0;
      }
      av_buf_add(&b, (AvStr){ a.p + i, 1 });
    }
    if (quote) { for (; slashes; slashes--) av_buf_add(&b, AV_S("\\")); av_buf_add(&b, AV_S("\"")); }
  }
  av_buf_add(&b, AV_S("\""));
  return av_buf_str(&b);
}
static int av_is_batch(AvStr p) {
  char t[4];
  if (p.len < 4) return 0;
  for (int i = 0; i < 4; i++) t[i] = (char)av_lower_ascii(p.p[p.len - 4 + i]);
  return !memcmp(t, ".bat", 4) || !memcmp(t, ".cmd", 4);
}
static AvCommand av_win_command(AvStr cmd, AvArr* args) {
  AvCommand c = { av_win_program(cmd), AV_S("") };
  if (!c.program.len) return c;
  if (av_is_batch(c.program)) {
    c.line = av_batch_line(cmd, c.program, args);
    unsigned short* w = av_alloc(512 * sizeof *w);
    unsigned int n = GetSystemDirectoryW(w, 512);
    c.program = av_concat(av_from_wide(w, n < 512 ? (int)n : 0), AV_S("\\cmd.exe"));
    return c;
  }
  AvBuf b = { 0 };
  int spaced = 0;
  for (int64_t i = 0; i < cmd.len; i++) if (cmd.p[i] == ' ' || cmd.p[i] == '\t') spaced = 1;
  if (spaced) av_buf_add(&b, AV_S("\""));
  av_buf_add(&b, cmd);
  if (spaced) av_buf_add(&b, AV_S("\""));
  for (int64_t i = 0; i < args->len; i++) { av_buf_add(&b, AV_S(" ")); av_quote_arg(&b, ((AvStr*)args->data)[i]); }
  c.line = av_buf_str(&b);
  return c;
}
/* Starts the program, its standard streams the three handles `hs` (made to be inherited; NULL: none). */
static unsigned long av_win_start(AvCommand c, void** hs, AvStr folder, AvArr* env, unsigned long extra, AvProcessInfo* pi) {
  AvStartupInfoEx sx; memset(&sx, 0, sizeof sx);
  sx.si.cb = sizeof sx; sx.si.flags = 0x100 /* use these three handles */; sx.si.in = hs[0]; sx.si.out = hs[1]; sx.si.err = hs[2];
  void* list[3]; int n = 0;
  for (int k = 0; k < 3; k++) if (hs[k]) list[n++] = hs[k];
  int with_env = env && env->len;
  unsigned short *program = av_wide(c.program), *line = av_wide(c.line), *dir = folder.len ? av_wide(folder) : NULL, *block = with_env ? av_env_block(env) : NULL;
  size_t size = 0;
  InitializeProcThreadAttributeList(NULL, 1, 0, &size);
  sx.attrs = av_alloc(size);
  if (!InitializeProcThreadAttributeList(sx.attrs, 1, 0, &size)) return GetLastError();
  unsigned long why = 0;
  /* 0x400: the environment is UTF-16; 0x80000 EXTENDED_STARTUPINFO_PRESENT */
  if ((n && !UpdateProcThreadAttribute(sx.attrs, 0, 0x20002, list, (size_t)n * sizeof *list, NULL, NULL))
      || !CreateProcessW(program, line, NULL, NULL, n > 0, extra | 0x80000u | (with_env ? 0x400u : 0), block, dir, &sx.si, pi)) why = GetLastError();
  DeleteProcThreadAttributeList(sx.attrs);
  return why;
}
/* `NUL` for a child (INVALID_HANDLE_VALUE when it cannot be had). */
static void* av_win_nul(void) {
  AvSecurity sa = { sizeof sa, NULL, 1 };
  return CreateFileW(av_win_wide_c("NUL"), 0xC0000000u, 3, &sa, 3, 0, NULL);
}
/* A copy of this program's standard stream `k` that a child can be given, or `NUL` when there is none. */
static void* av_win_std_copy(int k) {
  void* std = GetStdHandle((unsigned long)(-10 - k)); void* self = GetCurrentProcess(); void* h = NULL;
  if (!std || std == (void*)(intptr_t)-1 || !DuplicateHandle(self, std, self, &h, 0, 1, 2)) return av_win_nul();
  return h;
}
/* `input` NULL: the program reads from this program's own standard input. */
static AvRun av_spawn(AvStr cmd, AvArr* args, const AvStr* input, AvStr folder, AvArr* env) {
  AvRun r = { 0 }; r.out = AV_S(""); r.err = AV_S("");
  av_check_start(cmd, args, folder, env);
  av_flush();
  AvCommand c = av_win_command(cmd, args);
  if (!c.program.len) { r.reason = 2; r.not_found = 1; return r; }
  void* none = (void*)(intptr_t)-1;
  void* hs[3] = { input ? av_temp_handle() : av_win_std_copy(0), av_temp_handle(), av_temp_handle() };
  if (hs[0] == none || hs[1] == none || hs[2] == none) {
    r.reason = (long)GetLastError();
  } else {
    if (input) {
      for (int64_t done = 0; done < input->len;) {
        unsigned long n = 0, want = (unsigned long)(input->len - done > (1 << 20) ? (1 << 20) : input->len - done);
        if (!WriteFile(hs[0], input->p + done, want, &n, NULL) || n == 0) break;
        done += n;
      }
      SetFilePointer(hs[0], 0, NULL, 0);
    }
    AvProcessInfo pi;
    r.reason = (long)av_win_start(c, hs, folder, env, 0, &pi);
    if (r.reason == 0) {
      unsigned long code = 0;
      WaitForSingleObject(pi.process, 0xFFFFFFFFu);
      GetExitCodeProcess(pi.process, &code);
      CloseHandle(pi.process); CloseHandle(pi.thread);
      r.started = 1; r.code = (int)code;
      r.out = av_read_handle(hs[1]); r.err = av_read_handle(hs[2]);
    } else r.not_found = r.reason == 2 || r.reason == 3;
  }
  for (int k = 0; k < 3; k++) if (hs[k] != none) CloseHandle(hs[k]);
  return r;
}
#elif defined(__wasi__)
/* A stand-alone WebAssembly program runs in a sandbox with no other programs to start: a clear error instead
 * of a quiet failure. */
static AvRun av_spawn(AvStr cmd, AvArr* args, const AvStr* input, AvStr folder, AvArr* env) {
  (void)args; (void)input; (void)folder; (void)env;
  av_panic_str(av_cat(3, (AvStr[]){ AV_S("cannot run `"), cmd, AV_S("`: a stand-alone WebAssembly (WASI) program cannot start other programs") }));
  AvRun r = { 0 }; return r;
}
#else
#ifdef __linux__
extern int pipe2(int[2], int); /* (behind _GNU_SOURCE in the C library) */
#endif
/* A pipe whose ends no started program gets. */
static int av_pipe(int p[2]) {
#ifdef __linux__
  return pipe2(p, O_CLOEXEC);
#else
  if (pipe(p) != 0) return -1;
  fcntl(p[0], F_SETFD, FD_CLOEXEC); fcntl(p[1], F_SETFD, FD_CLOEXEC);
  return 0;
#endif
}
/* A new temporary file, already unlinked: it goes when it is closed. */
static int av_temp_fd(void) {
  int fd = -1;
  for (int i = 0; i < 8 && fd < 0; i++) {
    const char* name = av_temp_name();
    fd = open(name, O_RDWR | O_CREAT | O_EXCL | O_NOFOLLOW | O_CLOEXEC, 0600);
    if (fd >= 0) unlink(name);
  }
  return fd;
}
static AvStr av_read_fd(int fd) {
  AvBuf b = { 0 }; char chunk[65536]; ssize_t n;
  lseek(fd, 0, SEEK_SET);
  while ((n = read(fd, chunk, sizeof chunk)) > 0 || (n < 0 && errno == EINTR)) if (n > 0) av_buf_add(&b, (AvStr){ chunk, (int64_t)n });
  return av_utf8_lossy(b.p ? b.p : "", b.len);
}
/* What a new process needs, all of it made before the process: after `fork` a program with tasks may only use
 * what is safe in a signal handler, and the table of variables may be in the middle of a change by another
 * task. */
typedef struct { char** argv; char** envp; char** paths; char* dir; } AvStart;
static AvStart av_start(AvStr cmd, AvArr* args, AvStr folder, AvArr* env) {
  AvStart s;
  s.argv = av_alloc((size_t)(args->len + 2) * sizeof(char*));
  s.argv[0] = av_cpath(cmd);
  for (int64_t i = 0; i < args->len; i++) s.argv[i + 1] = av_cpath(((AvStr*)args->data)[i]);
  s.argv[args->len + 1] = NULL;
  s.dir = folder.len ? av_cpath(folder) : NULL;
  /* This program's variables without the names `env` sets or removes, then what `env` sets */
  int64_t nenv = env ? env->len : 0, n = 0, k = 0;
  AvStr* extra = env ? (AvStr*)env->data : NULL;
  AV_LOCK(av_env_mutex);
  char** all = av_environment();
  while (all && all[n]) n++;
  s.envp = av_alloc((size_t)(n + nenv + 1) * sizeof(char*));
  for (int64_t i = 0; i < n; i++) {
    int replaced = 0;
    for (int64_t j = 0; j < nenv && !replaced; j++) {
      const char* name = extra[j].p; int64_t len = 0;
      if (name[0] == '-') { name++; len = extra[j].len - 1; } else while (name[len] != '=') len++;
      replaced = !strncmp(all[i], name, (size_t)len) && all[i][len] == '=';
    }
    if (!replaced) s.envp[k++] = av_cpath_any(av_cs(all[i]));
  }
  AV_UNLOCK(av_env_mutex);
  for (int64_t j = 0; j < nenv; j++) if (extra[j].p[0] != '-') s.envp[k++] = av_cpath(extra[j]);
  s.envp[k] = NULL;
  /* Where to look for the program: as given when it has a `/`, else in the folders of `PATH`. */
  if (memchr(cmd.p, '/', (size_t)cmd.len)) {
    s.paths = av_alloc(2 * sizeof(char*)); s.paths[0] = s.argv[0]; s.paths[1] = NULL;
    return s;
  }
  AvStr* path = av_process_env(AV_S("PATH"));
  AvArr* dirs = av_split(path ? *path : AV_S("/bin:/usr/bin"), AV_S(":"));
  s.paths = av_alloc((size_t)(dirs->len + 1) * sizeof(char*)); k = 0;
  for (int64_t i = 0; i < dirs->len; i++) {
    AvStr d = ((AvStr*)dirs->data)[i];
    if (d.len && d.p[0] == '/' && cmd.len) s.paths[k++] = av_cpath(av_cat(3, (AvStr[]){ d, AV_S("/"), cmd }));
  }
  s.paths[k] = NULL;
  return s;
}
/* In the new process: its streams (-1: it keeps this program's), its folder, then the program (the first of
 * `paths` that can be started). */
static void av_start_child(const AvStart* s, const int* fds, int report) {
  int e = 0;
  for (int k = 0; k < 3 && !e; k++) if (fds[k] >= 0 && dup2(fds[k], k) < 0) e = errno;
  if (!e && s->dir && chdir(s->dir) != 0) e = errno;
  if (!e) {
    /* As `execvp`: a folder that is not there, or where it cannot be, is passed over */
    int denied = 0;
    e = ENOENT;
    for (char** p = s->paths; *p; p++) {
      execve(*p, s->argv, s->envp);
      e = errno;
      if (e == EACCES) denied = 1;
      else if (e != ENOENT && e != ENOTDIR && e != ESTALE && e != ENODEV && e != ETIMEDOUT) { denied = 0; break; }
    }
    if (denied) e = EACCES;
  }
  if (write(report, &e, sizeof e) < 0) { /* nothing more can be done */ }
  _exit(127);
}
/* Starts the program: 0 and its number, or the error number. */
static int av_start_run(const AvStart* s, int* fds, pid_t* pid) {
  int report[2], e = 0;
  if (av_pipe(report) != 0) return errno;
  *pid = fork();
  if (*pid == 0) av_start_child(s, fds, report[1]);
  if (*pid < 0) e = errno;
  close(report[1]);
  if (*pid > 0) {
    /* Nothing comes, and the pipe closes, when the program started */
    int got = 0; ssize_t n;
    do n = read(report[0], &got, sizeof got); while (n < 0 && errno == EINTR);
    if (n == (ssize_t)sizeof got) { e = got; while (waitpid(*pid, NULL, 0) < 0 && errno == EINTR) { } }
  }
  close(report[0]);
  return e;
}
/* `input` NULL: the program reads from this program's own standard input. */
static AvRun av_spawn(AvStr cmd, AvArr* args, const AvStr* input, AvStr folder, AvArr* env) {
  AvRun r = { 0 }; r.out = AV_S(""); r.err = AV_S("");
  av_check_start(cmd, args, folder, env);
  av_flush();
  AvStart s = av_start(cmd, args, folder, env);
  int fds[3] = { input ? av_temp_fd() : -1, av_temp_fd(), av_temp_fd() };
  if (fds[1] < 0 || fds[2] < 0 || (input && fds[0] < 0)) {
    r.reason = errno;
  } else {
    if (input) {
      for (int64_t done = 0; done < input->len;) {
        ssize_t n = write(fds[0], input->p + done, (size_t)(input->len - done));
        if (n < 0 && errno == EINTR) continue;
        if (n <= 0) break;
        done += n;
      }
      lseek(fds[0], 0, SEEK_SET);
    }
    pid_t pid = 0; int status = 0;
    r.reason = av_start_run(&s, fds, &pid);
    if (r.reason) r.not_found = r.reason == ENOENT;
    else {
      while (waitpid(pid, &status, 0) < 0 && errno == EINTR) { }
      r.started = 1; r.code = WIFEXITED(status) ? WEXITSTATUS(status) : -1; r.out = av_read_fd(fds[1]); r.err = av_read_fd(fds[2]);
    }
  }
  for (int k = 0; k < 3; k++) if (fds[k] >= 0) close(fds[k]);
  return r;
}
#endif
static void av_start_failed(AvStr cmd, AvRun* r) {
  if (r->not_found) av_panic_str(av_cat(3, (AvStr[]){ AV_S("cannot run `"), cmd, AV_S("`: program not found") }));
  char b[96]; snprintf(b, sizeof b, "`: the system could not start it (error %ld)", r->reason);
  av_panic_str(av_cat(3, (AvStr[]){ AV_S("cannot run `"), cmd, av_cs(b) }));
}
/* "`cmd` failed with exit code N: what it wrote to standard error". */
static AvStr av_exit_message(AvStr cmd, AvRun* r) {
  char b[64]; snprintf(b, sizeof b, "` failed with exit code %d", r->code);
  AvStr err = av_trim(r->err);
  return av_cat(5, (AvStr[]){ AV_S("`"), cmd, av_cs(b), err.len ? AV_S(": ") : AV_S(""), err });
}
static AvStr av_process_run(AvStr cmd, AvArr* args) {
  AvRun r = av_spawn(cmd, args, NULL, AV_S(""), NULL);
  if (!r.started) av_start_failed(cmd, &r);
  if (r.code != 0) av_panic_str(av_exit_message(cmd, &r));
  return r.out;
}
static AV_TLS AvStr av_exec_out = { "", 0 }, av_exec_err = { "", 0 };
static int64_t av_exec(AvStr cmd, AvArr* args, AvStr input, AvStr folder, AvArr* env) {
  AvRun r = av_spawn(cmd, args, &input, folder, env);
  if (!r.started) av_start_failed(cmd, &r);
  av_exec_out = r.out; av_exec_err = r.err;
  return r.code;
}
static AvStr av_last_output(void) { return av_exec_out; }
static AvStr av_last_error(void) { return av_exec_err; }

typedef struct { char* p; int64_t len, cap; int ended; } AvChildBuf;
typedef struct {
#ifdef _WIN32
  void* process; void* in; void* out[2];
#else
  int pid; int in; int out[2]; int ended; int status;
#endif
  int use; /* (the parts in use, under the lock) */
  int piped[2]; AvChildBuf buf[2];
} AvChild;
#define AV_KID_IN 1
#define AV_KID_OUT(k) (2 << (k)) /* (output stream k, 0 or 1) */
#define AV_KID_END 8
static AvChild** av_children = NULL;
static int64_t av_children_n = 0;
static void av_child_buf_add(AvChildBuf* b, const char* p, int64_t n) {
  if (b->len + n > b->cap) { int64_t c = b->cap ? b->cap * 2 : 4096; while (c < b->len + n) c *= 2; b->p = realloc(b->p, av_room(c, 1)); if (!b->p) av_gc_oom(); b->cap = c; }
  memcpy(b->p + b->len, p, (size_t)n); b->len += n;
}
static void av_child_buf_take(AvChildBuf* b, int64_t n) { memmove(b->p, b->p + n, (size_t)(b->len - n)); b->len -= n; }
/* The child `h` with its part `part` taken for this call: when another task is using that part, once it is
 * done, or NULL when that is not before `deadline`. */
static AvChild* av_child_take(const char* op, int64_t h, int part, double deadline) {
  for (;;) {
    AV_LOCK(av_kid_mutex);
    AvChild* c = h >= 1 && h <= av_children_n ? av_children[h - 1] : NULL;
    int mine = c && !(c->use & part);
    if (mine) c->use |= part;
    AV_UNLOCK(av_kid_mutex);
    if (!c) { char m[160]; snprintf(m, sizeof m, "process.%s: `%lld` is not a running child of this program", op, (long long)h); av_panic(m); }
    if (mine) return c;
    if (deadline >= 0 && av_clock() >= deadline) return NULL;
#ifdef _WIN32
    Sleep(1);
#else
    struct timespec ts = { 0, 1000000L };
    nanosleep(&ts, NULL);
#endif
  }
}
static void av_child_give(AvChild* c, int part) { AV_LOCK(av_kid_mutex); c->use &= ~part; AV_UNLOCK(av_kid_mutex); }
static void av_child_fail(AvChild* c, int part, const char* message) { av_child_give(c, part); av_panic(message); }
static int64_t av_child_add(AvChild* c) {
  AV_LOCK(av_kid_mutex);
  av_children = realloc(av_children, (size_t)(av_children_n + 1) * sizeof *av_children);
  if (!av_children) av_gc_oom();
  av_children[av_children_n++] = c;
  int64_t h = av_children_n;
  AV_UNLOCK(av_kid_mutex);
  return h;
}
static int av_child_mode(AvStr m) {
  if (m.len == 4 && !memcmp(m.p, "pipe", 4)) return 0;
  if (m.len == 7 && !memcmp(m.p, "inherit", 7)) return 1;
  if (m.len == 4 && !memcmp(m.p, "null", 4)) return 2;
  av_panic_str(av_cat(3, (AvStr[]){ AV_S("process.spawn: `"), m, AV_S("` is not a stream mode: use \"pipe\", \"inherit\" or \"null\"") }));
  return 0;
}
static int av_child_stream(const char* op, int64_t n) {
  if (n != 1 && n != 2) { char m[160]; snprintf(m, sizeof m, "process.%s: the stream must be 1 (output) or 2 (errors), not `%lld`", op, (long long)n); av_panic(m); }
  return (int)n - 1;
}
#ifdef __wasi__
static void av_child_none(void) { av_panic("cannot run programs: a stand-alone WebAssembly (WASI) program cannot start other programs"); }
static int64_t av_child_spawn(AvStr cmd, AvArr* args, AvStr in, AvStr out, AvStr err, AvStr folder, AvArr* env) { (void)args; (void)in; (void)out; (void)err; (void)folder; (void)env; av_panic_str(av_cat(3, (AvStr[]){ AV_S("cannot run `"), cmd, AV_S("`: a stand-alone WebAssembly (WASI) program cannot start other programs") })); return 0; }
static int64_t av_child_read(AvChild* c, int k, char* to, int64_t max) { (void)c; (void)k; (void)to; (void)max; return 0; }
static int av_child_write_raw(AvChild* c, AvStr s) { (void)c; (void)s; return 1; }
static void av_child_close_in(AvChild* c) { (void)c; }
static void av_child_shut(AvChild* c) { (void)c; }
static int64_t av_child_end(AvChild* c) { (void)c; return 0; }
static int av_child_ready(AvChild* c, int k, double deadline) { (void)c; (void)k; (void)deadline; return 1; }
static int av_child_done(AvChild* c, double deadline) { (void)c; (void)deadline; return 1; }
static void av_child_stop(AvChild* c) { (void)c; }
static AvStr av_exe_path(void) { av_child_none(); return AV_S(""); }
#else
#ifdef _WIN32
__declspec(dllimport) int __stdcall CreatePipe(void**, void**, AvSecurity*, unsigned long);
__declspec(dllimport) int __stdcall SetNamedPipeHandleState(void*, unsigned long*, unsigned long*, unsigned long*);
__declspec(dllimport) int __stdcall TerminateProcess(void*, unsigned int);
__declspec(dllimport) int __stdcall PeekNamedPipe(void*, void*, unsigned long, unsigned long*, unsigned long*, unsigned long*);
__declspec(dllimport) unsigned long __stdcall GetModuleFileNameW(void*, unsigned short*, unsigned long);
__declspec(dllimport) int __stdcall SetFileTime(void*, const void*, const void*, const void*);
static int64_t av_child_spawn(AvStr cmd, AvArr* args, AvStr in, AvStr out, AvStr err, AvStr folder, AvArr* env) {
  int mode[3] = { av_child_mode(in), av_child_mode(out), av_child_mode(err) };
  av_check_start(cmd, args, folder, env);
  av_flush();
  AvRun r = { 0 };
  AvCommand what = av_win_command(cmd, args);
  if (!what.program.len) { r.reason = 2; r.not_found = 1; av_start_failed(cmd, &r); }
  /* The child's ends are handed on, nothing else of this program (`av_win_start`). */
  AvSecurity sa = { sizeof sa, NULL, 1 };
  void* mine[3] = { NULL, NULL, NULL }; void* theirs[3] = { NULL, NULL, NULL };
  int inherits = 0;
  for (int k = 0; k < 3; k++) {
    if (mode[k] == 0) {
      void *rd = NULL, *wr = NULL;
      if (CreatePipe(&rd, &wr, &sa, 0)) {
        mine[k] = k == 0 ? wr : rd; theirs[k] = k == 0 ? rd : wr;
        SetHandleInformation(mine[k], 1, 0);
      }
      continue;
    }
    if (mode[k] == 1) inherits = 1;
    theirs[k] = mode[k] == 1 ? av_win_std_copy(k) : av_win_nul();
    if (theirs[k] == (void*)(intptr_t)-1) theirs[k] = NULL;
  }
  AvProcessInfo pi;
  /* 0x08000000 CREATE_NO_WINDOW: a child that uses none of this program's streams gets a console of its own
   * that shows no window */
  unsigned long why = av_win_start(what, theirs, folder, env, inherits ? 0 : 0x08000000u, &pi);
  for (int k = 0; k < 3; k++) if (theirs[k]) CloseHandle(theirs[k]);
  if (why) {
    for (int k = 0; k < 3; k++) if (mine[k]) CloseHandle(mine[k]);
    r.reason = (long)why; r.not_found = why == 2 || why == 3;
    av_start_failed(cmd, &r);
  }
  CloseHandle(pi.thread);
  AvChild* c = calloc(1, sizeof *c);
  if (!c) av_gc_oom();
  c->process = pi.process; c->in = mine[0]; c->out[0] = mine[1]; c->out[1] = mine[2];
  c->piped[0] = mode[1] == 0; c->piped[1] = mode[2] == 0;
  return av_child_add(c);
}
/* Up to `max` bytes of stream k (waits for some); 0 at the end. */
static int64_t av_child_read(AvChild* c, int k, char* to, int64_t max) {
  unsigned long n = 0;
  if (!c->out[k] || !ReadFile(c->out[k], to, (unsigned long)(max > (1 << 20) ? (1 << 20) : max), &n, NULL)) return 0;
  return (int64_t)n;
}
/* 0: the child has ended. */
static int av_child_write_raw(AvChild* c, AvStr s) {
  for (int64_t done = 0; done < s.len;) {
    unsigned long n = 0, want = (unsigned long)(s.len - done > (1 << 20) ? (1 << 20) : s.len - done);
    if (!WriteFile(c->in, s.p + done, want, &n, NULL) || n == 0) return 0;
    done += n;
  }
  return 1;
}
static void av_child_close_in(AvChild* c) { if (c->in) { CloseHandle(c->in); c->in = NULL; } }
/* Waits for the child to end, dropping what it still writes; its exit code. */
static int64_t av_child_end(AvChild* c) {
  char chunk[65536];
  av_child_close_in(c);
  for (;;) {
    int busy = 0;
    for (int k = 0; k < 2; k++) {
      unsigned long avail = 0, n = 0;
      if (!c->out[k]) continue;
      if (!PeekNamedPipe(c->out[k], NULL, 0, NULL, &avail, NULL)) { CloseHandle(c->out[k]); c->out[k] = NULL; continue; }
      if (avail) { ReadFile(c->out[k], chunk, avail > sizeof chunk ? (unsigned long)sizeof chunk : avail, &n, NULL); busy = 1; }
    }
    if (WaitForSingleObject(c->process, busy ? 0 : (c->out[0] || c->out[1] ? 5 : 0xFFFFFFFFu)) == 0) break;
  }
  unsigned long code = 0;
  GetExitCodeProcess(c->process, &code);
  return (int64_t)(int)code;
}
/* Closes the handles, once no other task can find the child. */
static void av_child_shut(AvChild* c) {
  CloseHandle(c->process);
  for (int k = 0; k < 2; k++) if (c->out[k]) CloseHandle(c->out[k]);
}
/* Whether stream k can be read without waiting (data, or its end), waiting at most until `deadline` (av_clock
 * milliseconds). */
static int av_child_ready(AvChild* c, int k, double deadline) {
  for (;;) {
    unsigned long avail = 0;
    if (!c->out[k] || !PeekNamedPipe(c->out[k], NULL, 0, NULL, &avail, NULL) || avail) return 1;
    if (av_clock() >= deadline) return 0;
    Sleep(1);
  }
}
/* Whether the child has ended, waiting at most until `deadline`. */
static int av_child_done(AvChild* c, double deadline) {
  double left = deadline - av_clock();
  return WaitForSingleObject(c->process, left <= 0 ? 0 : (unsigned long)left + 1) == 0;
}
static void av_child_stop(AvChild* c) { TerminateProcess(c->process, 1); }
static AvStr av_exe_path(void) {
  unsigned short* w = av_alloc(32768 * sizeof *w);
  unsigned long n = GetModuleFileNameW(NULL, w, 32768);
  return av_from_wide(w, (int)n);
}
#else
#include <poll.h>
#include <signal.h>
#ifdef __APPLE__
extern int _NSGetExecutablePath(char*, uint32_t*);
#endif
static int64_t av_child_spawn(AvStr cmd, AvArr* args, AvStr in, AvStr out, AvStr err, AvStr folder, AvArr* env) {
  int mode[3] = { av_child_mode(in), av_child_mode(out), av_child_mode(err) };
  av_check_start(cmd, args, folder, env);
  av_flush();
  /* Writing to a child that has ended is an error, not the end of this program */
  signal(SIGPIPE, SIG_IGN);
  AvStart s = av_start(cmd, args, folder, env);
  /* This program's end, the child's end of each stream (-1: the child keeps this program's own) */
  int mine[3] = { -1, -1, -1 }, theirs[3] = { -1, -1, -1 }, e = 0;
  for (int k = 0; k < 3 && !e; k++) {
    if (mode[k] == 0) {
      int p[2];
      if (av_pipe(p) != 0) { e = errno; break; }
      mine[k] = k == 0 ? p[1] : p[0]; theirs[k] = k == 0 ? p[0] : p[1];
    } else if (mode[k] == 2) {
      theirs[k] = open("/dev/null", O_RDWR | O_CLOEXEC);
      if (theirs[k] < 0) e = errno;
    }
  }
  pid_t pid = 0;
  if (!e) e = av_start_run(&s, theirs, &pid);
  for (int k = 0; k < 3; k++) if (theirs[k] >= 0) close(theirs[k]);
  if (e) {
    for (int k = 0; k < 3; k++) if (mine[k] >= 0) close(mine[k]);
    AvRun r = { 0 }; r.reason = e; r.not_found = e == ENOENT;
    av_start_failed(cmd, &r);
  }
  AvChild* c = calloc(1, sizeof *c);
  if (!c) av_gc_oom();
  c->pid = (int)pid; c->in = mine[0]; c->out[0] = mine[1]; c->out[1] = mine[2];
  c->piped[0] = mode[1] == 0; c->piped[1] = mode[2] == 0;
  return av_child_add(c);
}
static int64_t av_child_read(AvChild* c, int k, char* to, int64_t max) {
  if (c->out[k] < 0) return 0;
  for (;;) {
    ssize_t n = read(c->out[k], to, (size_t)(max > (1 << 20) ? (1 << 20) : max));
    if (n >= 0) return (int64_t)n;
    if (errno != EINTR) return 0;
  }
}
/* 0: the child has ended. */
static int av_child_write_raw(AvChild* c, AvStr s) {
  for (int64_t done = 0; done < s.len;) {
    ssize_t n = write(c->in, s.p + done, (size_t)(s.len - done));
    if (n < 0 && errno == EINTR) continue;
    if (n <= 0) return 0;
    done += n;
  }
  return 1;
}
static void av_child_close_in(AvChild* c) { if (c->in >= 0) { close(c->in); c->in = -1; } }
static int64_t av_child_end(AvChild* c) {
  char chunk[65536];
  av_child_close_in(c);
  int status = 0;
  if (c->ended) status = c->status;
  else for (;;) {
    struct pollfd fds[2]; int n = 0;
    for (int k = 0; k < 2; k++) if (c->out[k] >= 0) { fds[n].fd = c->out[k]; fds[n].events = POLLIN; fds[n].revents = 0; n++; }
    if (n == 0) { while (waitpid(c->pid, &status, 0) < 0 && errno == EINTR) { } break; }
    if (waitpid(c->pid, &status, WNOHANG) == c->pid) break;
    if (poll(fds, (nfds_t)n, 5) > 0) {
      for (int i = 0; i < n; i++) {
        if (!fds[i].revents) continue;
        if (read(fds[i].fd, chunk, sizeof chunk) <= 0) { for (int k = 0; k < 2; k++) if (c->out[k] == fds[i].fd) { close(c->out[k]); c->out[k] = -1; } }
      }
    }
  }
  /* Its number may now be another program's: `kill` leaves it alone */
  c->status = status; c->ended = 1;
  return WIFEXITED(status) ? WEXITSTATUS(status) : -1;
}
/* Closes the handles, once no other task can find the child. */
static void av_child_shut(AvChild* c) { for (int k = 0; k < 2; k++) if (c->out[k] >= 0) close(c->out[k]); }
static void av_child_stop(AvChild* c) { if (!c->ended) kill(c->pid, SIGKILL); }
/* Whether stream k can be read without waiting (data, or its end), waiting at most until `deadline` (av_clock
 * milliseconds). */
static int av_child_ready(AvChild* c, int k, double deadline) {
  if (c->out[k] < 0) return 1;
  for (;;) {
    double left = deadline - av_clock();
    struct pollfd p = { c->out[k], POLLIN, 0 };
    int r = poll(&p, 1, left <= 0 ? 0 : (int)left + 1);
    if (r >= 0 || errno != EINTR) return r != 0;
  }
}
/* Whether the child has ended (its status kept for av_child_end), waiting at most until `deadline`. */
static int av_child_done(AvChild* c, double deadline) {
  for (;;) {
    int status = 0;
    if (c->ended) return 1;
    if (waitpid(c->pid, &status, WNOHANG) == c->pid) { c->ended = 1; c->status = status; return 1; }
    if (av_clock() >= deadline) return 0;
    struct timespec ts = { 0, 1000000L };
    nanosleep(&ts, NULL);
  }
}
static AvStr av_exe_path(void) {
#ifdef __APPLE__
  char b[4096]; uint32_t n = sizeof b;
  if (_NSGetExecutablePath(b, &n) != 0) return AV_S("");
  char full[4096];
  const char* p = realpath(b, full) ? full : b;
  return av_utf8_lossy(p, (int64_t)strlen(p));
#else
  char b[4096];
  ssize_t n = readlink("/proc/self/exe", b, sizeof b - 1);
  return n > 0 ? av_utf8_lossy(b, (int64_t)n) : AV_S("");
#endif
}
#endif
#endif
/* Sends `s` to the input of `c` (0: it has ended). */
static int av_child_fill(AvChild* c, int k);
static int av_child_relieve(AvChild* c) {
  int some = 0;
  for (int k = 0; k < 2; k++) {
    if (!c->piped[k] || c->buf[k].ended) continue;
    AV_LOCK(av_kid_mutex);
    int mine = !(c->use & AV_KID_OUT(k));
    if (mine) c->use |= AV_KID_OUT(k);
    AV_UNLOCK(av_kid_mutex);
    if (!mine) continue;
    if (!c->buf[k].ended && av_child_ready(c, k, 0)) { av_child_fill(c, k); some = 1; }
    av_child_give(c, AV_KID_OUT(k));
  }
  return some;
}
static int av_child_send(AvChild* c, AvStr s) {
#ifdef __wasi__
  return av_child_write_raw(c, s);
#elif defined(_WIN32)
  if ((!c->piped[0] || c->buf[0].ended) && (!c->piped[1] || c->buf[1].ended)) return av_child_write_raw(c, s);
  /* PIPE_NOWAIT: a write that does not fit writes nothing */
  unsigned long mode = 1;
  SetNamedPipeHandleState(c->in, &mode, NULL, NULL);
  int64_t done = 0;
  unsigned long piece = 65536;
  int ok = 1, idle = 0;
  while (done < s.len) {
    unsigned long n = 0;
    if (piece > s.len - done) piece = (unsigned long)(s.len - done);
    if (!WriteFile(c->in, s.p + done, piece, &n, NULL)) { ok = 0; break; }
    done += n;
    if (n) { idle = 0; piece = n * 2 < 65536 ? n * 2 : 65536; continue; }
    if (piece > 512) { piece /= 2; continue; }
    if (!av_child_relieve(c)) Sleep(++idle < 50 ? 0 : 1);
  }
  mode = 0;
  SetNamedPipeHandleState(c->in, &mode, NULL, NULL);
  return ok;
#else
  int flags = fcntl(c->in, F_GETFL), ok = 1;
  fcntl(c->in, F_SETFL, flags | O_NONBLOCK);
  for (int64_t done = 0; done < s.len;) {
    ssize_t w = write(c->in, s.p + done, (size_t)(s.len - done));
    if (w > 0) { done += w; continue; }
    if (w < 0 && errno == EINTR) continue;
    if (w == 0 || (errno != EAGAIN && errno != EWOULDBLOCK)) { ok = 0; break; }
    struct pollfd fds[3] = { { c->in, POLLOUT, 0 } };
    int n = 1;
    for (int k = 0; k < 2; k++) if (c->piped[k] && !c->buf[k].ended && c->out[k] >= 0) { fds[n].fd = c->out[k]; fds[n].events = POLLIN; fds[n].revents = 0; n++; }
    /* A time limit: a stream that another task reads now may be this call's a moment later */
    if (poll(fds, (nfds_t)n, 20) > 0 && !fds[0].revents && !av_child_relieve(c)) { struct timespec ts = { 0, 1000000L }; nanosleep(&ts, NULL); }
  }
  fcntl(c->in, F_SETFL, flags);
  return ok;
#endif
}
static void av_child_write(int64_t h, AvStr s) {
  AvChild* c = av_child_take("writeTo", h, AV_KID_IN, -1);
#ifdef _WIN32
  int open = c->in != NULL;
#else
  int open = c->in >= 0;
#endif
  if (!open) av_child_fail(c, AV_KID_IN, "process.writeTo: the input of this child is not an open pipe");
  av_flush();
  if (!av_child_send(c, s)) av_child_fail(c, AV_KID_IN, "process.writeTo: the program has ended");
  av_child_give(c, AV_KID_IN);
}
static void av_child_close_input(int64_t h) {
  AvChild* c = av_child_take("closeInput", h, AV_KID_IN, -1);
  av_child_close_in(c);
  av_child_give(c, AV_KID_IN);
}
/* Never waits for another call: it is what ends one that waits for the child. */
static void av_child_kill(int64_t h) {
  AV_LOCK(av_kid_mutex);
  AvChild* c = h >= 1 && h <= av_children_n ? av_children[h - 1] : NULL;
  if (c) av_child_stop(c);
  AV_UNLOCK(av_kid_mutex);
  if (!c) { char m[160]; snprintf(m, sizeof m, "process.kill: `%lld` is not a running child of this program", (long long)h); av_panic(m); }
}
/* Output stream k of child `h` taken for a read; NULL as `av_child_take`. */
static AvChild* av_child_reader(const char* op, int64_t h, int k, double deadline) {
  AvChild* c = av_child_take(op, h, AV_KID_OUT(k), deadline);
  if (c && !c->piped[k]) { char m[160]; snprintf(m, sizeof m, "process.%s: stream %d of this child is not a pipe", op, k + 1); av_child_fail(c, AV_KID_OUT(k), m); }
  return c;
}
/* Adds what stream k gives next to its buffer; 0 at the end. */
static int av_child_fill(AvChild* c, int k) {
  if (c->buf[k].ended) return 0;
  char chunk[65536];
  int64_t n = av_child_read(c, k, chunk, sizeof chunk);
  if (n <= 0) { c->buf[k].ended = 1; return 0; }
  av_child_buf_add(&c->buf[k], chunk, n);
  return 1;
}
/* `ms` 0 or more: a time limit; NULL when no whole line came in time. */
static AvStr* av_child_line(AvChild* c, int k, int64_t ms, double deadline) {
  AvChildBuf* b = &c->buf[k];
  int64_t from = 0;
  for (;;) {
    const char* nl = b->len > from ? memchr(b->p + from, '\n', (size_t)(b->len - from)) : NULL;
    if (nl) {
      int64_t at = nl - b->p, len = at;
      if (len && b->p[len - 1] == '\r') len--;
      AvStr s = av_utf8_lossy(b->p, len);
      av_child_buf_take(b, at + 1);
      return av_dup(&s, sizeof s);
    }
    from = b->len;
    if (ms >= 0 && !b->ended && !av_child_ready(c, k, deadline)) return NULL;
    if (!av_child_fill(c, k)) break;
  }
  if (!b->len) return NULL;
  AvStr s = av_utf8_lossy(b->p, b->len);
  b->len = 0;
  return av_dup(&s, sizeof s);
}
static AvStr* av_child_read_line(int64_t h, int64_t stream, int64_t ms) {
  int k = av_child_stream("readLineFrom", stream);
  double deadline = ms >= 0 ? av_clock() + (double)ms : -1;
  AvChild* c = av_child_reader("readLineFrom", h, k, deadline);
  if (!c) return NULL;
  av_flush();
  AvStr* line = av_child_line(c, k, ms, deadline);
  av_child_give(c, AV_KID_OUT(k));
  return line;
}
/* `ms` 0 or more: a time limit; NULL when nothing came in time. */
static AvArr* av_child_read_bytes(int64_t h, int64_t max, int64_t stream, int64_t ms) {
  if (max < 1) { char m[160]; snprintf(m, sizeof m, "process.readBytesFrom: `max` must be at least 1, not `%lld`", (long long)max); av_panic(m); }
  int k = av_child_stream("readBytesFrom", stream);
  double deadline = ms >= 0 ? av_clock() + (double)ms : -1;
  AvChild* c = av_child_reader("readBytesFrom", h, k, deadline);
  if (!c) return NULL;
  av_flush();
  AvChildBuf* b = &c->buf[k];
  AvArr* r = NULL;
  if (b->len || ms < 0 || b->ended || av_child_ready(c, k, deadline)) {
    if (!b->len) av_child_fill(c, k);
    int64_t n = b->len < max ? b->len : max;
    r = av_bytes(b->p, n);
    if (n) av_child_buf_take(b, n);
  }
  av_child_give(c, AV_KID_OUT(k));
  return r;
}
/* `ms` 0 or more: a time limit; NULL, and nothing done, when it has not ended by then. */
static int64_t* av_child_wait(int64_t h, int64_t ms) {
  double deadline = ms >= 0 ? av_clock() + (double)ms : -1;
  AvChild* c = av_child_take("wait", h, AV_KID_END, deadline);
  if (!c) return NULL;
  if (ms >= 0 && !av_child_done(c, deadline)) { av_child_give(c, AV_KID_END); return NULL; }
  av_flush();
  int64_t* code = av_alloc(sizeof(int64_t));
  /* The input first: a child that still reads sees its end, so it can end itself, and with it a read of its
   * output that another task is waiting in */
  av_child_take("wait", h, AV_KID_IN, -1);
  av_child_close_in(c);
  av_child_take("wait", h, AV_KID_OUT(0), -1);
  av_child_take("wait", h, AV_KID_OUT(1), -1);
  *code = av_child_end(c);
  AV_LOCK(av_kid_mutex);
  av_children[h - 1] = NULL;
  AV_UNLOCK(av_kid_mutex);
  av_child_shut(c);
  for (int k = 0; k < 2; k++) free(c->buf[k].p);
  free(c);
  return code;
}
/* fs.setModified: milliseconds since 1970. */
static void av_set_modified(AvStr p, int64_t ms) {
#ifdef _WIN32
  void* f = CreateFileW(av_win_wide(p.p, p.len), 0x100 /* FILE_WRITE_ATTRIBUTES */, 7, NULL, 3, 0x02000000 /* folders too */, NULL);
  if (f == (void*)(intptr_t)-1) { av_win_errno(); av_fs_fail("cannot set the time of", p); }
  uint64_t t = (uint64_t)(ms + 11644473600000LL) * 10000u;
  unsigned long ft[2] = { (unsigned long)t, (unsigned long)(t >> 32) };
  int ok = SetFileTime(f, NULL, NULL, ft);
  if (!ok) av_win_errno();
  CloseHandle(f);
  if (!ok) av_fs_fail("cannot set the time of", p);
#else
  struct timespec ts[2];
  ts[0].tv_sec = 0; ts[0].tv_nsec = UTIME_OMIT;
  int64_t s = ms >= 0 ? ms / 1000 : -((-ms + 999) / 1000);
  ts[1].tv_sec = (time_t)s; ts[1].tv_nsec = (long)((ms - s * 1000) * 1000000);
  if (utimensat(AT_FDCWD, av_cpath(p), ts, 0) != 0) av_fs_fail("cannot set the time of", p);
#endif
}
/* fs.realPath, fs.isLink, fs.setMode (the messages of runtime/x86/fs.av). */
#ifdef _WIN32
__declspec(dllimport) unsigned long __stdcall GetFinalPathNameByHandleW(void*, unsigned short*, unsigned long, unsigned long);
__declspec(dllimport) void* __stdcall FindFirstFileW(const unsigned short*, void*);
__declspec(dllimport) int __stdcall FindClose(void*);
#endif
static AvStr av_real_path(AvStr p) {
#ifdef _WIN32
  void* f = p.len ? CreateFileW(av_win_wide(p.p, p.len), 0, 7, NULL, 3, 0x02000000 /* folders too */, NULL) : (void*)(intptr_t)-1;
  if (f == (void*)(intptr_t)-1) { if (p.len) av_win_errno(); else errno = ENOENT; av_fs_fail("cannot resolve", p); }
  unsigned long room = 512, n;
  unsigned short* w;
  for (;;) {
    w = av_alloc(((size_t)room + 1) * sizeof *w);
    n = GetFinalPathNameByHandleW(f, w, room, 0);
    if (n == 0 || n < room) break;
    room = n + 1;
  }
  if (n == 0) av_win_errno();
  CloseHandle(f);
  if (n == 0) av_fs_fail("cannot resolve", p);
  AvStr s = av_from_wide(w, (int)n);
  /* `\\?\UNC\server\share` is `\\server\share`, `\\?\C:\x` is `C:\x` */
  if (s.len >= 8 && !memcmp(s.p, "\\\\?\\UNC\\", 8)) { char* t = (char*)s.p + 6; t[0] = '\\'; return (AvStr){ t, s.len - 6 }; }
  if (s.len >= 4 && !memcmp(s.p, "\\\\?\\", 4)) return (AvStr){ s.p + 4, s.len - 4 };
  return s;
#elif defined(__wasi__)
  av_panic_str(av_cat(3, (AvStr[]){ AV_S("cannot resolve `"), p, AV_S("`: a stand-alone WebAssembly (WASI) program sees only the folders the runtime shares, not real paths") }));
  return p;
#else
  char* r = p.len ? realpath(av_cpath(p), NULL) : NULL;
  if (!p.len) errno = ENOENT;
  if (!r) av_fs_fail("cannot resolve", p);
  AvStr s = av_utf8_lossy(r, (int64_t)strlen(r));
  free(r);
  return s;
#endif
}
static bool av_is_link(AvStr p) {
  if (av_has_nul(p)) return false;
#ifdef _WIN32
  /* The entry of the path itself: attributes at 0, the reparse tag at 36; a symbolic link or a junction */
  unsigned char data[600];
  void* h = FindFirstFileW(av_win_wide(p.p, p.len), data);
  if (h == (void*)(intptr_t)-1) return false;
  FindClose(h);
  uint32_t attrs, tag;
  memcpy(&attrs, data, 4); memcpy(&tag, data + 36, 4);
  return (attrs & 0x400) && (tag == 0xA000000Cu || tag == 0xA0000003u);
#else
  struct stat st;
  return lstat(av_cpath(p), &st) == 0 && S_ISLNK(st.st_mode);
#endif
}
static void av_set_mode(AvStr p, int64_t mode) {
  if (mode < 0 || mode > 07777) {
    char b[1024]; snprintf(b, sizeof b, "cannot set the mode of `%.*s`: %lld is not a mode (0 to 0o7777)", (int)p.len, p.p, (long long)mode);
    av_panic(b);
  }
#ifdef _WIN32
  /* Windows has no permission bits: nothing changes, but the path must be there */
  if (GetFileAttributesW(av_win_wide(p.p, p.len)) == 0xFFFFFFFFu) { av_win_errno(); av_fs_fail("cannot set the mode of", p); }
#elif defined(__wasi__)
  struct stat st;
  if (stat(av_cpath(p), &st) != 0) av_fs_fail("cannot set the mode of", p);
#else
  if (chmod(av_cpath(p), (mode_t)mode) != 0) av_fs_fail("cannot set the mode of", p);
#endif
}
/* fs.mkdir(p, true): the parents as `av_mkdir`, then the folder itself, which must be new. */
static void av_mkdir_flag(AvStr p, bool exclusive) {
  if (!exclusive) { av_mkdir(p); return; }
  char* s = av_cpath(p);
  int64_t n = p.len;
  while (n > 1 && (s[n - 1] == '/' || s[n - 1] == '\\')) s[--n] = 0;
  for (char* q = s + 1; *q; q++) {
    if (*q == '/' || *q == '\\') { char c = *q; *q = 0; av_mkdir_one(s); *q = c; }
  }
  if (av_mkdir_one(s) != 0) av_fs_fail("cannot create folder", p);
}

static void av_assert_near(double a, double b, double tolerance) {
  if (a == b || fabs(a - b) <= tolerance) return;
  av_panic_str(av_cat(6, (AvStr[]){ AV_S("assertNear failed: expected "), av_fstr(b), AV_S(" (give or take "), av_fstr(tolerance), AV_S("), got "), av_fstr(a) }));
}
/* After calling a function that should fail: `threw` says whether it did (its message is in `av_fail_msg`);
 * `text` (or NULL) must be part of that message. */
static void av_assert_threw(const char* name, int threw, const AvStr* text) {
  if (!threw) av_panic_str(av_cat(2, (AvStr[]){ av_cs(name), AV_S(" failed: the function finished without an error") }));
  if (text && !av_contains(av_fail_msg, *text)) {
    av_panic_str(av_cat(5, (AvStr[]){ AV_S("assertThrowsWith failed: the error message `"), av_fail_msg, AV_S("` does not contain `"), *text, AV_S("`") }));
  }
}

#endif /* !AEVIUM_FREESTANDING */
/* Values of type `any`. An `any` value is a JSON-shaped tree (`AvJ*`): null, boolean, number,
 * string, array, or a map with string keys. NULL also means null. */
static AvJ* av_dyn_new(int kind) { AvJ* j = av_alloc(sizeof *j); memset(j, 0, sizeof *j); j->kind = kind; return j; }
static AvJ* av_dyn_int(int64_t v) { AvJ* j = av_dyn_new(AVJ_NUM); j->is_int = 1; j->i = v; j->num = (double)v; return j; }
static AvJ* av_dyn_float(double v) { AvJ* j = av_dyn_new(AVJ_NUM); j->num = v; return j; }
static AvJ* av_dyn_bool(bool v) { AvJ* j = av_dyn_new(AVJ_BOOL); j->b = v; return j; }
static AvJ* av_dyn_str(AvStr s) { AvJ* j = av_dyn_new(AVJ_STR); j->s = s; return j; }
static AvJ* av_dyn_obj(void* p, AvStr (*show)(void*)) { if (!p) return NULL; AvJ* j = av_dyn_new(AVJ_REF); j->ref = p; j->show = show; return j; }
/* A copy of a `value class` value, or an array of them (`eq`: compares two by contents). */
static AvJ* av_dyn_vobj(void* p, AvStr (*show)(void*), bool (*eq)(void*, void*)) { AvJ* j = av_dyn_obj(p, show); if (j) j->aux = (const void*)eq; return j; }
/* A function held in an `any` (`n` = -3 marks it); `aux` converts the arguments and calls it. */
typedef AvJ* (*AvDynCall)(void* fn, int argc, AvJ** argv);
static AvJ* av_dyn_fnv(void* p, AvStr (*show)(void*), AvDynCall call) { AvJ* j = av_dyn_obj(p, show); if (j) { j->n = -3; j->aux = (const void*)call; } return j; }
/* What a call gives when there is no result, or when the value is not a function. */
static AvStr av_dyn_none_show(void* p) { (void)p; return AV_S(""); }
static AvJ av_dyn_none_v = { .kind = AVJ_REF, .show = av_dyn_none_show };
/* `f(a, b, ...)` with `f` an `any`: missing arguments are null, extra ones are left out. */
static AvJ* av_dyn_fcall(AvJ* f, int argc, AvJ** argv) {
  if (!f || f->kind != AVJ_REF || f->n != -3 || !f->aux) return &av_dyn_none_v;
  return ((AvDynCall)f->aux)(f->ref, argc, argv);
}
/* A `Map` held in an `any` (`n` = -1 marks it, so that messages call it "a map"). */
static AvJ* av_dyn_map(void* p, AvStr (*show)(void*)) { AvJ* j = av_dyn_obj(p, show); if (j) j->n = -1; return j; }
/* A `Set` held in an `any` (`n` = -2 marks it: `size`, `len()`, `isEmpty()` work on it). */
static AvJ* av_dyn_set(void* p, AvStr (*show)(void*)) { AvJ* j = av_dyn_obj(p, show); if (j) j->n = -2; return j; }
/* A typed `Set` held in an `any` (`aux`: how its elements become `any`s and back, in `k` and `tk`). */
static AvJ* av_dyn_tset(void* p, AvStr (*show)(void*), const AvMapConv* c) { AvJ* j = av_dyn_set(p, show); if (j) j->aux = c; return j; }
static AvJ* av_dyn_tmap(void* p, AvStr (*show)(void*), const AvMapConv* c) { AvJ* j = av_dyn_map(p, show); if (j) j->aux = c; return j; }
static bool av_dyn_eq(AvJ* a, AvJ* b);
/* The built-in methods of a typed `Map` held in an `any` (`aux`: what its keys and values are). */
static bool av_dyn_tmap_call(AvJ* r, const char* m, int argc, AvJ** argv, AvJ** out) {
  const AvMapConv* c = r->aux;
  AvMap* mp = r->ref;
  av_map_dense(mp); /* (entries are read by their place below) */
  int64_t ksz = mp->keys->esz, vsz = mp->vals ? mp->vals->esz : 0;
  #define AV_TM(name, n) (strcmp(m, name) == 0 && argc == n)
  if (AV_TM("isEmpty", 0)) { *out = av_dyn_bool(mp->len == 0); return true; }
  if (AV_TM("keys", 0) || AV_TM("values", 0)) {
    bool keys = m[0] == 'k';
    AvJ* a = av_dyn_new(AVJ_ARR); a->n = mp->len; a->items = av_alloc((size_t)(mp->len > 0 ? mp->len : 1) * sizeof(AvJ*));
    for (int64_t i = 0; i < mp->len; i++) a->items[i] = keys ? c->k(mp->keys->data + i * ksz) : c->v(mp->vals->data + i * vsz);
    av_wb(a->items, (size_t)mp->len * sizeof(AvJ*));
    *out = a; return true;
  }
  if (AV_TM("clear", 0)) { av_map_clear(mp); *out = NULL; return true; }
  if (AV_TM("set", 2)) {
    char* kb = av_alloc((size_t)ksz); char* vb = av_alloc((size_t)(vsz > 0 ? vsz : 1));
    c->tk(argv[0], kb); c->tv(argv[1], vb); av_map_set(mp, kb, vb); *out = NULL; return true;
  }
  if (AV_TM("get", 1) || AV_TM("has", 1) || AV_TM("delete", 1)) {
    int64_t at = -1;
    /* A `Map<any, V>`: by its own keys, where 1.0 is not 1 */
    if (mp->kind == AV_KEY_ANY) at = av_map_find(mp, &argv[0]);
    else for (int64_t i = 0; i < mp->len && at < 0; i++) if (av_dyn_eq(c->k(mp->keys->data + i * ksz), argv[0])) at = i;
    if (m[0] == 'g') *out = at < 0 ? NULL : c->v(mp->vals->data + at * vsz);
    else if (m[0] == 'h') *out = av_dyn_bool(at >= 0);
    else *out = av_dyn_bool(at >= 0 && av_map_delete(mp, mp->keys->data + at * ksz));
    return true;
  }
  #undef AV_TM
  return false;
}
/* A typed array held in an `any`: the array itself, with `elem` to read its elements as `any`s. */
static AvJ* av_dyn_arr(void* a, AvStr (*show)(void*), AvJ* (*elem)(void*), void (*to)(AvJ*, void*)) { AvJ* j = av_dyn_obj(a, show); if (j) { j->elem = elem; j->aux = (const void*)to; } return j; }
/* An element that is an `any` itself: written as it is. */
static void av_dyn_to_any(AvJ* j, void* out) { *(AvJ**)out = j; }
static bool av_dyn_is_arr(AvJ* j) { return j && j->kind == AVJ_REF && j->elem; }
static int64_t av_dyn_arr_len(AvJ* j) { return ((AvArr*)j->ref)->len; }
static AvJ* av_dyn_arr_at(AvJ* j, int64_t i) {
  AvArr* a = (AvArr*)j->ref;
  if (i < 0 || i >= a->len) av_panicf("index out of bounds: the length is %lld but the index is %lld", (long long)a->len, (long long)i);
  return j->elem(a->data + i * a->esz);
}
static AvJ* av_dyn_opaque(void) { av_panic("this value cannot be stored in an `any` in native code (only numbers, strings, booleans and parsed JSON can)"); return NULL; }
static int av_dyn_kind(AvJ* j) { return j ? j->kind : AVJ_NULL; }
/* Whole numbers are integers, as in the other targets (`1.0` in JSON reads back as 1). */
static bool av_dyn_whole(AvJ* j) { return j->is_int || (j->num == floor(j->num) && fabs(j->num) < 9e15); }
static int64_t av_dyn_ival(AvJ* j) { return j->is_int ? j->i : (int64_t)j->num; }
static const char* av_dyn_kind_name(AvJ* j) {
  /* Nothing, from a call through an `any`, is named as null is, as in the interpreter */
  if (j == &av_dyn_none_v) return "null";
  switch (av_dyn_kind(j)) {
    case AVJ_BOOL: return "a boolean"; case AVJ_NUM: return "a number"; case AVJ_STR: return "a string";
    case AVJ_ARR: return "an array"; case AVJ_OBJ: return "a map"; case AVJ_REF: return av_dyn_is_arr(j) ? "an array" : j->n == -1 ? "a map" : "an object"; default: return "null";
  }
}
static void av_dyn_mismatch(const char* want, AvJ* j) {
  char b[96]; snprintf(b, sizeof b, "expected %s, found %s", want, av_dyn_kind_name(j));
  av_panic(b);
}
static int64_t av_dyn_to_int(AvJ* j) { if (av_dyn_kind(j) != AVJ_NUM || !av_dyn_whole(j)) av_dyn_mismatch("an integer", j); return av_dyn_ival(j); }
static double av_dyn_to_float(AvJ* j) { if (av_dyn_kind(j) != AVJ_NUM) av_dyn_mismatch("a number", j); return j->is_int ? (double)j->i : j->num; }
static bool av_dyn_to_bool(AvJ* j) { if (av_dyn_kind(j) != AVJ_BOOL) av_dyn_mismatch("a boolean", j); return j->b; }
static AvStr av_dyn_to_str(AvJ* j) { if (av_dyn_kind(j) != AVJ_STR) av_dyn_mismatch("a string", j); return j->s; }
/* The object held in an `any` (`show` says which type the program expects; NULL skips the check). */
static void* av_dyn_to_obj(AvJ* j, AvStr (*show)(void*), const char* want) {
  if (av_dyn_kind(j) == AVJ_NULL) return NULL;
  if (av_dyn_kind(j) != AVJ_REF || (show && j->show != show)) av_dyn_mismatch(want, j);
  return j->ref;
}

static void av_dyn_write(AvBuf* b, AvJ* j, int debug) {
  switch (av_dyn_kind(j)) {
    case AVJ_NULL: av_buf_add(b, AV_S("null")); break;
    case AVJ_BOOL: av_buf_add(b, av_bstr(j->b)); break;
    /* A whole `number` held in an `any` keeps its `.0`, as a static `number` prints */
    case AVJ_NUM: av_buf_add(b, j->is_int ? av_istr(j->i) : av_fstr(j->num)); break;
    case AVJ_STR: av_buf_add(b, debug ? av_qstr(j->s) : j->s); break;
    case AVJ_REF: av_buf_add(b, j->show(j->ref)); break;
    case AVJ_ARR:
      av_buf_add(b, AV_S("["));
      for (int64_t i = 0; i < j->n; i++) { if (i) av_buf_add(b, AV_S(", ")); av_dyn_write(b, j->items[i], 1); }
      av_buf_add(b, AV_S("]"));
      break;
    default:
      if (!j->n) { av_buf_add(b, AV_S("Map {}")); break; }
      av_buf_add(b, AV_S("Map { "));
      for (int64_t i = 0; i < j->n; i++) {
        if (i) av_buf_add(b, AV_S(", "));
        av_buf_add(b, av_qstr(j->keys[i])); av_buf_add(b, AV_S(" => ")); av_dyn_write(b, j->items[i], 1);
      }
      av_buf_add(b, AV_S(" }"));
  }
}
/* `json.stringify` of an object put into an `any`: the program sets the writer for its types. */
static void (*av_dyn_ref_json)(AvBuf* b, AvJ* j, int64_t ind, int64_t depth);
/* `json.stringify` of an `any` (what `json.parse` gives back, or values put into one). */
static void av_dyn_json(AvBuf* b, AvJ* j, int64_t ind, int64_t depth) {
  switch (av_dyn_kind(j)) {
    case AVJ_REF:
      /* Nothing, from a call through an `any`: null, as in the interpreter */
      if (j == &av_dyn_none_v) { av_buf_add(b, AV_S("null")); break; }
      if (av_dyn_ref_json) { av_dyn_ref_json(b, j, ind, depth); break; }
      av_panic("cannot convert this value to JSON");
      break;
    case AVJ_NULL: av_buf_add(b, AV_S("null")); break;
    case AVJ_BOOL: av_buf_add(b, av_bstr(j->b)); break;
    case AVJ_NUM: if (j->is_int) av_buf_add(b, av_istr(j->i)); else av_json_num(b, j->num); break;
    case AVJ_STR: av_json_str(b, j->s); break;
    case AVJ_ARR:
      if (!j->n) { av_buf_add(b, AV_S("[]")); break; }
      av_buf_add(b, AV_S("["));
      for (int64_t i = 0; i < j->n; i++) { if (i) av_buf_add(b, AV_S(",")); av_json_nl(b, ind, depth + 1); av_dyn_json(b, j->items[i], ind, depth + 1); }
      av_json_nl(b, ind, depth); av_buf_add(b, AV_S("]"));
      break;
    case AVJ_OBJ:
      if (!j->n) { av_buf_add(b, AV_S("{}")); break; }
      av_buf_add(b, AV_S("{"));
      for (int64_t i = 0; i < j->n; i++) {
        if (i) av_buf_add(b, AV_S(","));
        av_json_nl(b, ind, depth + 1); av_json_str(b, j->keys[i]); av_buf_add(b, ind > 0 ? AV_S(": ") : AV_S(":"));
        av_dyn_json(b, j->items[i], ind, depth + 1);
      }
      av_json_nl(b, ind, depth); av_buf_add(b, AV_S("}"));
      break;
    default: av_panic("cannot convert this value to JSON");
  }
}
static AvStr av_dyn_show(AvJ* j) { AvBuf b = { 0 }; av_dyn_write(&b, j, 0); return av_buf_str(&b); }
static AvStr av_dyn_dbg(AvJ* j) { AvBuf b = { 0 }; av_dyn_write(&b, j, 1); return av_buf_str(&b); }

static bool av_obj_enum_eq(void* a, void* b);
/* The parts of a tuple object as `any`s, in `out` (room for 32); gives their number, -1 for no tuple. */
static int64_t av_obj_parts(void* p, AvJ** out);
/* Is `fn` the code of a named function's value (`av_th<N>`)? */
static bool av_fn_named(void* fn);
static bool av_dyn_same(AvJ* a, AvJ* b);
static int64_t av_dyn_len_any(AvJ* r);
static AvJ* av_dyn_item(AvJ* r, int64_t i);
static int64_t av_dyn_map_len(AvJ* j);
static AvJ* av_dyn_map_key(AvJ* j, int64_t i);
static AvJ* av_dyn_map_val(AvJ* j, int64_t i);
/* `==` on two `any`s: two numbers by value (`1 == 1.0`), everything else as `av_dyn_same`. */
static bool av_dyn_eq(AvJ* a, AvJ* b) {
  if (av_dyn_kind(a) == AVJ_NUM && av_dyn_kind(b) == AVJ_NUM) return (a->is_int && b->is_int) ? a->i == b->i : av_dyn_to_float(a) == av_dyn_to_float(b);
  return av_dyn_same(a, b);
}
/* Is `k` a key of the map or set `m` held in an `any` (a typed one, or a JSON object)? */
static bool av_dyn_lookup(AvJ* m, AvJ* k, AvJ** v) {
  if (m->kind == AVJ_OBJ) {
    if (av_dyn_kind(k) != AVJ_STR) return false;
    for (int64_t i = 0; i < m->n; i++) if (av_str_eq(m->keys[i], k->s)) { *v = m->items[i]; return true; }
    return false;
  }
  AvJ* out = NULL;
  if (!m->aux || !av_dyn_tmap_call(m, "has", 1, &k, &out) || av_dyn_kind(out) != AVJ_BOOL || !out->b) return false;
  if (m->n == -1) av_dyn_tmap_call(m, "get", 1, &k, v);
  return true;
}
/* Typed `==` for values held in `any`s: numbers, strings and booleans by value, the rest by contents. */
static bool av_dyn_same(AvJ* a, AvJ* b) {
  int ka = av_dyn_kind(a), kb = av_dyn_kind(b);
  bool arr_a = ka == AVJ_ARR || av_dyn_is_arr(a), arr_b = kb == AVJ_ARR || av_dyn_is_arr(b);
  if (arr_a || arr_b) {
    if (!arr_a || !arr_b) return false;
    if (ka == AVJ_REF && kb == AVJ_REF && a->ref == b->ref) return true;
    int64_t n = av_dyn_len_any(a);
    if (n != av_dyn_len_any(b)) return false;
    for (int64_t i = 0; i < n; i++) if (!av_dyn_same(av_dyn_item(a, i), av_dyn_item(b, i))) return false;
    return true;
  }
  bool map_a = ka == AVJ_OBJ || (ka == AVJ_REF && a->n == -1 && a->aux), map_b = kb == AVJ_OBJ || (kb == AVJ_REF && b->n == -1 && b->aux);
  if (map_a || map_b) {
    if (!map_a || !map_b) return false;
    if (ka == AVJ_REF && kb == AVJ_REF && a->ref == b->ref) return true;
    int64_t n = av_dyn_map_len(a);
    if (n != av_dyn_map_len(b)) return false;
    for (int64_t i = 0; i < n; i++) {
      AvJ* w = NULL;
      if (!av_dyn_lookup(b, av_dyn_map_key(a, i), &w) || !av_dyn_same(av_dyn_map_val(a, i), w)) return false;
    }
    return true;
  }
  bool set_a = ka == AVJ_REF && a->n == -2 && a->aux, set_b = kb == AVJ_REF && b->n == -2 && b->aux;
  if (set_a || set_b) {
    if (!set_a || !set_b) return false;
    AvMap* ma = a->ref; AvMap* mb = b->ref;
    if (ma == mb) return true;
    av_map_dense(ma);
    if (ma->len != mb->len) return false;
    const AvMapConv* c = a->aux;
    for (int64_t i = 0; i < ma->len; i++) { AvJ* w = NULL; if (!av_dyn_lookup(b, c->k(ma->keys->data + i * ma->keys->esz), &w)) return false; }
    return true;
  }
  if (ka != kb) return false;
  switch (ka) {
    case AVJ_NULL: return true;
    case AVJ_BOOL: return a->b == b->b;
    case AVJ_NUM: return a->is_int && b->is_int ? a->i == b->i : !a->is_int && !b->is_int && av_dyn_to_float(a) == av_dyn_to_float(b);
    case AVJ_STR: return av_str_eq(a->s, b->s);
    /* `is_int` on a reference: an object with a type id, see AV_HAS_TID */
    case AVJ_REF: {
      if (a->ref == b->ref) return true;
      if (a->n == -3 && b->n == -3) { AvFn* x = a->ref; AvFn* y = b->ref; return x->fn == y->fn && !x->env && !y->env && av_fn_named(x->fn); }
      /* A `value class` value or an array of them: `aux` compares two, av_dyn_vobj */
      if (!a->is_int || !b->is_int) return a->show == b->show && !a->elem && a->n == 0 && a->aux && ((bool (*)(void*, void*))a->aux)(a->ref, b->ref);
      /* A tuple: part by part */
      AvJ* pa[32]; AvJ* pb[32];
      int64_t n = av_obj_parts(a->ref, pa);
      if (n >= 0) {
        if (av_obj_parts(b->ref, pb) != n) return false;
        for (int64_t i = 0; i < n; i++) if (!av_dyn_same(pa[i], pb[i])) return false;
        return true;
      }
      return av_obj_enum_eq(a->ref, b->ref);
    }
    default: return a == b;
  }
}
/* A key of a `Map<any, V>` or `Set<any>`: an integer, a string, a boolean or a float. */
static uint64_t av_key_fbits(double f) { uint64_t u = 0; if (f != f) return 0x7ff8000000000000ull; if (f != 0) memcpy(&u, &f, sizeof u); return u; }
static uint64_t av_key_any_hash(const void* k) {
  AvJ* j = *(AvJ* const*)k;
  uint64_t x = 0;
  switch (av_dyn_kind(j)) {
    case AVJ_STR: return av_str_hash(j->s.p, j->s.len);
    case AVJ_NUM: x = j->is_int ? (uint64_t)j->i : av_key_fbits(j->num) ^ 0x9e3779b97f4a7c15ull; break;
    case AVJ_BOOL: x = j->b ? 0x5bd1e995ull : 0x1b873593ull; break;
    default: { char b[64]; snprintf(b, sizeof b, "%s cannot be a key", av_dyn_kind_name(j)); av_panic(b); break; }
  }
  return av_hmix(x ^ AV_HSEED());
}
static bool av_key_any_eq(const void* a, const void* b) {
  AvJ* x = *(AvJ* const*)a; AvJ* y = *(AvJ* const*)b;
  int t = av_dyn_kind(x);
  if (t != av_dyn_kind(y)) return false;
  switch (t) {
    case AVJ_STR: return av_str_eq(x->s, y->s);
    case AVJ_BOOL: return x->b == y->b;
    case AVJ_NUM: return !x->is_int == !y->is_int && (x->is_int ? x->i == y->i : av_key_fbits(x->num) == av_key_fbits(y->num));
    default: return false;
  }
}
static AvJ* av_dyn_key(AvJ* j, AvStr k) {
  for (int64_t i = 0; i < j->n; i++) if (av_str_eq(j->keys[i], k)) return j->items[i];
  return NULL;
}
/* `value.name` on an `any` that does not hold an object of a class: only objects have fields. */
static AvJ* av_dyn_field(AvJ* j, AvStr name) {
  /* Language 0.8: `length` of a string / array, `size` of a Map / Set */
  if (name.len == 6 && !memcmp(name.p, "length", 6)) {
    if (av_dyn_kind(j) == AVJ_STR) return av_dyn_int(av_slen(j->s));
    if (av_dyn_is_arr(j)) return av_dyn_int(av_dyn_arr_len(j));
    if (av_dyn_kind(j) == AVJ_ARR) return av_dyn_int(j->n);
  }
  if (name.len == 4 && !memcmp(name.p, "size", 4)) {
    if (av_dyn_kind(j) == AVJ_OBJ) return av_dyn_int(j->n);
    if (av_dyn_kind(j) == AVJ_REF && (j->n == -1 || j->n == -2)) return av_dyn_int(((AvMap*)j->ref)->len);
  }
  char b[200]; snprintf(b, sizeof b, "cannot read `%.*s` of %s", (int)name.len, name.p, av_dyn_kind_name(j));
  av_panic(b);
  return NULL;
}
static AvJ* av_dyn_index(AvJ* j, AvJ* at) {
  if (av_dyn_is_arr(j)) return av_dyn_arr_at(j, av_dyn_to_int(at));
  if (av_dyn_kind(j) == AVJ_ARR) {
    int64_t i = av_dyn_to_int(at);
    if (i < 0 || i >= j->n) {
      char b[96]; snprintf(b, sizeof b, "index out of bounds: the length is %lld but the index is %lld", (long long)j->n, (long long)i);
      av_panic(b);
    }
    return j->items[i];
  }
  if (av_dyn_kind(j) == AVJ_STR) return av_dyn_str(av_sidx(j->s, av_dyn_to_int(at)));
  /* A typed Map: as `.get`; a key of another type than the map's keys gives null. */
  if (av_dyn_kind(j) == AVJ_REF && j->n == -1 && j->aux) { AvJ* out = NULL; av_dyn_tmap_call(j, "get", 1, &at, &out); return out; }
  if (av_dyn_kind(j) != AVJ_OBJ) av_dyn_mismatch("an array or a map", j);
  if (av_dyn_kind(at) != AVJ_STR) return NULL;
  return av_dyn_key(j, at->s);
}
/* `v[key] = x` on an `any`: an element of an array, or `.set(key, x)` on a map. */
static void av_dyn_put(AvJ* r, int64_t i, AvJ* x);
static void av_dyn_set_index(AvJ* j, AvJ* at, AvJ* x) {
  int k = av_dyn_kind(j);
  if (k == AVJ_REF && j->n == -1 && j->aux) { AvJ* out = NULL; AvJ* args[2] = { at, x }; av_dyn_tmap_call(j, "set", 2, args, &out); return; }
  /* A typed array: the value converted to its element type and stored as `sort` stores, av_dyn_put */
  if (av_dyn_is_arr(j)) {
    int64_t i = av_dyn_to_int(at), len = av_dyn_arr_len(j);
    if (i < 0 || i >= len) av_panicf("index out of bounds: the length is %lld but the index is %lld", (long long)len, (long long)i);
    av_dyn_put(j, i, x);
    return;
  }
  if (k == AVJ_ARR) {
    int64_t i = av_dyn_to_int(at);
    if (i < 0 || i >= j->n) av_panicf("index out of bounds: the length is %lld but the index is %lld", (long long)j->n, (long long)i);
    j->items[i] = x;
    av_wb(&x, sizeof x);
    return;
  }
  if (k != AVJ_OBJ) return;
  AvStr key = av_dyn_to_str(at);
  for (int64_t i = 0; i < j->n; i++) if (av_str_eq(j->keys[i], key)) { j->items[i] = x; av_wb(&x, sizeof x); return; }
  /* A new key goes at the end, as a JSON object's keys keep their order */
  AvStr* keys = av_alloc((size_t)(j->n + 1) * sizeof *keys);
  AvJ** items = av_alloc((size_t)(j->n + 1) * sizeof *items);
  for (int64_t i = 0; i < j->n; i++) { keys[i] = j->keys[i]; items[i] = j->items[i]; }
  keys[j->n] = key; items[j->n] = x;
  av_wb(keys, (size_t)(j->n + 1) * sizeof *keys); /* (`items` is the block made last) */
  j->keys = keys; j->items = items; j->n++;
}
static AvJ* av_dyn_strs(AvStr* keys, int64_t n) {
  AvJ* a = av_dyn_new(AVJ_ARR); a->n = n; a->items = av_alloc((size_t)(n ? n : 1) * sizeof *a->items);
  for (int64_t i = 0; i < n; i++) a->items[i] = av_dyn_str(keys[i]);
  return a;
}
/* A function given to a method on an `any` (`xs.map(f)`): it is in the `any` as any function is. */
static AvJ* av_dyn_fn_call(AvJ* f, int argc, AvJ* a, AvJ* b) {
  AvJ* args[2] = { a, b };
  return av_dyn_fcall(f, argc, args);
}
static int64_t av_dyn_len_any(AvJ* r) { return av_dyn_is_arr(r) ? av_dyn_arr_len(r) : r->n; }
static AvJ* av_dyn_item(AvJ* r, int64_t i) { return av_dyn_is_arr(r) ? av_dyn_arr_at(r, i) : r->items[i]; }
/* An `any` read as a typed array: the array it holds when that is an array of the same type. */
static void* av_dyn_to_arr(AvJ* j, AvStr (*show)(void*), void* (*conv)(AvJ*), AvJ* (*elem)(void*), const char* want) {
  if (av_dyn_kind(j) == AVJ_NULL) return NULL;
  if (av_dyn_kind(j) == AVJ_REF && j->show == show) return j->ref;
  if (elem && av_dyn_kind(j) == AVJ_ARR) {
    AvArr* a = av_arr_lit(sizeof(AvJ*), j->n, j->items);
    j->kind = AVJ_REF; j->ref = a; j->show = show; j->elem = elem; j->aux = (const void*)av_dyn_to_any; j->items = NULL; j->n = 0; j->is_int = 0; j->i = 0;
    return a;
  }
  if (av_dyn_is_arr(j) || av_dyn_kind(j) == AVJ_ARR) return conv(j);
  av_dyn_mismatch(want, j);
  return NULL;
}
/* The same for a typed `Map`: the one held when it is of that type, else a new one made by `conv`. */
static int64_t av_dyn_map_len(AvJ* j) {
  if (j->kind == AVJ_OBJ) return j->n;
  av_map_dense((AvMap*)j->ref); /* (the callers read the entries by their place) */
  return ((AvMap*)j->ref)->len;
}
static AvJ* av_dyn_map_key(AvJ* j, int64_t i) {
  if (j->kind == AVJ_OBJ) return av_dyn_str(j->keys[i]);
  AvMap* mp = j->ref; return ((const AvMapConv*)j->aux)->k(mp->keys->data + i * mp->keys->esz);
}
static AvJ* av_dyn_map_val(AvJ* j, int64_t i) {
  if (j->kind == AVJ_OBJ) return j->items[i];
  AvMap* mp = j->ref; return ((const AvMapConv*)j->aux)->v(mp->vals->data + i * mp->vals->esz);
}
static void* av_dyn_to_map(AvJ* j, AvStr (*show)(void*), void* (*conv)(AvJ*), const AvMapConv* same, const char* want) {
  if (av_dyn_kind(j) == AVJ_NULL) return NULL;
  if (av_dyn_kind(j) == AVJ_REF && j->show == show) return j->ref;
  bool typed = av_dyn_kind(j) == AVJ_REF && j->n == -1 && j->aux && ((AvMap*)j->ref)->vals;
  if (!typed && av_dyn_kind(j) != AVJ_OBJ) av_dyn_mismatch(want, j);
  void* m = conv(j);
  if (same && av_dyn_kind(j) == AVJ_OBJ) {
    j->kind = AVJ_REF; j->ref = m; j->show = show; j->n = -1; j->aux = same; j->items = NULL; j->keys = NULL; j->is_int = 0;
  }
  return m;
}
/* `map`, `filter`, `find`, `any`, `all` and `reduce` on an array in an `any`. */
/* Language 0.8 phase B: also `sort` with a comparer and everything else an array has, below. */
static bool av_dyn_true(AvJ* j) { return av_dyn_kind(j) == AVJ_BOOL && j->b; } /* (as the interpreter: anything but `true` is false) */
static bool av_dyn_each(AvJ* r, const char* m, int argc, AvJ** argv, AvJ** out) {
  if (!(av_dyn_is_arr(r) || av_dyn_kind(r) == AVJ_ARR) || argc < 1) return false;
  /* The length is read again at each step: a lambda that changes the array is seen, as in the interpreter */
  if (!strcmp(m, "reduce") && argc == 2) {
    AvJ* acc = argv[1];
    for (int64_t i = 0; i < av_dyn_len_any(r); i++) acc = av_dyn_fn_call(argv[0], 2, acc, av_dyn_item(r, i));
    *out = acc; return true;
  }
  if (argc != 1) return false;
  if (!strcmp(m, "map") || !strcmp(m, "filter")) {
    bool keep = m[0] == 'f';
    int64_t n = av_dyn_len_any(r);
    AvJ* a = av_dyn_new(AVJ_ARR); a->items = av_alloc((size_t)(n ? n : 1) * sizeof *a->items); a->n = 0; a->i = n ? n : 1;
    for (int64_t i = 0; i < av_dyn_len_any(r); i++) {
      AvJ* x = av_dyn_item(r, i); AvJ* y = av_dyn_fn_call(argv[0], 1, x, NULL);
      if (a->n == a->i) { AvJ** ni = av_alloc((size_t)(a->i * 2) * sizeof *ni); memcpy(ni, a->items, (size_t)a->n * sizeof *ni); a->items = ni; a->i *= 2; }
      if (!keep) { a->items[a->n++] = y; av_wb(&y, sizeof y); } else if (av_dyn_true(y)) { a->items[a->n++] = x; av_wb(&x, sizeof x); }
    }
    *out = a; return true;
  }
  if (!strcmp(m, "each")) { /* (`forEach`: `av_dyn_call` gives the internal names) */
    for (int64_t i = 0; i < av_dyn_len_any(r); i++) av_dyn_fn_call(argv[0], 1, av_dyn_item(r, i), NULL);
    *out = NULL; return true;
  }
  int which = !strcmp(m, "find") ? 0 : !strcmp(m, "any") ? 1 : !strcmp(m, "all") ? 2 : !strcmp(m, "findIndex") ? 3 : !strcmp(m, "count") ? 4 : -1; /* (`some`, `every`) */
  if (which < 0) return false;
  int64_t count = 0;
  for (int64_t i = 0; i < av_dyn_len_any(r); i++) {
    AvJ* x = av_dyn_item(r, i);
    bool t = av_dyn_true(av_dyn_fn_call(argv[0], 1, x, NULL));
    if (which == 0 && t) { *out = x; return true; }
    if (which == 1 && t) { *out = av_dyn_bool(true); return true; }
    if (which == 2 && !t) { *out = av_dyn_bool(false); return true; }
    if (which == 3 && t) { *out = av_dyn_int(i); return true; }
    if (t) count++;
  }
  *out = which == 0 ? NULL : which == 3 ? av_dyn_int(-1) : which == 4 ? av_dyn_int(count) : av_dyn_bool(which == 2);
  return true;
}

typedef void (*AvDynTo)(AvJ*, void*);
static bool av_dyn_isarr(AvJ* r) { return av_dyn_kind(r) == AVJ_ARR || av_dyn_is_arr(r); }
static AvStr av_dyn_sarg(int argc, AvJ** argv, int i) { return i < argc && av_dyn_kind(argv[i]) == AVJ_STR ? argv[i]->s : (AvStr){ "", 0 }; }
static int64_t av_dyn_iarg(int argc, AvJ** argv, int i) { return i < argc && av_dyn_kind(argv[i]) == AVJ_NUM && argv[i]->is_int ? argv[i]->i : 0; }
static AvDynTo av_dyn_to_of(AvJ* r) {
  if (!r->aux) av_panic("this array cannot be changed through an `any` in native code");
  return (AvDynTo)r->aux;
}
static void av_dyn_put(AvJ* r, int64_t i, AvJ* x) {
  if (av_dyn_is_arr(r)) { AvArr* a = r->ref; av_dyn_to_of(r)(x, a->data + i * a->esz); av_wb(a->data + i * a->esz, (size_t)a->esz); }
  else { r->items[i] = x; av_wb(&x, sizeof x); }
}
static void av_dyn_push(AvJ* r, AvJ* x) {
  if (av_dyn_is_arr(r)) { AvArr* a = r->ref; void* t = av_alloc((size_t)(a->esz ? a->esz : 1)); av_dyn_to_of(r)(x, t); av_arr_push(a, t); return; }
  int64_t cap = r->i >= r->n && r->i > 0 ? r->i : r->n;
  if (r->n == cap) {
    int64_t nc = cap < 4 ? 4 : cap * 2; AvJ** ni = av_alloc((size_t)nc * sizeof *ni);
    if (r->n) memcpy(ni, r->items, (size_t)r->n * sizeof *ni);
    r->items = ni; r->i = nc;
  }
  r->items[r->n++] = x;
  av_wb(&x, sizeof x);
}
static AvJ* av_dyn_newarr(int64_t n) { AvJ* a = av_dyn_new(AVJ_ARR); a->items = av_alloc((size_t)(n ? n : 1) * sizeof *a->items); a->i = n ? n : 1; return a; }
/* A new array of the kind of `r` (a typed one around `a`). */
static AvJ* av_dyn_like(AvJ* r, AvArr* a) { AvJ* j = av_dyn_new(AVJ_REF); j->ref = a; j->show = r->show; j->elem = r->elem; j->aux = r->aux; return j; }
static AvJ* av_dyn_strarr(AvArr* a) {
  AvJ* r = av_dyn_newarr(a->len); r->n = a->len;
  for (int64_t i = 0; i < a->len; i++) r->items[i] = av_dyn_str(((AvStr*)a->data)[i]);
  return r;
}
/* The order of `sort` and `min` / `max`: whole numbers, numbers and strings each among their own, all else
 * equal. */
static int av_dyn_cmp(AvJ* x, AvJ* y) {
  int kx = av_dyn_kind(x), ky = av_dyn_kind(y);
  if (kx == AVJ_NUM && ky == AVJ_NUM && x->is_int && y->is_int) return x->i < y->i ? -1 : x->i > y->i;
  if (kx == AVJ_NUM && ky == AVJ_NUM && !x->is_int && !y->is_int) return x->num < y->num ? -1 : x->num > y->num;
  if (kx == AVJ_STR && ky == AVJ_STR) return av_str_cmp(x->s, y->s);
  return 0;
}
/* Does `x` go after `y` (a comparer's result above zero, or the default order)? */
static bool av_dyn_after(AvJ* x, AvJ* y, AvJ* f) {
  if (!f) return av_dyn_cmp(x, y) > 0;
  AvJ* c = av_dyn_fn_call(f, 2, x, y);
  if (av_dyn_kind(c) != AVJ_NUM) return false;
  return c->is_int ? c->i > 0 : c->num > 0;
}
static void av_dyn_msort(AvJ** v, AvJ** tmp, int64_t n, AvJ* f) {
  if (n <= 1) return;
  int64_t h = n / 2, i = 0, j = h, k = 0;
  av_dyn_msort(v, tmp, h, f); av_dyn_msort(v + h, tmp, n - h, f);
  while (i < h && j < n) { if (av_dyn_after(v[i], v[j], f)) tmp[k++] = v[j++]; else tmp[k++] = v[i++]; }
  while (i < h) tmp[k++] = v[i++];
  while (j < n) tmp[k++] = v[j++];
  memcpy(v, tmp, (size_t)k * sizeof *v);
  av_wb(v, (size_t)k * sizeof *v);
}
static void av_dyn_oob(int64_t len, int64_t i) { av_panicf("index out of bounds: the length is %lld but the index is %lld", (long long)len, (long long)i); }
static bool av_dyn_arr_call(AvJ* r, const char* m, int argc, AvJ** argv, AvJ** out) {
  int64_t n = av_dyn_len_any(r);
  bool typed = av_dyn_is_arr(r);
  #define AV_AM(name, k) (!strcmp(m, name) && argc == k)
  if (AV_AM("isEmpty", 0)) { *out = av_dyn_bool(n == 0); return true; }
  if (AV_AM("push", 1)) { av_dyn_push(r, argv[0]); *out = NULL; return true; }
  if (AV_AM("pop", 0)) {
    if (n == 0) av_panic("cannot pop from an empty array");
    AvJ* x = av_dyn_item(r, n - 1);
    if (typed) { AvArr* a = r->ref; a->len--; memset(a->data + a->len * a->esz, 0, (size_t)a->esz); } else r->items[--r->n] = NULL;
    *out = x; return true;
  }
  if (AV_AM("contains", 1)) { /* (`includes`) */
    for (int64_t i = 0; i < n; i++) if (av_dyn_same(av_dyn_item(r, i), argv[0])) { *out = av_dyn_bool(true); return true; }
    *out = av_dyn_bool(false); return true;
  }
  if (AV_AM("indexOf", 1)) {
    for (int64_t i = 0; i < n; i++) if (av_dyn_same(av_dyn_item(r, i), argv[0])) { *out = av_dyn_int(i); return true; }
    *out = av_dyn_int(-1); return true;
  }
  if (AV_AM("join", 1)) {
    AvBuf b = { 0 }; AvStr sep = av_dyn_show(argv[0]);
    for (int64_t i = 0; i < n; i++) { if (i) av_buf_add(&b, sep); av_dyn_write(&b, av_dyn_item(r, i), 0); }
    *out = av_dyn_str(av_buf_str(&b)); return true;
  }
  if (AV_AM("reverse", 0)) {
    if (typed) av_arr_reverse(r->ref);
    else { for (int64_t i = 0, j = n - 1; i < j; i++, j--) { AvJ* t = r->items[i]; r->items[i] = r->items[j]; r->items[j] = t; } av_wb(r->items, (size_t)n * sizeof *r->items); }
    *out = NULL; return true;
  }
  if (AV_AM("sum", 0)) {
    bool fl = false; /* one `number` among them makes the sum one */
    double fs = 0, lost = 0; uint64_t is = 0;
    for (int64_t i = 0; i < n; i++) {
      AvJ* x = av_dyn_item(r, i);
      if (av_dyn_kind(x) != AVJ_NUM) continue;
      if (!x->is_int) fl = true; else is += (uint64_t)x->i;
      av_sum_add(&fs, &lost, x->is_int ? (double)x->i : x->num);
    }
    *out = fl ? av_dyn_float(av_sum_end(fs, lost)) : av_dyn_int((int64_t)is); return true;
  }
  if (!strcmp(m, "sort") && argc <= 1) {
    AvJ** v = av_alloc((size_t)(n ? n : 1) * sizeof *v); AvJ** tmp = av_alloc((size_t)(n ? n : 1) * sizeof *tmp);
    for (int64_t i = 0; i < n; i++) v[i] = av_dyn_item(r, i);
    av_dyn_msort(v, tmp, n, argc ? argv[0] : NULL);
    if (av_dyn_len_any(r) < n) n = av_dyn_len_any(r); /* (a comparer that shrank the array) */
    for (int64_t i = 0; i < n; i++) av_dyn_put(r, i, v[i]);
    *out = NULL; return true;
  }
  if (AV_AM("first", 0)) { *out = n ? av_dyn_item(r, 0) : NULL; return true; }
  if (AV_AM("last", 0)) { *out = n ? av_dyn_item(r, n - 1) : NULL; return true; }
  if (AV_AM("at", 1)) { int64_t i = av_dyn_to_int(argv[0]); *out = av_dyn_index(r, av_dyn_int(i < 0 ? n + i : i)); return true; }
  if (AV_AM("copy", 0)) {
    if (typed) { AvArr* a = r->ref; *out = av_dyn_like(r, av_arr_lit(a->esz, a->len, a->data)); return true; }
    AvJ* c = av_dyn_newarr(n); c->n = n; memcpy(c->items, r->items, (size_t)n * sizeof *c->items); *out = c; return true;
  }
  if (AV_AM("clear", 0)) { if (typed) av_arr_clear_z(r->ref); else { memset(r->items, 0, (size_t)r->n * sizeof *r->items); r->n = 0; } *out = NULL; return true; }
  if (AV_AM("reserve", 1)) {
    int64_t k = av_dyn_iarg(argc, argv, 0);
    if (k < 0) av_panicf("the capacity of an array cannot be negative, not %lld%.0lld", (long long)k, 0LL);
    if (typed) av_arr_reserve(r->ref, k);
    *out = NULL; return true;
  }
  if (!strcmp(m, "min") || !strcmp(m, "max")) {
    if (argc != 0) return false;
    if (n == 0) av_panic(m[1] == 'i' ? "cannot take the min of an empty array" : "cannot take the max of an empty array");
    AvJ* best = av_dyn_item(r, 0);
    for (int64_t i = 1; i < n; i++) {
      AvJ* x = av_dyn_item(r, i); int o = av_dyn_cmp(x, best);
      if (m[1] == 'i' ? o < 0 : o > 0) best = x;
    }
    *out = best; return true;
  }
  if (!strcmp(m, "slice") && (argc == 1 || argc == 2)) {
    int64_t s = av_clampi(av_dyn_iarg(argc, argv, 0), n), e = argc > 1 ? av_clampi(av_dyn_iarg(argc, argv, 1), n) : n;
    if (e < s) e = s;
    if (typed) { *out = av_dyn_like(r, av_arr_slice(r->ref, s, e, 1)); return true; }
    AvJ* c = av_dyn_newarr(e - s); c->n = e - s; memcpy(c->items, r->items + s, (size_t)(e - s) * sizeof *c->items); *out = c; return true;
  }
  if (AV_AM("concat", 1)) {
    AvJ* c;
    if (typed) { AvArr* a = r->ref; c = av_dyn_like(r, av_arr_lit(a->esz, a->len, a->data)); }
    else { c = av_dyn_newarr(n); c->n = n; memcpy(c->items, r->items, (size_t)n * sizeof *c->items); }
    if (av_dyn_isarr(argv[0])) { int64_t k = av_dyn_len_any(argv[0]); for (int64_t i = 0; i < k; i++) av_dyn_push(c, av_dyn_item(argv[0], i)); }
    *out = c; return true;
  }
  if (AV_AM("insert", 2)) {
    int64_t i = av_dyn_iarg(argc, argv, 0);
    if (i < 0 || i > n) av_dyn_oob(n, i);
    av_dyn_push(r, argv[1]);
    if (typed) { AvArr* a = r->ref; memmove(a->data + (i + 1) * a->esz, a->data + i * a->esz, (size_t)((n - i) * a->esz)); av_wb(a->data + i * a->esz, (size_t)((n + 1 - i) * a->esz)); av_dyn_put(r, i, argv[1]); }
    else { memmove(r->items + i + 1, r->items + i, (size_t)(n - i) * sizeof *r->items); r->items[i] = argv[1]; av_wb(r->items + i, (size_t)(n + 1 - i) * sizeof *r->items); }
    *out = NULL; return true;
  }
  if (AV_AM("remove", 1)) {
    int64_t i = av_dyn_iarg(argc, argv, 0);
    if (i < 0 || i > n - 1) av_dyn_oob(n, i);
    AvJ* x = av_dyn_item(r, i);
    if (typed) { AvArr* a = r->ref; memmove(a->data + i * a->esz, a->data + (i + 1) * a->esz, (size_t)((n - 1 - i) * a->esz)); a->len--; av_wb(a->data + i * a->esz, (size_t)((n - 1 - i) * a->esz)); memset(a->data + a->len * a->esz, 0, (size_t)a->esz); }
    else { memmove(r->items + i, r->items + i + 1, (size_t)(n - 1 - i) * sizeof *r->items); r->items[--r->n] = NULL; av_wb(r->items + i, (size_t)(n - 1 - i) * sizeof *r->items); }
    *out = x; return true;
  }
  #undef AV_AM
  return false;
}
/* A typed `Set` held in an `any`: `add`, `has`, `delete`, `values`, `clear`, `len`, `isEmpty`. */
static bool av_dyn_tset_call(AvJ* r, const char* m, int argc, AvJ** argv, AvJ** out) {
  const AvMapConv* c = r->aux;
  AvMap* mp = r->ref;
  av_map_dense(mp); /* (entries are read by their place below) */
  int64_t ksz = mp->keys->esz;
  #define AV_SM(name, n) (strcmp(m, name) == 0 && argc == n)
  if (AV_SM("isEmpty", 0)) { *out = av_dyn_bool(mp->len == 0); return true; }
  if (AV_SM("clear", 0)) { av_map_clear(mp); *out = NULL; return true; }
  if (AV_SM("values", 0)) {
    AvJ* a = av_dyn_newarr(mp->len); a->n = mp->len;
    for (int64_t i = 0; i < mp->len; i++) a->items[i] = c->k(mp->keys->data + i * ksz);
    av_wb(a->items, (size_t)mp->len * sizeof(AvJ*));
    *out = a; return true;
  }
  if (AV_SM("add", 1)) { char* kb = av_alloc((size_t)ksz); c->tk(argv[0], kb); av_map_set(mp, kb, NULL); *out = NULL; return true; }
  if (AV_SM("has", 1) || AV_SM("delete", 1)) {
    int64_t at = -1;
    if (mp->kind == AV_KEY_ANY) at = av_map_find(mp, &argv[0]);
    else for (int64_t i = 0; i < mp->len && at < 0; i++) if (av_dyn_eq(c->k(mp->keys->data + i * ksz), argv[0])) at = i;
    *out = m[0] == 'h' ? av_dyn_bool(at >= 0) : av_dyn_bool(at >= 0 && av_map_delete(mp, mp->keys->data + at * ksz));
    return true;
  }
  #undef AV_SM
  return false;
}
/* A Map parsed from JSON (AVJ_OBJ: string keys, `keys` and `items`): `set`, `delete`, `clear` (the others are
 * in `av_dyn_call`). */
static bool av_dyn_obj_call(AvJ* r, const char* m, int argc, AvJ** argv, AvJ** out) {
  #define AV_OM(name, n) (strcmp(m, name) == 0 && argc == n)
  if (AV_OM("clear", 0)) { r->n = 0; r->keys = NULL; r->items = NULL; *out = NULL; return true; }
  if (AV_OM("set", 2)) { av_dyn_set_index(r, argv[0], argv[1]); *out = NULL; return true; }
  if (AV_OM("delete", 1)) {
    int64_t at = -1;
    if (av_dyn_kind(argv[0]) == AVJ_STR) for (int64_t i = 0; i < r->n && at < 0; i++) if (av_str_eq(r->keys[i], argv[0]->s)) at = i;
    if (at >= 0) {
      AvStr* keys = av_alloc((size_t)(r->n > 1 ? r->n - 1 : 1) * sizeof *keys); AvJ** items = av_alloc((size_t)(r->n > 1 ? r->n - 1 : 1) * sizeof *items);
      for (int64_t i = 0, k = 0; i < r->n; i++) if (i != at) { keys[k] = r->keys[i]; items[k] = r->items[i]; k++; }
      av_wb(keys, (size_t)(r->n - 1) * sizeof *keys); /* (`items` is the block made last) */
      r->keys = keys; r->items = items; r->n--;
    }
    *out = av_dyn_bool(at >= 0); return true;
  }
  #undef AV_OM
  return false;
}
/* The string methods that give a new string, a position or an array of strings. */
static bool av_dyn_str_call(AvJ* r, const char* m, int argc, AvJ** argv, AvJ** out) {
  AvStr s = r->s;
  #define AV_TM(name, lo, hi) (!strcmp(m, name) && argc >= lo && argc <= hi)
  if (AV_TM("indexOf", 1, 1)) { *out = av_dyn_int(av_sindex(s, av_dyn_sarg(argc, argv, 0))); return true; }
  if (AV_TM("lastIndexOf", 1, 1)) { *out = av_dyn_int(av_slastindex(s, av_dyn_sarg(argc, argv, 0))); return true; }
  if (AV_TM("split", 0, 1)) { *out = av_dyn_strarr(av_split(s, av_dyn_sarg(argc, argv, 0))); return true; }
  if (AV_TM("chars", 0, 0)) { *out = av_dyn_strarr(av_chars(s)); return true; }
  if (AV_TM("lines", 0, 0)) { *out = av_dyn_strarr(av_lines(s)); return true; }
  if (AV_TM("slice", 1, 2)) { *out = av_dyn_str(av_sslice(s, av_dyn_iarg(argc, argv, 0), av_dyn_iarg(argc, argv, 1), argc > 1)); return true; }
  if (AV_TM("trimStart", 0, 0)) { *out = av_dyn_str(av_trim_start(s)); return true; }
  if (AV_TM("trimEnd", 0, 0)) { *out = av_dyn_str(av_trim_end(s)); return true; }
  if (AV_TM("padStart", 1, 2) || AV_TM("padEnd", 1, 2)) {
    *out = av_dyn_str(av_pad(s, av_dyn_iarg(argc, argv, 0), argc > 1 ? av_dyn_sarg(argc, argv, 1) : AV_S(" "), m[3] == 'S')); return true;
  }
  if (AV_TM("repeat", 1, 1)) { *out = av_dyn_str(av_repeat(s, av_dyn_iarg(argc, argv, 0))); return true; }
  #undef AV_TM
  return false;
}
/* The hint after an old name in a panic, such as ` (now `findIndex`)`. */
static const char* av_dyn_hint(const char* m) {
#ifdef AV_OLD_NAMES
  static const char* const t[][2] = { AV_OLD_NAMES {0, 0} };
  for (int i = 0; t[i][0]; i++) if (!strcmp(t[i][0], m)) return t[i][1];
#endif
  (void)m; return "";
}
/* Methods callable on an `any` value in native code. */
/* The internal name of a built-in method called by its TypeScript name. */
static const char* av_dyn_old_name(AvJ* r, const char* m) {
  bool str = av_dyn_kind(r) == AVJ_STR, arr = av_dyn_kind(r) == AVJ_ARR || av_dyn_is_arr(r);
  if (str) {
    if (!strcmp(m, "toUpperCase")) return "upper";
    if (!strcmp(m, "toLowerCase")) return "lower";
    if (!strcmp(m, "includes")) return "contains";
    if (!strcmp(m, "replaceAll")) return "replace";
    if (!strcmp(m, "codePointAt")) return "codeAt";
  }
  if (arr) {
    if (!strcmp(m, "includes")) return "contains";
    if (!strcmp(m, "forEach")) return "each";
    if (!strcmp(m, "some")) return "any";
    if (!strcmp(m, "every")) return "all";
  }
  return m;
}
/* The names language 0.8 renamed, when they are not methods of a value. */
static bool av_dyn_retired(const char* m) {
  static const char* old[] = { "len", "upper", "lower", "contains", "replace", "codeAt", "each", "any", "all", NULL };
  for (int i = 0; old[i]; i++) if (!strcmp(old[i], m)) return true;
  return false;
}
static AvJ* av_dyn_call(AvJ* r, const char* m, int argc, AvJ** argv) {
  int k = av_dyn_kind(r);
  if (av_dyn_retired(m)) {
    char b[160]; snprintf(b, sizeof b, "cannot call `%s`%s on %s", m, av_dyn_hint(m), av_dyn_kind_name(r));
    av_panic(b);
  }
  m = av_dyn_old_name(r, m);
  { AvJ* out; if (av_dyn_each(r, m, argc, argv, &out)) return out; }
  { AvJ* out; if (k == AVJ_REF && r->n == -1 && r->aux && av_dyn_tmap_call(r, m, argc, argv, &out)) return out; }
  #define AV_DM(name, n) (strcmp(m, name) == 0 && argc == n)
  if (k == AVJ_REF && r->n == -2) {
    { AvJ* out; if (r->aux && av_dyn_tset_call(r, m, argc, argv, &out)) return out; }
    if (AV_DM("isEmpty", 0)) return av_dyn_bool(((AvMap*)r->ref)->len == 0);
  }
  if (av_dyn_isarr(r)) { AvJ* out; if (av_dyn_arr_call(r, m, argc, argv, &out)) return out; }
  if (k == AVJ_OBJ) { AvJ* out; if (av_dyn_obj_call(r, m, argc, argv, &out)) return out; }
  if (k == AVJ_STR) { AvJ* out; if (av_dyn_str_call(r, m, argc, argv, &out)) return out; }
  if (k == AVJ_STR && AV_DM("at", 1)) {
    int64_t i = av_dyn_to_int(argv[0]);
    return av_dyn_str(av_sidx(r->s, i < 0 ? av_slen(r->s) + i : i));
  }
  if (k == AVJ_OBJ) {
    /* A key that is not a string is not in a JSON map: null / false, as in the interpreter */
    if (AV_DM("get", 1)) return av_dyn_kind(argv[0]) == AVJ_STR ? av_dyn_key(r, argv[0]->s) : NULL;
    if (AV_DM("has", 1)) { if (av_dyn_kind(argv[0]) != AVJ_STR) return av_dyn_bool(false); for (int64_t i = 0; i < r->n; i++) if (av_str_eq(r->keys[i], argv[0]->s)) return av_dyn_bool(true); return av_dyn_bool(false); }
    if (AV_DM("isEmpty", 0)) return av_dyn_bool(r->n == 0);
    if (AV_DM("keys", 0)) return av_dyn_strs(r->keys, r->n);
    if (AV_DM("values", 0)) { AvJ* a = av_dyn_newarr(r->n); a->n = r->n; memcpy(a->items, r->items, (size_t)r->n * sizeof *a->items); return a; }
  } else if (k == AVJ_STR) {
    if (AV_DM("isEmpty", 0)) return av_dyn_bool(r->s.len == 0);
    if (AV_DM("upper", 0)) return av_dyn_str(av_upper(r->s));
    if (AV_DM("lower", 0)) return av_dyn_str(av_lower(r->s));
    if (AV_DM("contains", 1)) return av_dyn_bool(av_contains(r->s, av_dyn_to_str(argv[0])));
    if (AV_DM("replace", 2)) return av_dyn_str(av_replace(r->s, av_dyn_to_str(argv[0]), av_dyn_to_str(argv[1])));
    if (AV_DM("codeAt", 1)) return av_dyn_int(av_code_at(r->s, av_dyn_to_int(argv[0])));
    if (AV_DM("trim", 0)) return av_dyn_str(av_trim(r->s));
    if (AV_DM("startsWith", 1)) return av_dyn_bool(av_starts(r->s, av_dyn_to_str(argv[0])));
    if (AV_DM("endsWith", 1)) return av_dyn_bool(av_ends(r->s, av_dyn_to_str(argv[0])));
  }
  #undef AV_DM
  /* A method strings, arrays and maps do not have, or one native code does not do on an `any`. */
  {
    static const char* arr[] = { "len", "push", "pop", "map", "filter", "each", "contains", "join", "reverse", "sum", "sort", "indexOf", "isEmpty", "first", "last", "slice", "concat", "insert", "remove", "find", "findIndex", "any", "all", "count", "reduce", "copy", "clear", "min", "max", "at", "reserve", NULL };
    static const char* map[] = { "len", "isEmpty", "get", "set", "has", "delete", "keys", "values", "clear", NULL };
    static const char* set[] = { "len", "isEmpty", "add", "has", "delete", "values", "clear", NULL };
    static const char* str[] = { "len", "upper", "lower", "trim", "contains", "startsWith", "endsWith", "split", "replace", "repeat", "chars", "indexOf", "isEmpty", "slice", "lastIndexOf", "trimStart", "trimEnd", "padStart", "padEnd", "lines", "codeAt", "at", NULL };
    const char** known = k == AVJ_STR ? str : (k == AVJ_ARR || av_dyn_is_arr(r)) ? arr : (k == AVJ_OBJ || (k == AVJ_REF && r->n == -1)) ? map : (k == AVJ_REF && r->n == -2) ? set : NULL;
    bool have = false;
    for (int i = 0; known && known[i]; i++) if (!strcmp(known[i], m)) have = true;
    char b[160];
    if (have) snprintf(b, sizeof b, "method `%s` is not available on %s held in an `any` in native code", m, av_dyn_kind_name(r));
    else snprintf(b, sizeof b, "cannot call `%s`%s on %s", m, av_dyn_hint(m), av_dyn_kind_name(r));
    av_panic(b);
  }
  return NULL;
}
/* op: 0 + 1 - 2 * 3 / 4 % 5 < 6 <= 7 > 8 >= 9 & 10 | 11 ^ 12 << 13 >> 14 >>>. */
static AvJ* av_dyn_binop(int op, AvJ* a, AvJ* b) {
  /* Op 15 is `**` */
  if (op >= 9 && op <= 14) {
    /* Bit operators: both sides must be whole numbers (treated as 64-bit integers). */
    int64_t x = av_dyn_to_int(a), y = av_dyn_to_int(b);
    switch (op) {
      case 9: return av_dyn_int(x & y); case 10: return av_dyn_int(x | y); case 11: return av_dyn_int(x ^ y);
      case 12: return av_dyn_int((int64_t)((uint64_t)x << (y & 63)));
      case 13: return av_dyn_int(x >> (y & 63));
      default: return av_dyn_int((int64_t)((uint64_t)x >> (y & 63)));
    }
  }
  if (op == 0 && av_dyn_kind(a) == AVJ_STR && av_dyn_kind(b) == AVJ_STR) return av_dyn_str(av_concat(a->s, b->s));
  if (op >= 5 && op <= 8 && av_dyn_kind(a) == AVJ_STR && av_dyn_kind(b) == AVJ_STR) {
    int64_t n = a->s.len < b->s.len ? a->s.len : b->s.len;
    int c = memcmp(a->s.p, b->s.p, (size_t)n);
    if (c == 0) c = a->s.len < b->s.len ? -1 : a->s.len > b->s.len ? 1 : 0;
    return av_dyn_bool(op == 5 ? c < 0 : op == 6 ? c <= 0 : op == 7 ? c > 0 : c >= 0);
  }
  if (av_dyn_kind(a) != AVJ_NUM) av_dyn_mismatch("a number", a);
  if (av_dyn_kind(b) != AVJ_NUM) av_dyn_mismatch("a number", b);
  /* Two integers: integer arithmetic; a `number` among them keeps the result a `number`, as on x86 */
  if (a->is_int && b->is_int) {
    int64_t x = av_dyn_ival(a), y = av_dyn_ival(b);
    if (op == 15) return av_dyn_int(av_ipow(x, y)); /* `**`, as on typed integers */
    switch (op) {
      case 0: return av_dyn_int(x + y); case 1: return av_dyn_int(x - y); case 2: return av_dyn_int(x * y);
      case 3: if (y == 0) av_panic("attempt to divide by zero"); return av_dyn_int(x / y);
      case 4: if (y == 0) av_panic("attempt to calculate the remainder with a divisor of zero"); return av_dyn_int(x % y);
      case 5: return av_dyn_bool(x < y); case 6: return av_dyn_bool(x <= y); case 7: return av_dyn_bool(x > y); default: return av_dyn_bool(x >= y);
    }
  }
  double x = av_dyn_to_float(a), y = av_dyn_to_float(b);
  if (op == 15) return av_dyn_float(av_lm_pow(x, y));
  switch (op) {
    case 0: return av_dyn_float(x + y); case 1: return av_dyn_float(x - y); case 2: return av_dyn_float(x * y);
    case 3: return av_dyn_float(x / y); case 4: return av_dyn_float(fmod(x, y));
    case 5: return av_dyn_bool(x < y); case 6: return av_dyn_bool(x <= y); case 7: return av_dyn_bool(x > y); default: return av_dyn_bool(x >= y);
  }
}
/* `-a` on an `any` (an integer stays one). */
static AvJ* av_dyn_neg(AvJ* a) {
  if (av_dyn_kind(a) != AVJ_NUM) av_dyn_mismatch("a number", a);
  return a->is_int ? av_dyn_int(av_neg(av_dyn_ival(a))) : av_dyn_float(-a->num);
}
/* The elements a `for ... of` loop walks. */
static AvJ* av_dyn_iter(AvJ* j) {
  if (av_dyn_is_arr(j)) {
    /* The elements as they are when the loop starts */
    int64_t n = av_dyn_arr_len(j);
    AvJ* a = av_dyn_new(AVJ_ARR); a->n = n; a->items = av_alloc((size_t)(n ? n : 1) * sizeof *a->items);
    for (int64_t i = 0; i < n; i++) a->items[i] = av_dyn_arr_at(j, i);
    av_wb(a->items, (size_t)n * sizeof *a->items);
    return a;
  }
  if (av_dyn_kind(j) == AVJ_ARR) return j;
  /* A string: its characters; anything else but an array stops, as on the other targets. */
  if (av_dyn_kind(j) == AVJ_STR) {
    AvJ* a = av_dyn_new(AVJ_ARR); a->n = 0; a->items = av_alloc((size_t)(j->s.len ? j->s.len : 1) * sizeof *a->items);
    for (int64_t k = 0; k < j->s.len;) {
      int64_t n = av_u8at(j->s, k);
      a->items[a->n++] = av_dyn_str((AvStr){ j->s.p + k, n });
      k += n;
    }
    av_wb(a->items, (size_t)a->n * sizeof *a->items);
    return a;
  }
  char b[96]; snprintf(b, sizeof b, "cannot loop over %s", av_dyn_kind_name(j));
  av_panic(b);
  return NULL;
}

#ifdef AEVIUM_FREESTANDING
static void av_init(void) {
  av_gc_root(&av_fail_msg, sizeof av_fail_msg);
  av_gc_root(&av_thrown, sizeof av_thrown);
  av_gc_root(&av_app_p, sizeof av_app_p);
}
#else
#ifdef __wasi__
/* WebAssembly has no signals: an invalid memory access stops the program in the runtime. */
#define SIGSEGV 11
#define signal(sig, handler) ((void)(handler))
#else
#include <signal.h>
#endif
/* A crash in generated code: keep what was printed so far and say what happened. */
static void av_on_crash(int sig) {
  (void)sig;
  av_flush();
  fputs("\nfatal: the program crashed with an invalid memory access.\nThis is a bug in Aevium's native backend, not in your program; it runs correctly with `av <file>.av`. Please report it.\n", stderr);
  _Exit(101);
}
static void av_init(void) {
  signal(SIGSEGV, av_on_crash);
  av_gc_root(&av_exec_out, sizeof av_exec_out);
  av_gc_root(&av_exec_err, sizeof av_exec_err);
  av_gc_root(&av_fail_msg, sizeof av_fail_msg);
  av_gc_root(&av_thrown, sizeof av_thrown);
  av_gc_root(av_app, sizeof av_app);
#ifdef _WIN32
  SetConsoleOutputCP(65001);
  /* File names given to the C library are then read as UTF-8, not in the system's code page. */
  setlocale(LC_CTYPE, ".UTF8");
  _setmode(_fileno(stdout), _O_BINARY); /* same "
" output as the other targets */
  void* h = GetStdHandle((unsigned long)-12);
  unsigned long mode = 0;
  if (GetConsoleMode(h, &mode)) SetConsoleMode(h, mode | 0x0004);
#endif
}
#endif /* AEVIUM_FREESTANDING */

/* Several processors: what the kernel's SMP library calls. Real on x86-64 kernels; everywhere else
 * they do nothing. */
#ifdef AV_SMP
/* What a starting core needs before it can run compiled code: set by `av_smp_prepare`, read by
 * `av_smp_ap_start` (one core starts at a time). */
static struct { int64_t index, gdt, idt, code, data, tss, entry; } av_smp_boot;
void av_smp_ap_start(void);
int64_t av_smp_supported(void) { return 1; }
int64_t av_smp_max(void) { return AEVIUM_MAX_CPUS; }
/* The address of core `index`'s block (its `%gs` base), 0 when there is no such block. */
int64_t av_smp_block(int64_t index) { return index >= 0 && index < AEVIUM_MAX_CPUS ? (int64_t)(intptr_t)&av_cpus[index] : 0; }
int64_t av_smp_core(void) { return av_smp_on ? av_cpu()->index : 0; }
int64_t av_smp_collections(void) { return (int64_t)av_gc_runs; }
int64_t av_smp_nmi_address(void) { return (int64_t)(intptr_t)av_smp_nmi; }
static void av_smp_set_gs(void* base) {
  uint64_t v = (uint64_t)(uintptr_t)base;
  __asm__ volatile("wrmsr" : : "c"((uint32_t)0xC0000101), "a"((uint32_t)v), "d"((uint32_t)(v >> 32)));
}
/* The core that calls it (the one the computer started on) becomes core 0: its block, its `%gs` base, and
 * from here on the locks and the stopping of cores are in use. */
void av_smp_begin(int64_t apic, int64_t apic_id) {
  if (av_smp_on) return;
  AvCpu* c = &av_cpus[0];
  c->ctx = av_ctx_cur; c->self = c; c->index = 0; c->apic_id = apic_id;
  av_smp_apic = (uintptr_t)apic;
  av_smp_set_gs(c);
  c->online = 1;
  av_smp_on = 1;
}
/* Gets core `index` ready to start: its block, and the record of the stack it starts on (`stack_lo` ..
 * `stack_hi`). */
int64_t av_smp_prepare(int64_t index, int64_t apic_id, int64_t stack_lo, int64_t stack_hi, int64_t gdt, int64_t idt, int64_t code, int64_t data, int64_t tss, int64_t entry) {
  if (!av_smp_on || index <= 0 || index >= AEVIUM_MAX_CPUS) return 0;
  AV_RT_LOCK();
  AvCpu* c = &av_cpus[index];
  AvStack* s = av_stk_new((char*)(uintptr_t)stack_lo, (char*)(uintptr_t)stack_hi);
  s->first = (int)index + 1;
  c->ctx = s; c->self = c; c->index = index; c->apic_id = apic_id;
  c->online = 0; c->stop_req = 0; c->parked = 0; c->zombie = NULL;
  if (index >= av_smp_n) av_smp_n = (int)index + 1;
  av_smp_boot.index = index; av_smp_boot.gdt = gdt; av_smp_boot.idt = idt;
  av_smp_boot.code = code; av_smp_boot.data = data; av_smp_boot.tss = tss; av_smp_boot.entry = entry;
  AV_RT_UNLOCK();
  return (int64_t)(intptr_t)av_smp_ap_start;
}
/* Where a started core arrives in 64-bit code: the segment and interrupt tables, its `%gs` base, then the
 * entry function. */
__attribute__((noinline, used)) void av_smp_ap_start(void) {
  __asm__ volatile("lgdt (%0)" : : "r"((void*)(uintptr_t)av_smp_boot.gdt) : "memory");
  __asm__ volatile("movw %w0, %%ds\n" "movw %w0, %%es\n" "movw %w0, %%ss\n" "movw %w0, %%fs\n" "movw %w0, %%gs\n"
                   "pushq %1\n" "leaq 1f(%%rip), %%rax\n" "pushq %%rax\n" "lretq\n" "1:"
                   : : "r"((uint64_t)av_smp_boot.data), "r"((uint64_t)av_smp_boot.code) : "rax", "memory");
  if (av_smp_boot.tss) __asm__ volatile("ltr %w0" : : "r"((uint64_t)av_smp_boot.tss));
  __asm__ volatile("lidt (%0)" : : "r"((void*)(uintptr_t)av_smp_boot.idt) : "memory");
  av_smp_set_gs(&av_cpus[av_smp_boot.index]);
  ((void (*)(void))(uintptr_t)av_smp_boot.entry)();
  for (;;) __asm__ volatile("sti\n" "hlt");
}
/* The calling core is ready (its tables, its `%gs` base): from now on a collection stops it too, so it may
 * make strings, arrays and objects. */
void av_smp_online(void) {
  if (!av_smp_on) return;
  AV_RT_LOCK();
  av_cpu()->online = 1;
  AV_RT_UNLOCK();
}
#else
int64_t av_smp_supported(void) { return 0; }
int64_t av_smp_max(void) { return 1; }
int64_t av_smp_block(int64_t index) { (void)index; return 0; }
int64_t av_smp_core(void) { return 0; }
int64_t av_smp_collections(void) { return 0; }
int64_t av_smp_nmi_address(void) { return 0; }
void av_smp_begin(int64_t apic, int64_t apic_id) { (void)apic; (void)apic_id; }
int64_t av_smp_prepare(int64_t index, int64_t apic_id, int64_t stack_lo, int64_t stack_hi, int64_t gdt, int64_t idt, int64_t code, int64_t data, int64_t tss, int64_t entry) {
  (void)index; (void)apic_id; (void)stack_lo; (void)stack_hi; (void)gdt; (void)idt; (void)code; (void)data; (void)tss; (void)entry;
  return 0;
}
void av_smp_online(void) {}
#endif
