/* Aevium native runtime: callbacks that C calls on threads it made itself. Added only to a hosted program
 * that passes a function to C (`mem.callback`, `fnptr`), so the C of every other program is unchanged. */
#if defined(_MSC_VER)
#define AV_ML_TLS __declspec(thread)
#else
#define AV_ML_TLS __thread
#endif
/* 1: the main thread; 2: a thread C made, running a callback as the main task; 3: a thread C made, with a heap of its own; 0: any other. */
static AV_ML_TLS int av_ml_mine = 0;
/* Fibers (`internal.fiber`) run on the main thread and on the threads of tasks, never on a thread C made (2,
 * 3): it runs one call of a callback, on a stack of its own, and as the main task it has the main thread's
 * fiber records. */
#define AV_FIB_THREAD(what) \
  if (av_ml_mine >= 2) av_panic(what ": a callback on a thread C made cannot use fibers (they run on the main thread and on the threads of tasks)")
/* The main thread's stack while a callback runs as the main task: from where its C call left it. */
static char* volatile av_ml_lo = NULL;
static char* volatile av_ml_hi = NULL;
static int av_ml_on = 0; /* `main` started (`av_ml_init`) */
/* The heap a span belongs to (its `owner`): with tasks the address of a thread's `av_pg`. */
#ifdef AV_TASKS
static void* av_ml_pg = NULL;
#define AV_ML_PG (av_ml_mine == 2 ? av_ml_pg : (void*)&(av_pg))
#else
#define AV_ML_PG ((void*)&(av_pg))
#endif
/* From here on: emitted after the declarations of the tasks. */
/* The main thread's side costs no locked instruction where the other side can make every thread of the
 * process pass a memory barrier. */
#if defined(_MSC_VER) && !defined(__clang__)
#include <intrin.h>
#define av_ml_xchg(p, v) _InterlockedExchange((volatile long*)(p), (long)(v))
#define av_ml_add(p, v) _InterlockedExchangeAdd((volatile long*)(p), (long)(v))
#if defined(_M_ARM64)
#define av_ml_load(p) _InterlockedOr((volatile long*)(p), 0)
#define av_ml_store(p, v) ((void)_InterlockedExchange((volatile long*)(p), (long)(v)))
#define AV_ML_NO_FLUSH 1
#else
/* x86 and x64: volatile reads and writes are acquires and releases. */
#define av_ml_load(p) (*(volatile long*)(p))
#define av_ml_store(p, v) (*(volatile long*)(p) = (long)(v))
#endif
#else
#define av_ml_xchg(p, v) __atomic_exchange_n((p), (v), __ATOMIC_SEQ_CST)
#define av_ml_add(p, v) __atomic_fetch_add((p), (v), __ATOMIC_SEQ_CST)
#define av_ml_load(p) __atomic_load_n((p), __ATOMIC_ACQUIRE)
#define av_ml_store(p, v) __atomic_store_n((p), (v), __ATOMIC_RELEASE)
#endif
#ifdef _WIN32
#ifndef AV_ML_NO_FLUSH
__declspec(dllimport) void __stdcall FlushProcessWriteBuffers(void);
static int av_ml_flush_start(void) { return 1; }
static void av_ml_flush(void) { FlushProcessWriteBuffers(); }
#endif
#elif defined(__linux__)
#include <sys/syscall.h>
#ifdef SYS_membarrier
long syscall(long number, ...);
/* MEMBARRIER_CMD_REGISTER_PRIVATE_EXPEDITED, then MEMBARRIER_CMD_PRIVATE_EXPEDITED: Linux 4.14. */
static int av_ml_flush_start(void) { return syscall(SYS_membarrier, 16, 0) == 0; }
static void av_ml_flush(void) { syscall(SYS_membarrier, 8, 0); }
#else
#define AV_ML_NO_FLUSH 1
#endif
#else
#define AV_ML_NO_FLUSH 1
#endif
#ifdef AV_ML_NO_FLUSH
static int av_ml_flush_start(void) { return 0; }
static void av_ml_flush(void) {}
#endif
#ifndef AV_TASKS
#ifdef _WIN32
typedef struct { void* p; } AvMutex;
typedef struct { void* p; } AvCond;
__declspec(dllimport) void __stdcall AcquireSRWLockExclusive(AvMutex*);
__declspec(dllimport) void __stdcall ReleaseSRWLockExclusive(AvMutex*);
__declspec(dllimport) int __stdcall SleepConditionVariableSRW(AvCond*, AvMutex*, unsigned long, unsigned long);
__declspec(dllimport) void __stdcall WakeAllConditionVariable(AvCond*);
#define AV_MUTEX_INIT { NULL }
#else
#include <pthread.h>
typedef pthread_mutex_t AvMutex;
typedef pthread_cond_t AvCond;
#define AV_MUTEX_INIT PTHREAD_MUTEX_INITIALIZER
#endif
#endif
static volatile long av_ml_c = 0;      /* the main thread is in C (written by it only) */
static volatile long av_ml_wants = 0;  /* threads C made that wait to run as the main task or run so */
static volatile long av_ml_guest = 0;  /* one of them runs (changed under av_ml_mu) */
static int av_ml_light = 0;            /* `av_ml_flush` works: the main thread's side is plain stores */
static AvMutex av_ml_mu = AV_MUTEX_INIT;
#ifdef _WIN32
static AvCond av_ml_cv = { NULL };
static void av_ml_mu_lock(void) { AcquireSRWLockExclusive(&av_ml_mu); }
static void av_ml_mu_unlock(void) { ReleaseSRWLockExclusive(&av_ml_mu); }
static void av_ml_cwait(int ms) { SleepConditionVariableSRW(&av_ml_cv, &av_ml_mu, ms < 0 ? 0xFFFFFFFFul : (unsigned long)ms, 0); }
static void av_ml_cwake(void) { WakeAllConditionVariable(&av_ml_cv); }
#else
#include <time.h>
static AvCond av_ml_cv = PTHREAD_COND_INITIALIZER;
static void av_ml_mu_lock(void) { pthread_mutex_lock(&av_ml_mu); }
static void av_ml_mu_unlock(void) { pthread_mutex_unlock(&av_ml_mu); }
static void av_ml_cwait(int ms) {
  if (ms < 0) { pthread_cond_wait(&av_ml_cv, &av_ml_mu); return; }
  struct timespec ts; clock_gettime(CLOCK_REALTIME, &ts);
  ts.tv_nsec += (long)ms * 1000000L;
  if (ts.tv_nsec >= 1000000000L) { ts.tv_sec++; ts.tv_nsec -= 1000000000L; }
  pthread_cond_timedwait(&av_ml_cv, &av_ml_mu, &ts);
}
static void av_ml_cwake(void) { pthread_cond_broadcast(&av_ml_cv); }
#endif
/* `av_ml_c` = v; then, when a thread C made waits or runs: 1, it is woken; 0, the slow way: after letting a
 * waiting one have its turn, until none runs. */
static AV_NOINLINE void av_ml_main_slow(long v) {
  av_ml_mu_lock();
  if (v) av_ml_cwake();
  else {
    if (!av_ml_guest && av_ml_load(&av_ml_wants)) { av_ml_c = 1; av_ml_cwake(); av_ml_cwait(1); av_ml_c = 0; }
    while (av_ml_guest) av_ml_cwait(-1);
  }
  av_ml_mu_unlock();
}
static inline void av_ml_main_set(long v) {
  if (av_ml_light) av_ml_store(&av_ml_c, v);
  else av_ml_xchg(&av_ml_c, v);
  /* The read stays after the store: not moved by the compiler */
#if defined(_MSC_VER) && !defined(__clang__)
  _ReadWriteBarrier();
#else
  __asm__ volatile("" : : : "memory");
#endif
  if (av_ml_load(&av_ml_wants)) av_ml_main_slow(v);
}
/* Waits until the main thread is in C and no other such thread runs as the main task, then runs as it. */
static AV_NOINLINE void av_ml_enter(void) {
  av_ml_mu_lock();
  av_ml_add(&av_ml_wants, 1);
  if (av_ml_light) av_ml_flush();
  while (!av_ml_load(&av_ml_c) || av_ml_guest) av_ml_cwait(-1);
  av_ml_guest = 1;
  av_ml_mu_unlock();
}
static AV_NOINLINE void av_ml_leave(void) {
  av_ml_mu_lock();
  av_ml_guest = 0;
  av_ml_add(&av_ml_wants, -1);
  av_ml_cwake();
  av_ml_mu_unlock();
}
/* What an extern call of the main thread keeps in its frame: the callee-saved registers and the range it
 * replaced. */
typedef struct { union { jmp_buf jb; void* w[224 / sizeof(void*)]; } regs; char* lo; char* hi; } AvMlSave;
/* The registers a compiler may keep a value in across a call. */
#if defined(__GNUC__) && defined(__x86_64__) && defined(_WIN32)
#define AV_ML_REGS(s) __asm__ volatile("movq %%rbx, 0(%0)\n\tmovq %%rbp, 8(%0)\n\tmovq %%r12, 16(%0)\n\tmovq %%r13, 24(%0)\n\tmovq %%r14, 32(%0)\n\tmovq %%r15, 40(%0)\n\tmovq %%rsi, 48(%0)\n\tmovq %%rdi, 56(%0)\n\t" \
  "movdqu %%xmm6, 64(%0)\n\tmovdqu %%xmm7, 80(%0)\n\tmovdqu %%xmm8, 96(%0)\n\tmovdqu %%xmm9, 112(%0)\n\tmovdqu %%xmm10, 128(%0)\n\tmovdqu %%xmm11, 144(%0)\n\tmovdqu %%xmm12, 160(%0)\n\tmovdqu %%xmm13, 176(%0)\n\tmovdqu %%xmm14, 192(%0)\n\tmovdqu %%xmm15, 208(%0)" : : "r"((s)->regs.w) : "memory")
#elif defined(__GNUC__) && defined(__x86_64__)
#define AV_ML_REGS(s) __asm__ volatile("movq %%rbx, 0(%0)\n\tmovq %%rbp, 8(%0)\n\tmovq %%r12, 16(%0)\n\tmovq %%r13, 24(%0)\n\tmovq %%r14, 32(%0)\n\tmovq %%r15, 40(%0)" : : "r"((s)->regs.w) : "memory")
#elif defined(__GNUC__) && defined(__i386__)
#define AV_ML_REGS(s) __asm__ volatile("movl %%ebx, 0(%0)\n\tmovl %%esi, 4(%0)\n\tmovl %%edi, 8(%0)\n\tmovl %%ebp, 12(%0)" : : "r"((s)->regs.w) : "memory")
#elif defined(__GNUC__) && defined(__aarch64__)
#define AV_ML_REGS(s) __asm__ volatile("stp x19, x20, [%0]\n\tstp x21, x22, [%0, #16]\n\tstp x23, x24, [%0, #32]\n\tstp x25, x26, [%0, #48]\n\tstp x27, x28, [%0, #64]\n\tstr x29, [%0, #80]\n\t" \
  "stp d8, d9, [%0, #88]\n\tstp d10, d11, [%0, #104]\n\tstp d12, d13, [%0, #120]\n\tstp d14, d15, [%0, #136]" : : "r"((s)->regs.w) : "memory")
#elif defined(_MSC_VER) && defined(_M_X64)
/* MSVC has no inline assembly for x64: these bytes store the registers a call must keep at [rcx]. */
#pragma section(".text")
__declspec(allocate(".text")) static const unsigned char av_ml_regs_code[] = {
  0x48, 0x89, 0x19, 0x48, 0x89, 0x69, 0x08, 0x48, 0x89, 0x71, 0x10, 0x48, 0x89, 0x79, 0x18, 0x4C, 0x89, 0x61, 0x20,
  0x4C, 0x89, 0x69, 0x28, 0x4C, 0x89, 0x71, 0x30, 0x4C, 0x89, 0x79, 0x38,
  0xF3, 0x0F, 0x7F, 0x71, 0x40, 0xF3, 0x0F, 0x7F, 0x79, 0x50, 0xF3, 0x44, 0x0F, 0x7F, 0x41, 0x60, 0xF3, 0x44, 0x0F, 0x7F, 0x49, 0x70,
  0xF3, 0x44, 0x0F, 0x7F, 0x91, 0x80, 0, 0, 0, 0xF3, 0x44, 0x0F, 0x7F, 0x99, 0x90, 0, 0, 0, 0xF3, 0x44, 0x0F, 0x7F, 0xA1, 0xA0, 0, 0, 0,
  0xF3, 0x44, 0x0F, 0x7F, 0xA9, 0xB0, 0, 0, 0, 0xF3, 0x44, 0x0F, 0x7F, 0xB1, 0xC0, 0, 0, 0, 0xF3, 0x44, 0x0F, 0x7F, 0xB9, 0xD0, 0, 0, 0,
  0xC3 };
#define AV_ML_REGS(s) ((void (*)(void*))(void*)av_ml_regs_code)((s)->regs.w)
#else
/* MSVC on other processors stores the registers as they are. */
#define AV_ML_REGS(s) ((void)setjmp((s)->regs.jb))
#endif
/* The main thread goes into C: the stack below this function's frame is C's (`av_ml_lo`), and a thread that
 * waits may run as the main task. */
static AV_NOINLINE void av_ml_give(AvMlSave* s) {
  void* volatile here = NULL;
  s->lo = av_ml_lo; s->hi = av_ml_hi;
  av_ml_lo = (char*)&here; av_ml_hi = (char*)av_gc_base;
  av_ml_main_set(1);
}
static void av_ml_take(AvMlSave* s) {
  av_ml_main_set(0);
  av_ml_lo = s->lo; av_ml_hi = s->hi;
}
/* Around the call in an `extern` function's wrapper. */
#define AV_ML_GIVE(s) if (av_ml_mine == 1) { AV_ML_REGS(&s); av_ml_give(&s); }
#define AV_ML_TAKE(s) if (av_ml_mine == 1) av_ml_take(&s)

#ifdef AV_TASKS
/* The heap state of a task, which a thread C made takes over from the main thread to run as the main task and
 * gives back after. */
#define AV_ML_HEAP(X) X(av_gc_ents) X(av_gc_n) X(av_gc_cap) X(av_gc_bytes) X(av_gc_limit) X(av_gc_min) X(av_gc_sorted) \
  X(av_gc_lo) X(av_gc_span) X(av_gc_idx) X(av_gc_shift) X(av_gcs_on) X(av_gcs_runs) X(av_gcs_words) X(av_gcs_marked) \
  X(av_gcs_freed) X(av_gcs_maxn) X(av_gcs_maxlive) X(av_gcs_maxpages) X(av_gcs_ms) X(av_gcs_kind_ms) X(av_gcs_recs) \
  X(av_gcs_nrec) X(av_gcs_caprec) X(av_gcs_checks) X(av_gc_roots) X(av_gc_nroots) X(av_gc_roots_cap) X(av_gc_base) \
  X(av_gc_busy) X(av_gc_marking) X(av_gc_nfind) X(av_pg) X(av_gc_work) X(av_gc_nwork) X(av_gc_capwork) X(av_gc_mbytes) \
  X(av_gc_fbytes) X(av_gc_fresh) X(av_gc_nfresh) X(av_gc_capfresh) X(av_gc_sweep_look) X(av_gc_verify) X(av_stk) \
  X(av_stk_n) X(av_stk_cap) X(av_stk_cur) X(av_gc_next) X(av_gc_trigger) X(av_gc_every) X(av_gc_slice) X(av_gc_sweep_n) \
  X(av_gc_prev_words) X(av_gc_cyc_words) X(av_gc_tiny) X(av_gc_tries) X(av_fail_msg) X(av_thrown) X(av_app) \
  X(av_exec_out) X(av_exec_err) X(av_msg_saved) X(av_msg_open) X(av_memo) X(av_memo_cap) \
  X(av_memo_n) X(av_memo_depth) X(av_me) X(av_sel_buf) X(av_sel_cap) X(av_sel_msg)
#ifdef AV_RE_CACHE
#define AV_ML_RE(X) X(av_re_folds) X(av_re_cache) X(av_re_cached) X(av_re_next)
#else
#define AV_ML_RE(X)
#endif
/* The main task's fiber records: its collector scans the stacks that wait, from where they were left. */
#ifdef AV_FIBERS
#define AV_ML_FIB(X) X(av_fib) X(av_fib_n) X(av_fib_cap) X(av_fib_cur)
#else
#define AV_ML_FIB(X)
#endif
#define AV_ML_ALL(X) AV_ML_HEAP(X) AV_ML_RE(X) AV_ML_FIB(X)
#define AV_ML_ONE(v) + 1
#define AV_ML_AT(v) (char*)&v,
#define AV_ML_SZ(v) sizeof v,
#define AV_ML_SUM(v) + sizeof v
enum { AV_ML_N = 0 AV_ML_ALL(AV_ML_ONE) };
static char* av_ml_main_at[AV_ML_N]; /* where the main thread has them */
static const size_t av_ml_size[AV_ML_N] = { AV_ML_ALL(AV_ML_SZ) };
static char av_ml_kept[0 AV_ML_ALL(AV_ML_SUM)]; /* the waiting thread's own (one runs as the main task at a time) */
static char *av_ml_main_lo, *av_ml_main_hi;
/* Roots that name one of these variables name the copy of the thread that runs as the main task. */
static void av_ml_roots(char** from, char** to, char* lo, char* hi) {
  for (size_t r = 0; r < av_gc_nroots; r++) {
    char* p = (char*)av_gc_roots[r].p;
    if (p < lo || p >= hi) continue;
    for (int i = 0; i < AV_ML_N; i++) if (p == from[i]) { av_gc_roots[r].p = to[i]; break; }
  }
}
static void av_ml_swap_in(void) {
  char* mine[AV_ML_N] = { AV_ML_ALL(AV_ML_AT) };
  char* k = av_ml_kept;
  for (int i = 0; i < AV_ML_N; i++) {
    memcpy(k, mine[i], av_ml_size[i]); memcpy(mine[i], av_ml_main_at[i], av_ml_size[i]); k += av_ml_size[i];
  }
  av_ml_roots(av_ml_main_at, mine, av_ml_main_lo, av_ml_main_hi);
}
static void av_ml_swap_out(void) {
  char* mine[AV_ML_N] = { AV_ML_ALL(AV_ML_AT) };
  char *lo = mine[0], *hi = mine[0];
  for (int i = 0; i < AV_ML_N; i++) {
    if (mine[i] < lo) lo = mine[i];
    if (mine[i] + av_ml_size[i] > hi) hi = mine[i] + av_ml_size[i];
  }
  /* Roots this thread added for its own copies too, say a regular expression cache */
  av_ml_roots(mine, av_ml_main_at, lo, hi);
  char* k = av_ml_kept;
  for (int i = 0; i < AV_ML_N; i++) { memcpy(av_ml_main_at[i], mine[i], av_ml_size[i]); memcpy(mine[i], k, av_ml_size[i]); k += av_ml_size[i]; }
}
#endif
/* `main`, after the collector started. */
static void av_ml_init(void) {
  av_ml_mine = 1;
  av_ml_on = 1;
  av_ml_light = av_ml_flush_start();
#ifdef AV_TASKS
  av_ml_pg = (void*)&(av_pg);
  char* at[AV_ML_N] = { AV_ML_ALL(AV_ML_AT) };
  av_ml_main_lo = av_ml_main_hi = at[0];
  for (int i = 0; i < AV_ML_N; i++) {
    av_ml_main_at[i] = at[i];
    if (at[i] < av_ml_main_lo) av_ml_main_lo = at[i];
    if (at[i] + av_ml_size[i] > av_ml_main_hi) av_ml_main_hi = at[i] + av_ml_size[i];
  }
#endif
}
/* What a callback's entry did (`av_ml_in`), for `av_ml_out`. */
typedef struct { int kind, who, depth, depth_max; void** base; void* handler; void* task; AvFrame* top; uintptr_t stack_lo; } AvMlIn;
/* The entry of a callback (`mem.callback`'s C function): `base` is its frame, `globals` whether it uses
 * top-level variables. */
static AV_NOINLINE void av_ml_in(AvMlIn* m, void** base, int globals) {
  m->kind = 0;
  int who = av_ml_mine;
  if (!av_ml_on || who == 2) return;
  if (who == 1) {
    /* On the main thread: called from C, which the main task called, it is the main task until it returns. */
    if (!av_ml_c) return;
    av_ml_main_set(0);
    m->kind = 1;
    return;
  }
#ifdef AV_TASKS
  if (who == 0 && av_me) return; /* (a thread of a task) */
  if (!globals) {
    if (who == 3) return;
    /* A heap and a task record of its own for the call (not counted among the running tasks) */
    AvTask* t = calloc(1, sizeof *t);
    if (!t) av_gc_oom();
    av_cond_init(&t->cv);
    av_me = t; av_ml_mine = 3;
    av_task_heap_start(base);
    av_gc_root(&av_exec_out, sizeof av_exec_out); av_gc_root(&av_exec_err, sizeof av_exec_err);
    av_gc_root(&av_fail_msg, sizeof av_fail_msg); av_gc_root(&av_thrown, sizeof av_thrown); av_gc_root(av_app, sizeof av_app);
    m->kind = 3; m->task = t;
    return;
  }
#else
  (void)globals;
#endif
  /* A thread C made: it runs as the main task while the main thread is in C */
  av_ml_enter();
  m->kind = 2; m->who = who;
  av_ml_mine = 2;
#ifdef AV_TASKS
  av_ml_swap_in();
#else
  /* Its own calls and `try`s, as on a thread of its own: no `try` of the main task catches its error. */
  m->handler = av_handler; av_handler = NULL;
  m->top = av_top; m->depth = av_depth; av_top = NULL; av_depth = 0;
#ifdef AV_FIBERS
  /* And the limit of its own stack: the main thread's may be a fiber's, by address */
  m->stack_lo = av_stack_lo; m->depth_max = av_depth_max; av_stack_lo = 0; av_depth_max = AV_MAX_DEPTH;
#endif
#endif
  m->base = av_gc_base;
  if (av_gc_base) av_gc_base = base;
}
static AV_NOINLINE void av_ml_out(AvMlIn* m) {
  if (m->kind == 1) av_ml_main_set(1);
  else if (m->kind == 2) {
    av_gc_base = m->base;
#ifdef AV_TASKS
    av_ml_swap_out();
#else
    av_handler = (AvHandler*)m->handler;
    av_top = m->top; av_depth = m->depth;
#ifdef AV_FIBERS
    av_stack_lo = m->stack_lo; av_depth_max = m->depth_max;
#endif
#endif
    av_ml_mine = m->who;
    av_ml_leave();
  }
#ifdef AV_TASKS
  else if (m->kind == 3) {
    av_heap_free();
    AvTask* t = (AvTask*)m->task;
    av_cond_free(&t->cv); free(t);
    av_me = NULL; av_ml_mine = 0;
  }
#endif
}
