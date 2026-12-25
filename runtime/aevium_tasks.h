/* Aevium native runtime: tasks and channels (added after aevium_rt.h to a program that uses `spawn`,
 * `Channel`, `parallel` or `sleep`; such a program is compiled with AV_TASKS). */
#ifdef AV_TASKS
#ifdef _WIN32
__declspec(dllimport) void* __stdcall CreateThread(void*, size_t, unsigned long (__stdcall *)(void*), void*, unsigned long, unsigned long*);
__declspec(dllimport) int __stdcall CloseHandle(void*);
__declspec(dllimport) unsigned long long __stdcall GetTickCount64(void);
__declspec(dllimport) unsigned long __stdcall GetActiveProcessorCount(unsigned short);
__declspec(dllimport) void __stdcall Sleep(unsigned long);
#define AV_THREAD_RET unsigned long __stdcall
typedef unsigned long (__stdcall *AvThreadFn)(void*);
static void av_cond_wait(AvCond* c, AvMutex* m) { SleepConditionVariableSRW(c, m, 0xFFFFFFFFul, 0); }
static void av_cond_wait_ms(AvCond* c, AvMutex* m, int64_t ms) { SleepConditionVariableSRW(c, m, (unsigned long)(ms > 0x3FFFFFFF ? 0x3FFFFFFF : ms < 1 ? 1 : ms), 0); }
static void av_cond_wake(AvCond* c) { WakeAllConditionVariable(c); }
static void av_cond_init(AvCond* c) { c->p = NULL; }
static void av_cond_free(AvCond* c) { (void)c; }
static int64_t av_mono_ms(void) { return (int64_t)GetTickCount64(); }
static int av_cpu_count(void) { unsigned long n = GetActiveProcessorCount(0xFFFF); return n ? (int)n : 1; }
static int av_thread_start(AvThreadFn fn, void* arg) {
  /* 16 MiB of stack, like the main thread; 0x10000: the size is what is reserved, not committed */
  void* h = CreateThread(NULL, (size_t)16 << 20, fn, arg, 0x00010000ul, NULL);
  if (!h) return 0;
  CloseHandle(h);
  return 1;
}
static void av_os_sleep(int64_t ms) { Sleep((unsigned long)ms); }
#else
#include <time.h>
#include <errno.h>
#define AV_THREAD_RET void*
typedef void* (*AvThreadFn)(void*);
static void av_cond_wait(AvCond* c, AvMutex* m) { pthread_cond_wait(c, m); }
static void av_cond_wait_ms(AvCond* c, AvMutex* m, int64_t ms) {
  struct timespec ts; clock_gettime(CLOCK_REALTIME, &ts);
  if (ms < 1) ms = 1;
  ts.tv_sec += (time_t)(ms / 1000); ts.tv_nsec += (long)(ms % 1000) * 1000000L;
  if (ts.tv_nsec >= 1000000000L) { ts.tv_sec++; ts.tv_nsec -= 1000000000L; }
  pthread_cond_timedwait(c, m, &ts);
}
static void av_cond_wake(AvCond* c) { pthread_cond_broadcast(c); }
static void av_cond_init(AvCond* c) { pthread_cond_init(c, NULL); }
static void av_cond_free(AvCond* c) { pthread_cond_destroy(c); }
static int64_t av_mono_ms(void) { struct timespec ts; clock_gettime(CLOCK_MONOTONIC, &ts); return (int64_t)ts.tv_sec * 1000 + ts.tv_nsec / 1000000; }
/* macOS shows this name only to programs that do not ask for plain POSIX, as aevium_rt.h does. */
#if !defined(_SC_NPROCESSORS_ONLN) && defined(__APPLE__)
#define _SC_NPROCESSORS_ONLN 58
#endif
static int av_cpu_count(void) {
#ifdef _SC_NPROCESSORS_ONLN
  long n = sysconf(_SC_NPROCESSORS_ONLN);
  return n > 0 ? (int)n : 1;
#else
  return 4;
#endif
}
static int av_thread_start(AvThreadFn fn, void* arg) {
  pthread_attr_t at; pthread_t th;
  pthread_attr_init(&at);
  /* 16 MiB of stack, like the main thread on Windows: enough for AV_MAX_DEPTH calls */
  pthread_attr_setstacksize(&at, (size_t)16 << 20);
  pthread_attr_setdetachstate(&at, PTHREAD_CREATE_DETACHED);
  int bad = pthread_create(&th, &at, fn, arg);
  pthread_attr_destroy(&at);
  return !bad;
}
static void av_os_sleep(int64_t ms) { struct timespec ts = { (time_t)(ms / 1000), (long)(ms % 1000) * 1000000L }; nanosleep(&ts, NULL); }
#endif

/* Blocks that belong to no heap: a copy on its way to another task. */
typedef struct AvMsgPiece { struct AvMsgPiece* next; size_t used, cap, pad; } AvMsgPiece;
typedef struct { AvMsgPiece* pieces; size_t n, bytes; void* fins; } AvMsg;
/* The message being made, and what `av_msg_begin` set aside. */
typedef struct { AvMsg cur; size_t bytes; int busy; } AvMsgSave;
static AV_TLS AvMsgSave av_msg_saved;
static AV_TLS int av_msg_open = 0;

/* The copies of one message: object in the sender's heap -> its copy, so that an object that is reached twice
 * (or reaches itself) is copied once. */
typedef struct { void* from; void* to; } AvMemoEnt;
static AV_TLS AvMemoEnt* av_memo = NULL;
static AV_TLS size_t av_memo_cap = 0, av_memo_n = 0;
static AV_TLS int av_memo_depth = 0;
static void av_memo_begin(void) {
  if (av_memo_depth++ != 0) return;
  /* A table that one large message made large is not cleared whole for every small one after it: it is
   * dropped instead, and grows again when needed */
  if (av_memo_cap > 4096 && av_memo_n * 16 < av_memo_cap) { free(av_memo); av_memo = NULL; av_memo_cap = 0; }
  else if (av_memo_n) memset(av_memo, 0, av_memo_cap * sizeof *av_memo);
  av_memo_n = 0;
}
static void av_memo_end(void) { av_memo_depth--; }
static size_t av_memo_slot(AvMemoEnt* t, size_t cap, void* from) {
  size_t i = (size_t)(((uintptr_t)from >> 4) * 0x9E3779B97F4A7C15ull) & (cap - 1);
  while (t[i].from && t[i].from != from) i = (i + 1) & (cap - 1);
  return i;
}
static void* av_memo_get(void* from) {
  if (!av_memo_cap) return NULL;
  return av_memo[av_memo_slot(av_memo, av_memo_cap, from)].to;
}
static void av_memo_put(void* from, void* to) {
  if ((av_memo_n + 1) * 2 > av_memo_cap) {
    size_t cap = av_memo_cap ? av_memo_cap * 2 : 64;
    AvMemoEnt* t = calloc(cap, sizeof *t);
    if (!t) av_gc_oom();
    for (size_t i = 0; i < av_memo_cap; i++) if (av_memo[i].from) t[av_memo_slot(t, cap, av_memo[i].from)] = av_memo[i];
    free(av_memo);
    av_memo = t; av_memo_cap = cap;
  }
  size_t i = av_memo_slot(av_memo, av_memo_cap, from);
  if (!av_memo[i].from) av_memo_n++;
  av_memo[i].from = from; av_memo[i].to = to;
}

/* From here to `av_msg_end`, `av_alloc` makes blocks for a message (`av_msg_alloc`; and never collects). */
static void av_msg_begin(void) {
  av_msg_saved.bytes = av_gc_bytes; av_msg_saved.busy = av_gc_busy;
  memset(&av_msg_saved.cur, 0, sizeof av_msg_saved.cur);
  av_gc_busy = 1;
  av_msg_open = 1;
  av_memo_begin();
}
static AvMsg av_msg_end(void) {
  AvMsg m = av_msg_saved.cur;
  memset(&av_msg_saved.cur, 0, sizeof av_msg_saved.cur);
  av_gc_bytes = av_msg_saved.bytes; av_gc_busy = av_msg_saved.busy;
  av_msg_open = 0;
  av_memo_end();
  return m;
}
/* A block of `n` bytes of the message being made, zeroed: from the newest piece, or a new one. */
#ifdef AV_PAGES
#define AV_MSG_PIECE_MAX ((size_t)256 << 10)
static void* av_msg_alloc(size_t n, unsigned char flags) {
  /* `av_gc_busy` without a message: a step of the collector */
  if (!av_msg_open) { void* q = av_pg_alloc(n, flags); if (!q) av_gc_oom(); return q; }
  AvMsg* m = &av_msg_saved.cur;
  size_t extra = (flags & 2) ? 16 : 0, need = ((n + 15) & ~(size_t)15) + extra;
  AvMsgPiece* c = m->pieces;
  if (!c || c->used + need > c->cap) {
    size_t cap = c ? c->cap * 2 : 1024;
    if (cap > AV_MSG_PIECE_MAX) cap = AV_MSG_PIECE_MAX;
    int own = need > cap;
    if (own) cap = need;
    AvMsgPiece* p = (AvMsgPiece*)calloc(1, sizeof *p + cap);
    if (!p) av_gc_oom();
    p->cap = cap;
    if (own && c) { p->next = c->next; c->next = p; } else { p->next = c; m->pieces = p; }
    c = p;
  }
  char* b = (char*)(c + 1) + c->used;
  c->used += need;
  if (extra) { *(void**)b = m->fins; m->fins = b; b += extra; }
  m->n++; m->bytes += n;
  return b;
}
#endif
/* A message's blocks freed (one that was taken, or that nobody took): the finalizers first.
 * AEVIUM_GC_CHECK: filled with 0xDB first, so a pointer that was left into a message shows. */
static void av_msg_free(AvMsg m) {
#ifndef AEVIUM_FREESTANDING
  if (m.pieces) AV_SX_BUMP();
#endif
  for (char* f = m.fins; f; ) { char* before = *(char**)f; av_task_fin(f + 16); f = before; }
  for (AvMsgPiece* c = m.pieces; c; ) {
    AvMsgPiece* next = c->next;
#ifdef AV_PAGES
    if (av_pg_check) memset(c + 1, AV_POISON, c->used);
#endif
    free(c);
    c = next;
  }
}
/* The value at `value`, copied for message `m`, becomes this task's own: `take` copies it again, into this
 * task's heap, in one memo scope; then the message is freed. */
static void av_msg_take(AvMsg m, void* value, void (*take)(void*)) {
  if (m.n && take) { av_memo_begin(); take(value); av_memo_end(); }
  av_msg_free(m);
}
static void av_msg_abort(void) {
  av_memo_depth = 0;
  if (av_msg_open) { av_memo_depth = 1; av_msg_free(av_msg_end()); }
}

/* How a task ended with an error: what an uncaught error report needs, and the thrown value. */
typedef struct {
  int set;
  const char* kind;
  char* msg; int64_t msg_len;
  AvFrame frames[48]; int nframes, depth;
  void* thrown; AvMsg thrown_msg;
} AvFail;

struct AvPar;
typedef struct AvTask {
  AvCond cv;
  int refs;
  /* 0: runs; 1: waits without a time limit; 2: waits with one. */
  int parked;
  struct AvTask* qnext;
  /* Its place in the tree of tasks (see `av_path_before`). */
  uint32_t* path; int path_len; uint32_t children;
  int done, observed;
  void* result; AvMsg result_msg;
  AvFail fail;
  struct AvTask* waiters; struct AvTask* wnext;
  struct AvTask* next_failed;
  void (*run)(struct AvTask*, void*);
  void* args; size_t args_size; AvMsg args_msg; void (*args_take)(void*);
  struct AvPar* pool;
  /* `task.cancel()` asked it to stop. */
  int cancel, cancel_raised, cancellable;
} AvTask;

static AvMutex av_big = AV_MUTEX_INIT;
static AvTask av_main_task;
static AV_TLS AvTask* av_me = NULL;
static int av_running = 1;  /* threads that are not parked without a time limit */
static int av_live = 0;     /* tasks (not counting main) that have not ended */
static int av_main_waits = 0;
static AvTask* av_failed = NULL;
static void av_par_grow(struct AvPar* p);
static void av_par_parked(struct AvPar* p, int change);
static void av_stuck(void);

static AvTask* av_self(void) {
  if (!av_me) { av_me = &av_main_task; av_cond_init(&av_main_task.cv); }
  return av_me;
}
/* Generated: raises the `Cancelled` error in this task, and keeps the thrown value in `av_cancel_obj`, so
 * that a task that ends with it is not reported. */
static void av_cancel_raise(void);
static AV_TLS void* av_cancel_obj = NULL;
/* At every wait: `task.cancel()` asked this task to stop and it has not been told yet. */
static int av_cancel_due(AvTask* me) {
  if (!me->cancel || me->cancel_raised) return 0;
  me->cancel_raised = 1;
  return 1;
}
/* Did this thread's task just fail with the error of its own cancel? */
static int av_cancel_mine(void) {
  static const char m[] = "the task was cancelled";
  if (av_thrown) return av_thrown == av_cancel_obj;
  return av_fail_msg.len == (int64_t)(sizeof m - 1) && memcmp(av_fail_msg.p, m, sizeof m - 1) == 0;
}
/* `__main_task()` of the library modules. */
static bool av_in_main_task(void) { return av_me == NULL || av_me == &av_main_task; }

/* Lets a parked task go on. */
static void av_wake(AvTask* t) {
  if (!t->parked) return;
  if (t->parked == 1) av_running++;
  t->parked = 0;
  av_cond_wake(&t->cv);
}
/* The running task waits until `av_wake`, or until `deadline` (a time of `av_mono_ms`; negative: no limit). */
static int av_park(int64_t deadline) {
  AvTask* me = av_self();
  struct AvPar* pool = me->pool;
  int woken = 1;
  /* When every worker of a `parallel` waits, another one starts the items nobody has taken */
  if (pool) av_par_parked(pool, 1);
  if (deadline < 0) {
    me->parked = 1;
    if (--av_running == 0) av_stuck();
    while (me->parked) av_cond_wait(&me->cv, &av_big);
  } else {
    me->parked = 2;
    while (me->parked) {
      int64_t left = deadline - av_mono_ms();
      if (left <= 0) { me->parked = 0; woken = 0; break; }
      av_cond_wait_ms(&me->cv, &av_big, left);
    }
  }
  if (pool) av_par_parked(pool, -1);
  return woken;
}
/* `av_park` in a wait that `task.cancel()` ends early. */
static int av_park_cancellable(int64_t deadline) {
  AvTask* me = av_self();
  me->cancellable = 1;
  int r = av_park(deadline);
  me->cancellable = 0;
  return r;
}

/* Before a task starts to wait for a channel or a task: what has been printed so far is written out, so a
 * program that waits for input from another task shows its output, as the interpreter and JS do. */
static int av_flush_before_wait(int* done) {
  if (*done) return 0;
  *done = 1;
  if (!av_out_len) return 0;
  av_mutex_unlock(&av_big);
  av_flush();
  av_mutex_lock(&av_big);
  return 1;
}

static void av_fail_free(AvFail* f) { if (f->set) { free(f->msg); av_msg_free(f->thrown_msg); f->set = 0; } }
static void av_task_release(AvTask* t) {
  /* av_big held */
  if (--t->refs > 0) return;
  free(t->result); av_msg_free(t->result_msg);
  if (!t->fail.set || t->observed) {
    av_fail_free(&t->fail);
    av_cond_free(&t->cv);
    free(t->path);
    free(t);
  }
  /* A task that failed without anybody noticing stays in `av_failed` until the program ends */
}

typedef struct AvChan {
  int refs, closed;
  int64_t cap;      /* negative: no limit */
  size_t esz, slot; /* size of a value; of a value with its message in front */
  void (*take)(void*); /* the copy of a value into the receiver's heap (`av_msg_take`) */
  char* buf; int64_t len, head, room;
  AvTask *recv_head, *recv_tail, *send_head, *send_tail;
  /* Tasks in a `select` that waits for this channel among others: a value or `close` wakes all of them. */
  AvTask** sel; int nsel, sel_cap;
} AvChan;
static void av_sel_add(AvChan* c, AvTask* t) {
  if (c->nsel == c->sel_cap) {
    int cap = c->sel_cap ? c->sel_cap * 2 : 4;
    AvTask** s = realloc(c->sel, sizeof *s * (size_t)cap);
    if (!s) av_gc_oom();
    c->sel = s; c->sel_cap = cap;
  }
  c->sel[c->nsel++] = t;
}
static void av_sel_remove(AvChan* c, AvTask* t) {
  for (int i = 0; i < c->nsel; i++) if (c->sel[i] == t) { c->sel[i] = c->sel[--c->nsel]; return; }
}
static void av_sel_wake(AvChan* c) {
  for (int i = 0; i < c->nsel; i++) av_wake(c->sel[i]);
  c->nsel = 0;
}

static void av_q_push(AvTask** head, AvTask** tail, AvTask* t) { t->qnext = NULL; if (*tail) (*tail)->qnext = t; else *head = t; *tail = t; }
static AvTask* av_q_pop(AvTask** head, AvTask** tail) { AvTask* t = *head; if (t) { *head = t->qnext; if (!*head) *tail = NULL; t->qnext = NULL; } return t; }
static void av_q_remove(AvTask** head, AvTask** tail, AvTask* t) {
  AvTask* prev = NULL;
  for (AvTask* x = *head; x; prev = x, x = x->qnext) {
    if (x != t) continue;
    if (prev) prev->qnext = x->qnext; else *head = x->qnext;
    if (*tail == x) *tail = prev;
    x->qnext = NULL;
    return;
  }
}

/* A handle is a small block in a task's heap that points to the shared channel or task; the collector tells
 * `av_task_fin` when it frees one. */
typedef struct { void* shared; int is_task; } AvHandle;
static void av_chan_free(AvChan* c) {
  for (int64_t i = 0; i < c->len; i++) {
    AvMsg m; memcpy(&m, c->buf + (size_t)((c->head + i) % c->room) * c->slot, sizeof m);
    av_msg_free(m);
  }
  free(c->buf); free(c->sel); free(c);
}
static void av_task_fin(void* p) {
  AvHandle* h = p;
  if (!h->shared) return;
  av_mutex_lock(&av_big);
  if (h->is_task) { av_task_release(h->shared); av_mutex_unlock(&av_big); return; }
  AvChan* c = h->shared;
  int last = --c->refs == 0;
  av_mutex_unlock(&av_big);
  /* Nobody can reach the channel any more, so its messages are freed without the lock: they may hold handles
   * of their own */
  if (last) av_chan_free(c);
}
/* `a == b` for channels and tasks: the same shared thing (every task has handles of its own). */
static bool av_handle_same(AvHandle* a, AvHandle* b) { return a == b || (a && b && a->shared == b->shared); }
static AvHandle* av_handle_new(void* shared, int is_task) {
  AvHandle* h = av_alloc_fin(sizeof *h);
  h->shared = shared; h->is_task = is_task;
  return h;
}
/* A channel handle for another task (or another handle in this one): the same channel. */
static AvHandle* av_chan_share(AvHandle* h) {
  if (!h) return NULL;
  av_mutex_lock(&av_big); ((AvChan*)h->shared)->refs++; av_mutex_unlock(&av_big);
  return av_handle_new(h->shared, 0);
}
static AvHandle* av_chan_new(int64_t cap, int has_cap, size_t esz, void (*take)(void*)) {
  if (has_cap && cap < 1) av_panicf("a channel's capacity must be at least 1, not %lld", (long long)cap, 0);
  AvChan* c = calloc(1, sizeof *c);
  if (!c) av_gc_oom();
  c->refs = 1; c->cap = has_cap ? cap : -1; c->esz = esz; c->take = take;
  c->slot = (sizeof(AvMsg) + esz + 15) & ~(size_t)15;
  return av_handle_new(c, 0);
}
/* `value` is a copy made between `av_msg_begin` and `av_msg_end` (which gave `m`). */
static void av_chan_send(AvHandle* h, const void* value, AvMsg m) {
  AvChan* c = h->shared;
  AvTask* me = av_self();
  int flushed = 0;
  av_mutex_lock(&av_big);
  for (;;) {
    if (av_cancel_due(me)) { av_mutex_unlock(&av_big); av_msg_free(m); av_cancel_raise(); }
    if (c->closed) { av_mutex_unlock(&av_big); av_msg_free(m); av_panic("send on a closed channel"); }
    if (c->cap < 0 || c->len < c->cap) break;
    if (av_flush_before_wait(&flushed)) continue;
    av_q_push(&c->send_head, &c->send_tail, me);
    av_park_cancellable(-1);
    av_q_remove(&c->send_head, &c->send_tail, me);
  }
  if (c->len == c->room) {
    int64_t room = c->room ? c->room * 2 : 8;
    char* buf = malloc((size_t)room * c->slot);
    if (!buf) av_gc_oom();
    for (int64_t i = 0; i < c->len; i++) memcpy(buf + (size_t)i * c->slot, c->buf + (size_t)((c->head + i) % c->room) * c->slot, c->slot);
    free(c->buf);
    c->buf = buf; c->room = room; c->head = 0;
  }
  char* at = c->buf + (size_t)((c->head + c->len) % c->room) * c->slot;
  memcpy(at, &m, sizeof m);
  memcpy(at + sizeof m, value, c->esz);
  c->len++;
  AvTask* r = av_q_pop(&c->recv_head, &c->recv_tail);
  if (r) av_wake(r);
  av_sel_wake(c);
  av_mutex_unlock(&av_big);
}
/* Takes the next value into `out`. */
static int av_chan_take(AvHandle* h, void* out, int64_t wait_ms) {
  AvChan* c = h->shared;
  AvTask* me = av_self();
  int64_t deadline = wait_ms < 0 ? -1 : av_mono_ms() + wait_ms;
  int flushed = 0;
  av_mutex_lock(&av_big);
  for (;;) {
    if (av_cancel_due(me)) { av_mutex_unlock(&av_big); av_cancel_raise(); }
    if (c->len) break;
    if (c->closed) { av_mutex_unlock(&av_big); return 0; }
    if (deadline >= 0 && av_mono_ms() >= deadline) { av_mutex_unlock(&av_big); return -1; }
    if (av_flush_before_wait(&flushed)) continue;
    av_q_push(&c->recv_head, &c->recv_tail, me);
    av_park_cancellable(deadline);
    av_q_remove(&c->recv_head, &c->recv_tail, me);
  }
  char* at = c->buf + (size_t)c->head * c->slot;
  AvMsg m; memcpy(&m, at, sizeof m);
  memcpy(out, at + sizeof m, c->esz);
  c->head = (c->head + 1) % c->room; c->len--;
  AvTask* s = av_q_pop(&c->send_head, &c->send_tail);
  if (s) av_wake(s);
  av_mutex_unlock(&av_big);
  av_msg_take(m, out, c->take);
  return 1;
}
static void av_chan_receive(AvHandle* h, void* out) {
  if (av_chan_take(h, out, -1) != 1) av_panic("receive on a closed channel");
}
static void av_chan_close(AvHandle* h) {
  AvChan* c = h->shared;
  av_mutex_lock(&av_big);
  c->closed = 1;
  AvTask* t;
  while ((t = av_q_pop(&c->recv_head, &c->recv_tail))) av_wake(t);
  while ((t = av_q_pop(&c->send_head, &c->send_tail))) av_wake(t);
  av_sel_wake(c);
  av_mutex_unlock(&av_big);
}

/* `select { ... }`: waits until one of the `n` channels has a value and takes it (the arm reads it with
 * `av_chan_selected`). */
static AV_TLS char* av_sel_buf = NULL;
static AV_TLS size_t av_sel_cap = 0;
static AV_TLS AvMsg av_sel_msg;
static int64_t av_chan_select(AvHandle** hs, int n, int64_t ms, int64_t which) {
  AvTask* me = av_self();
  int64_t deadline = (which & 1) ? av_mono_ms() + (ms > 0 ? ms : 0) : -1;
  int flushed = 0;
  av_mutex_lock(&av_big);
  for (;;) {
    if (av_cancel_due(me)) { av_mutex_unlock(&av_big); av_cancel_raise(); }
    int open = 0;
    for (int i = 0; i < n; i++) {
      AvChan* c = hs[i]->shared;
      if (c->len) {
        char* at = c->buf + (size_t)c->head * c->slot;
        memcpy(&av_sel_msg, at, sizeof av_sel_msg);
        if (av_sel_cap < c->esz) {
          char* b = realloc(av_sel_buf, c->esz);
          if (!b) av_gc_oom();
          av_sel_buf = b; av_sel_cap = c->esz;
        }
        memcpy(av_sel_buf, at + sizeof av_sel_msg, c->esz);
        c->head = (c->head + 1) % c->room; c->len--;
        AvTask* s = av_q_pop(&c->send_head, &c->send_tail);
        if (s) av_wake(s);
        av_mutex_unlock(&av_big);
        return 2 + i;
      }
      if (!c->closed) open = 1;
    }
    if (!open) {
      av_mutex_unlock(&av_big);
      if (!which) av_panic("select on closed channels");
      return 1;
    }
    if (deadline >= 0 && av_mono_ms() >= deadline) { av_mutex_unlock(&av_big); return 0; }
    if (av_flush_before_wait(&flushed)) continue;
    for (int i = 0; i < n; i++) av_sel_add(hs[i]->shared, me);
    av_park_cancellable(deadline);
    for (int i = 0; i < n; i++) av_sel_remove(hs[i]->shared, me);
  }
}
/* The value `av_chan_select` took from the channel of `h`, into `out`: copied into this task's heap, as in
 * `av_chan_take`. */
static void av_chan_selected(AvHandle* h, void* out) {
  AvChan* c = h->shared;
  memcpy(out, av_sel_buf, c->esz);
  AvMsg m = av_sel_msg;
  memset(&av_sel_msg, 0, sizeof av_sel_msg);
  av_msg_take(m, out, c->take);
}

/* Generated: a copy of an object of a class, whatever class it is (NULL: it cannot be copied). */
static void* av_send_object(void* p);
/* A copy of an `any` value (a thrown error) for another task. */
static AvJ* av_send_any(AvJ* j) {
  if (!j) return NULL;
  AvJ* c = av_alloc(sizeof *c);
  *c = *j;
  switch (j->kind) {
    case AVJ_STR: c->s = av_copy(j->s.p, j->s.len); break;
    case AVJ_ARR: case AVJ_OBJ:
      c->items = av_alloc((size_t)(j->n ? j->n : 1) * sizeof *c->items);
      for (int64_t i = 0; i < j->n; i++) c->items[i] = av_send_any(j->items[i]);
      if (j->kind == AVJ_OBJ) { c->keys = av_alloc((size_t)(j->n ? j->n : 1) * sizeof *c->keys); for (int64_t i = 0; i < j->n; i++) c->keys[i] = av_copy(j->keys[i].p, j->keys[i].len); }
      break;
    case AVJ_REF: {
      void* o = j->is_int ? av_send_object(j->ref) : NULL;
      if (o) c->ref = o;
      else { AvStr s = j->show ? j->show(j->ref) : AV_S("a value that cannot be sent to another task"); memset(c, 0, sizeof *c); c->kind = AVJ_STR; c->s = av_copy(s.p, s.len); }
      break;
    }
    default: break;
  }
  return c;
}
/* The error this thread just caught (after a `longjmp` to its handler), kept for other tasks. */
static void av_fail_capture(AvFail* f) {
  f->set = 1;
  f->kind = av_thrown ? "error" : "panic";
  f->msg_len = av_fail_msg.len;
  f->msg = malloc((size_t)f->msg_len + 1);
  if (!f->msg) av_gc_oom();
  memcpy(f->msg, av_fail_msg.p, (size_t)f->msg_len);
  f->nframes = av_saved_n; f->depth = av_saved_depth;
  memcpy(f->frames, av_saved, sizeof(AvFrame) * (size_t)av_saved_n);
  av_msg_begin();
  f->thrown = av_send_any((AvJ*)av_thrown);
  f->thrown_msg = av_msg_end();
}
/* Raises the error in this thread, as if it had happened here (with its own stack trace). */
static void av_fail_raise(AvFail* f) {
  av_memo_begin();
  void* thrown = av_send_any((AvJ*)f->thrown);
  av_memo_end();
  AvStr msg = av_copy(f->msg, f->msg_len);
  av_saved_n = f->nframes; av_saved_depth = f->depth;
  memcpy(av_saved, f->frames, sizeof(AvFrame) * (size_t)f->nframes);
  for (int i = 0; i < av_saved_n; i++) av_saved[i].prev = i + 1 < av_saved_n ? &av_saved[i + 1] : NULL;
  av_passing_on = 1;
  av_fail(f->kind, msg, thrown);
}

static int av_path_before(AvTask* a, AvTask* b) {
  for (int i = 0; i < a->path_len && i < b->path_len; i++) if (a->path[i] != b->path[i]) return a->path[i] < b->path[i];
  return a->path_len < b->path_len;
}
/* The task whose error nobody waited for: the first one in the order of the tasks' places in the program, so
 * that the choice does not depend on timing. */
static AvTask* av_unobserved(void) {
  AvTask* best = NULL;
  for (AvTask* t = av_failed; t; t = t->next_failed) if (!t->observed && (!best || av_path_before(t, best))) best = t;
  return best;
}
static void av_report_stuck(void) {
  av_flush();
  fprintf(stderr, "\n%serror%s%s: all tasks are waiting%s\n %s=%s %snote%s: every task waits for a channel or for another task, so none of them can go on\n",
          av_c("\x1b[1;31m"), av_c("\x1b[0m"), av_c("\x1b[1m"), av_c("\x1b[0m"), av_c("\x1b[1;34m"), av_c("\x1b[0m"), av_c("\x1b[1;36m"), av_c("\x1b[0m"));
  exit(101);
}
/* No task can go on. */
static void av_stuck(void) {
  AvTask* t = av_unobserved();
  if (t) { av_handler = NULL; av_fail_raise(&t->fail); }
  av_report_stuck();
}

static void av_heap_free(void) {
  av_pg_heap_free(); /* (the page heap's blocks, aevium_rt.h; the table holds message blocks) */
  for (size_t i = 0; i < av_gc_n; i++) { if (av_gc_ents[i].fin) av_task_fin(av_gc_ents[i].p); free(av_gc_ents[i].p); }
  free(av_gc_ents); av_gc_ents = NULL; av_gc_n = av_gc_cap = 0;
  free(av_gc_roots); av_gc_roots = NULL; av_gc_nroots = av_gc_roots_cap = 0;
  free(av_memo); av_memo = NULL; av_memo_cap = 0;
  free(av_sel_buf); av_sel_buf = NULL; av_sel_cap = 0;
  av_gc_base = NULL;
}
/* The heap of a task that is not the main one: its collector runs after less memory has been handed out
 * (AV_TASK_HEAP), so that the memory a task works in stays small enough to be fast when many tasks run at
 * once. */
#ifndef AV_TASK_HEAP
#ifdef _WIN32
#define AV_TASK_HEAP ((size_t)1 << 20)
#else
#define AV_TASK_HEAP ((size_t)256 << 10)
#endif
#endif
static void av_task_heap_start(void** base) {
  av_gc_start(base);
  if (av_gc_min > AV_TASK_HEAP) { av_gc_min = AV_TASK_HEAP; av_gc_limit = AV_TASK_HEAP; }
  av_gc_repace();
}
static AV_NOINLINE void av_task_body(AvTask* t) {
  AvHandler h; h.prev = NULL; h.top = NULL; h.depth = 0; av_handler = &h;
  if (setjmp(h.jb) == 0) t->run(t, t->args);
  else {
    av_fail_capture(&t->fail);
    /* Ended by the `Cancelled` error of its own `cancel()`: not reported at the end */
    av_mutex_lock(&av_big);
    if (t->cancel && av_cancel_mine()) t->observed = 1;
    av_mutex_unlock(&av_big);
  }
  av_handler = NULL;
}
static AV_THREAD_RET av_task_entry(void* p) {
  AvTask* t = p;
  void* av_stack_base = NULL;
  av_me = t;
  av_task_heap_start(&av_stack_base);
  /* The arguments are in a block the collector does not own: it is told to look there */
  if (t->args_size) av_gc_root(t->args, t->args_size);
  av_msg_take(t->args_msg, t->args, t->args_take);
  memset(&t->args_msg, 0, sizeof t->args_msg);
  av_task_body(t);
  free(t->args); t->args = NULL;
  av_mutex_lock(&av_big);
  t->done = 1;
  if (t->fail.set) { t->next_failed = av_failed; av_failed = t; t->refs++; }
  for (AvTask* w = t->waiters; w; ) { AvTask* next = w->wnext; av_wake(w); w = next; }
  t->waiters = NULL;
  av_live--;
  if (av_live == 0 && av_main_waits) av_wake(&av_main_task);
  av_task_release(t);
  if (--av_running == 0) av_stuck();
  av_mutex_unlock(&av_big);
  av_heap_free();
  return 0;
}
static AvTask* av_task_make(AvTask* parent) {
  AvTask* t = calloc(1, sizeof *t);
  if (!t) av_gc_oom();
  av_cond_init(&t->cv);
  t->path_len = parent->path_len + 1;
  t->path = malloc(sizeof(uint32_t) * (size_t)t->path_len);
  if (!t->path) av_gc_oom();
  if (parent->path_len) memcpy(t->path, parent->path, sizeof(uint32_t) * (size_t)parent->path_len);
  t->path[parent->path_len] = parent->children++;
  return t;
}
/* Starts a task that calls `run(task, args)`. */
static AvHandle* av_task_start(void (*run)(AvTask*, void*), void* args, size_t args_size, AvMsg m, void (*take)(void*)) {
  AvTask* me = av_self();
  AvTask* t = av_task_make(me);
  t->run = run; t->args = args; t->args_size = args_size; t->args_msg = m; t->args_take = take;
  t->refs = 2; /* the thread, and the handle */
  av_mutex_lock(&av_big);
  av_live++; av_running++;
  av_mutex_unlock(&av_big);
  if (!av_thread_start(av_task_entry, t)) av_panic("could not start a thread for a task");
  return av_handle_new(t, 1);
}
/* The end of a task's function: `value` is a copy of its result made for a message. */
static void av_task_result(AvTask* t, const void* value, size_t size, AvMsg m) {
  t->result = malloc(size ? size : 1);
  if (!t->result) av_gc_oom();
  memcpy(t->result, value, size);
  t->result_msg = m;
}
/* Waits until the task has ended. */
/* Takes `me` off the list of tasks that wait for `t` (after a time limit or a cancel; when `t` ends, the list
 * is emptied). */
static void av_unwait(AvTask* t, AvTask* me) {
  for (AvTask** p = &t->waiters; *p; p = &(*p)->wnext) {
    if (*p == me) { *p = me->wnext; me->wnext = NULL; return; }
  }
}
/* `wait()` (`ms` negative) and `wait_within(ms)`: NULL when the time ran out. */
static void* av_task_wait_ms(AvHandle* h, int64_t ms) {
  AvTask* t = h->shared;
  AvTask* me = av_self();
  int64_t deadline = ms < 0 ? -1 : av_mono_ms() + ms;
  int flushed = 0;
  av_mutex_lock(&av_big);
  for (;;) {
    if (av_cancel_due(me)) { av_mutex_unlock(&av_big); av_cancel_raise(); }
    if (t->done) break;
    if (deadline >= 0 && av_mono_ms() >= deadline) { av_mutex_unlock(&av_big); return NULL; }
    if (av_flush_before_wait(&flushed)) continue;
    me->wnext = t->waiters; t->waiters = me;
    av_park_cancellable(deadline);
    av_unwait(t, me);
  }
  t->observed = 1;
  av_mutex_unlock(&av_big);
  if (t->fail.set) av_fail_raise(&t->fail);
  return t->result;
}
static void* av_task_wait(AvHandle* h) { return av_task_wait_ms(h, -1); }
static void* av_task_wait_within(AvHandle* h, int64_t ms) { return av_task_wait_ms(h, ms < 0 ? 0 : ms); }
/* `task.cancel()`: the task gets the `Cancelled` error at its next wait (now, if it waits). */
static void av_task_cancel(AvHandle* h) {
  AvTask* t = h->shared;
  av_mutex_lock(&av_big);
  if (!t->done) {
    t->cancel = 1;
    if (t->parked && t->cancellable) av_wake(t);
  }
  av_mutex_unlock(&av_big);
}
/* `cancelled()`: has this task been asked to stop? */
static bool av_task_cancelled(void) {
  AvTask* me = av_self();
  av_mutex_lock(&av_big);
  int c = me->cancel;
  av_mutex_unlock(&av_big);
  return c != 0;
}
static void av_task_sleep(int64_t ms) {
  av_flush();
  AvTask* me = av_self();
  int64_t deadline = av_mono_ms() + (ms > 0 ? ms : 0);
  av_mutex_lock(&av_big);
  for (;;) {
    if (av_cancel_due(me)) { av_mutex_unlock(&av_big); av_cancel_raise(); }
    int64_t left = deadline - av_mono_ms();
    if (left <= 0) break;
    /* As `av_park` with a time limit, but not counted as a waiting worker of `parallel` */
    me->parked = 2; me->cancellable = 1;
    while (me->parked) {
      left = deadline - av_mono_ms();
      if (left <= 0) { me->parked = 0; break; }
      av_cond_wait_ms(&me->cv, &av_big, left);
    }
    me->cancellable = 0;
  }
  av_mutex_unlock(&av_big);
}
/* The end of the program: waits for the tasks that still run, then reports an error that nobody waited for. */
static void av_tasks_finish(void) {
  av_self();
  av_mutex_lock(&av_big);
  while (av_live > 0) { av_main_waits = 1; av_park(-1); }
  av_main_waits = 0;
  AvTask* t = av_unobserved();
  av_mutex_unlock(&av_big);
  if (t) { av_handler = NULL; av_fail_raise(&t->fail); }
}

/* `parallel(xs, f)`: every item is handled as a task of its own (with its own copies), on as many threads as
 * the computer has processors. */
typedef struct AvPar {
  AvArr* xs; void* fn; void* caps;
  void (*item)(struct AvPar*, int64_t);
  int64_t n, next;
  size_t rsz; char* results; AvMsg* msgs; AvFail* fails;
  int alive, parked;
  AvTask* parent;
} AvPar;
/* (av_big held) A worker starts or stops waiting. */
static void av_par_grow(struct AvPar* p);
static void av_par_parked(AvPar* p, int change) {
  p->parked += change;
  if (change > 0 && p->parked >= p->alive && p->next < p->n) av_par_grow(p);
}
static AV_NOINLINE int av_par_one(AvPar* p, int64_t i) {
  AvHandler h; h.prev = NULL; h.top = NULL; h.depth = 0; av_handler = &h;
  av_top = NULL; av_depth = 0;
  if (setjmp(h.jb) == 0) p->item(p, i);
  else av_fail_capture(&p->fails[i]);
  av_handler = NULL;
  return 0;
}
static AV_THREAD_RET av_par_entry(void* arg) {
  AvTask* t = arg;
  AvPar* p = t->pool;
  void* av_stack_base = NULL;
  av_me = t;
  av_task_heap_start(&av_stack_base);
  for (;;) {
    av_mutex_lock(&av_big);
    int64_t i = p->next < p->n ? p->next++ : -1;
    av_mutex_unlock(&av_big);
    if (i < 0) break;
    /* Each item is a task of its own for the order of errors: the path ends in its position */
    t->path[t->path_len - 1] = p->parent->children + (uint32_t)i;
    av_par_one(p, i);
  }
  av_mutex_lock(&av_big);
  if (--p->alive == 0) av_wake(p->parent);
  av_cond_free(&t->cv); free(t->path); free(t);
  if (--av_running == 0) av_stuck();
  av_mutex_unlock(&av_big);
  av_heap_free();
  return 0;
}
/* One more worker. */
static void av_par_grow(AvPar* p) {
  AvTask* t = av_task_make(p->parent);
  p->parent->children--;
  t->pool = p; t->refs = 1;
  p->alive++; av_running++;
  if (!av_thread_start(av_par_entry, t)) { p->alive--; av_running--; }
}
/* Runs `item(p, i)` for every position. Gives the results as an array of `rsz`-byte values (NULL when `rsz`
 * is 0; each copied into this heap with `take`); raises the error of the first item that failed. */
static AvArr* av_parallel(AvArr* xs, void* fn, void* caps, void (*item)(AvPar*, int64_t), size_t rsz, void (*take)(void*)) {
  AvPar p; memset(&p, 0, sizeof p);
  AvTask* me = av_self();
  int64_t n = xs->len;
  p.xs = xs; p.fn = fn; p.caps = caps; p.item = item; p.n = n; p.rsz = rsz; p.parent = me;
  p.results = calloc((size_t)(n ? n : 1), rsz ? rsz : 1);
  p.msgs = calloc((size_t)(n ? n : 1), sizeof *p.msgs);
  p.fails = calloc((size_t)(n ? n : 1), sizeof *p.fails);
  if (!p.results || !p.msgs || !p.fails) av_gc_oom();
  int workers = av_cpu_count();
  if (workers > n) workers = (int)n;
  av_mutex_lock(&av_big);
  for (int w = 0; w < workers; w++) av_par_grow(&p);
  if (n > 0 && p.alive == 0) { av_mutex_unlock(&av_big); av_panic("could not start a thread for a task"); }
  while (p.alive > 0) av_park(-1);
  av_mutex_unlock(&av_big);
  me->children += (uint32_t)n;
  AvArr* out = rsz ? av_arr_lit((int64_t)rsz, n, p.results) : NULL;
  int64_t bad = -1;
  for (int64_t i = 0; i < n; i++) {
    /* `out` is older than the copy: the barrier */
    if (out) { void* at = (char*)out->data + (size_t)i * rsz; av_msg_take(p.msgs[i], at, take); av_wb(at, rsz); }
    else av_msg_free(p.msgs[i]);
    if (p.fails[i].set && bad < 0) bad = i;
  }
  free(p.results); free(p.msgs);
  if (bad >= 0) {
    /* Kept until the error has been raised, then given to the collector */
    AvFail* f = av_alloc(sizeof *f);
    *f = p.fails[bad];
    memset(&f->thrown_msg, 0, sizeof f->thrown_msg);
    char* msg = av_alloc((size_t)f->msg_len + 1); memcpy(msg, f->msg, (size_t)f->msg_len);
    f->msg = msg;
    /* The thrown value copied into this heap, then its message freed */
    av_memo_begin(); void* thrown = av_send_any((AvJ*)f->thrown); av_memo_end();
    f->thrown = thrown; av_wb(&f->thrown, sizeof thrown);
    for (int64_t i = 0; i < n; i++) if (p.fails[i].set) { free(p.fails[i].msg); av_msg_free(p.fails[i].thrown_msg); }
    free(p.fails);
    av_fail_raise(f);
  }
  free(p.fails);
  return out;
}
#endif /* AV_TASKS */
