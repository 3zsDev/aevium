/* Aevium runtime support for programs that run without an operating system (kernels, boot code, firmware):
 * `av build app.av -t native --freestanding`. */
#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>
#include <stdarg.h>

#ifndef AEVIUM_HEAP_SIZE
#define AEVIUM_HEAP_SIZE (1024 * 1024)
#endif

void aevium_putc(uint8_t c);
void aevium_halt(void);
#ifdef AEVIUM_EARLY_CONSOLE
/* Firmware for a board: its first serial port, switched on by the reset code. */
void av_fw_early_init(void);
void av_fw_early_putc(uint8_t c);
#endif
#ifndef AEVIUM_HAS_PUTC
#ifdef AEVIUM_EARLY_CONSOLE
void aevium_putc(uint8_t c) { av_fw_early_putc(c); }
#else
void aevium_putc(uint8_t c) { (void)c; }
#endif
#endif
#ifndef AEVIUM_HAS_HALT
#if defined(AEVIUM_FIRMWARE) && defined(__riscv)
/* Firmware (RISC-V, machine mode): interrupts off, then sleep for good. */
void aevium_halt(void) {
  __asm__ volatile("csrci mstatus, 8" ::: "memory");
  for (;;) __asm__ volatile("wfi");
}
#elif defined(AEVIUM_FIRMWARE)
/* Firmware (Cortex-M): interrupts off; a breakpoint when a debugger is attached (DHCSR C_DEBUGEN; without one
 * a breakpoint would be a fault), then sleep for good. */
void aevium_halt(void) {
  __asm__ volatile("cpsid i" ::: "memory");
  if (*(volatile uint32_t*)0xE000EDF0u & 1u) __asm__ volatile("bkpt #0");
  for (;;) __asm__ volatile("wfi");
}
#else
void aevium_halt(void) { for (;;) {} }
#endif
#endif

/* Memory blocks. The pointers are `volatile` so that the compiler copies byte by byte as written,
 * instead of recognising the loop and replacing it with a call to the very function being defined. */
void* memcpy(void* d, const void* s, size_t n) { volatile unsigned char* a = d; const volatile unsigned char* b = s; while (n--) *a++ = *b++; return d; }
void* memmove(void* d, const void* s, size_t n) {
  volatile unsigned char* a = d; const volatile unsigned char* b = s;
  if ((uintptr_t)d < (uintptr_t)s) { while (n--) *a++ = *b++; } else { a += n; b += n; while (n--) *--a = *--b; }
  return d;
}
void* memset(void* d, int c, size_t n) { volatile unsigned char* a = d; while (n--) *a++ = (unsigned char)c; return d; }
int memcmp(const void* x, const void* y, size_t n) {
  const volatile unsigned char* a = x; const volatile unsigned char* b = y;
  for (; n--; a++, b++) { unsigned char p = *a, q = *b; if (p != q) return p < q ? -1 : 1; }
  return 0;
}
static size_t strlen(const char* s) { size_t n = 0; while (s[n]) n++; return n; }
static int strcmp(const char* a, const char* b) { while (*a && *a == *b) { a++; b++; } return (unsigned char)*a - (unsigned char)*b; }
static char* strchr(const char* s, int c) { for (;; s++) { if (*s == (char)c) return (char*)s; if (!*s) return NULL; } }

/* 64-bit division on 32-bit processors. A 32-bit processor cannot divide 64-bit numbers in one
 * instruction, so the compiler calls these helpers. */
#if UINTPTR_MAX == 0xFFFFFFFFu
static uint64_t av_udivmod64(uint64_t n, uint64_t d, uint64_t* rem) {
  uint64_t q = 0, r = 0;
  for (int i = 63; i >= 0; i--) {
    r = (r << 1) | ((n >> i) & 1);
    if (r >= d) { r -= d; q |= (uint64_t)1 << i; }
  }
  if (rem) *rem = r;
  return q;
}
uint64_t __udivdi3(uint64_t n, uint64_t d) { return av_udivmod64(n, d, NULL); }
uint64_t __umoddi3(uint64_t n, uint64_t d) { uint64_t r; av_udivmod64(n, d, &r); return r; }
int64_t __divdi3(int64_t n, int64_t d) {
  uint64_t q = av_udivmod64(n < 0 ? 0 - (uint64_t)n : (uint64_t)n, d < 0 ? 0 - (uint64_t)d : (uint64_t)d, NULL);
  return (n < 0) != (d < 0) ? -(int64_t)q : (int64_t)q;
}
int64_t __moddi3(int64_t n, int64_t d) {
  uint64_t r; av_udivmod64(n < 0 ? 0 - (uint64_t)n : (uint64_t)n, d < 0 ? 0 - (uint64_t)d : (uint64_t)d, &r);
  return n < 0 ? -(int64_t)r : (int64_t)r;
}
/* Gcc asks for quotient and remainder in one call (clang and MSVC use the four above). */
uint64_t __udivmoddi4(uint64_t n, uint64_t d, uint64_t* rem) { return av_udivmod64(n, d, rem); }
int64_t __divmoddi4(int64_t n, int64_t d, int64_t* rem) {
  if (rem) { *rem = __moddi3(n, d); }
  return __divdi3(n, d);
}
#endif

/* The same for 32-bit ARM, which asks for its helpers under other names. Division returns two
 * results at once, which C cannot express, so two short assembly routines call the C functions above and load
 * the remainder. */
#if defined(__arm__) && !defined(__aarch64__) && !(defined(__thumb__) && !defined(__thumb2__))
/* Not for Thumb-1 processors, Cortex-M0: firmware is linked with the compiler's own helpers. */
__attribute__((used)) uint64_t av_arm_udivmod(uint64_t n, uint64_t d, uint64_t* rem) { return av_udivmod64(n, d, rem); }
__attribute__((used)) int64_t av_arm_divmod(int64_t n, int64_t d, int64_t* rem) { *rem = __moddi3(n, d); return __divdi3(n, d); }
__attribute__((naked)) void __aeabi_uldivmod(void) {
  __asm__("push {r11, lr}\n" "sub sp, sp, #16\n" "add r12, sp, #8\n" "str r12, [sp]\n"
          "bl av_arm_udivmod\n"
          "ldr r2, [sp, #8]\n" "ldr r3, [sp, #12]\n" "add sp, sp, #16\n" "pop {r11, pc}\n");
}
__attribute__((naked)) void __aeabi_ldivmod(void) {
  __asm__("push {r11, lr}\n" "sub sp, sp, #16\n" "add r12, sp, #8\n" "str r12, [sp]\n"
          "bl av_arm_divmod\n"
          "ldr r2, [sp, #8]\n" "ldr r3, [sp, #12]\n" "add sp, sp, #16\n" "pop {r11, pc}\n");
}
#define AV_AAPCS __attribute__((pcs("aapcs")))
/* Each step below is exact, except the one addition that rounds the result. */
AV_AAPCS double __aeabi_ul2d(uint64_t v) { return (double)(uint32_t)(v >> 32) * 4294967296.0 + (double)(uint32_t)v; }
AV_AAPCS double __aeabi_l2d(int64_t v) { return v < 0 ? -__aeabi_ul2d(0 - (uint64_t)v) : __aeabi_ul2d((uint64_t)v); }
AV_AAPCS float __aeabi_ul2f(uint64_t v) { return (float)__aeabi_ul2d(v); }
AV_AAPCS float __aeabi_l2f(int64_t v) { return (float)__aeabi_l2d(v); }
AV_AAPCS uint64_t __aeabi_d2ulz(double x) {
  if (!(x >= 1)) return 0; /* also for "not a number" */
  if (x >= 18446744073709551616.0) return UINT64_MAX;
  uint32_t hi = (uint32_t)(x / 4294967296.0);
  uint32_t lo = (uint32_t)(x - (double)hi * 4294967296.0);
  return ((uint64_t)hi << 32) | lo;
}
AV_AAPCS int64_t __aeabi_d2lz(double x) {
  if (x >= 9223372036854775808.0) return INT64_MAX;
  if (x <= -9223372036854775808.0) return INT64_MIN;
  return x < 0 ? (int64_t)(0 - __aeabi_d2ulz(-x)) : (int64_t)__aeabi_d2ulz(x);
}
AV_AAPCS uint64_t __aeabi_f2ulz(float x) { return __aeabi_d2ulz((double)x); }
AV_AAPCS int64_t __aeabi_f2lz(float x) { return __aeabi_d2lz((double)x); }
#endif

/* Several processors. Until the kernel's SMP library is set up (`av_smp_begin`), nothing here does
 * anything: one processor, no locks, no privileged instruction. */
#if defined(__x86_64__) && !defined(AEVIUM_FIRMWARE) && (defined(__GNUC__) || defined(__clang__))
#define AV_SMP 1
#ifndef AEVIUM_MAX_CPUS
#define AEVIUM_MAX_CPUS 256
#endif
#define AV_CPU_SLOTS 28
typedef struct AvCpu {
  void* ctx;
  struct AvCpu* self;
  int64_t index, apic_id;
  int64_t slots[AV_CPU_SLOTS];
  /* The runtime's own, from offset 256 */
  volatile int online, stop_req, parked;
  char* volatile parked_sp;
  void* zombie;
} AvCpu;
static AvCpu av_cpus[AEVIUM_MAX_CPUS];
static volatile int av_smp_on = 0;
static volatile int av_smp_n = 1; /* blocks in use */
static inline AvCpu* av_cpu(void) { AvCpu* c; __asm__ volatile("movq %%gs:8, %0" : "=r"(c)); return c; }
static inline void av_cpu_pause(void) { __asm__ volatile("pause"); }
/* A lock that turns interrupts off while it is held and that its holder may take again. */
typedef struct { volatile int owner; int depth; uint64_t flags; } AvSpin;
static AvSpin av_rt = { -1, 0, 0 }, av_out_spin = { -1, 0, 0 };
static void av_spin_lock(AvSpin* l) {
  if (!av_smp_on) return;
  uint64_t f;
  __asm__ volatile("pushfq\n" "popq %0\n" "cli" : "=r"(f));
  int me = (int)av_cpu()->index;
  if (l->owner == me) { l->depth++; return; }
  for (;;) {
    int free_ = -1;
    if (__atomic_compare_exchange_n(&l->owner, &free_, me, 0, __ATOMIC_SEQ_CST, __ATOMIC_SEQ_CST)) break;
    /* A core that waits here with interrupts off is still stopped for a collection: by an NMI */
    while (l->owner != -1) av_cpu_pause();
  }
  l->flags = f; l->depth = 1;
}
static void av_spin_unlock(AvSpin* l) {
  if (!av_smp_on) return;
  if (--l->depth) return;
  uint64_t f = l->flags;
  __atomic_store_n(&l->owner, -1, __ATOMIC_SEQ_CST);
  if (f & 0x200) __asm__ volatile("sti");
}
#define AV_RT_LOCK() av_spin_lock(&av_rt)
#define AV_RT_UNLOCK() av_spin_unlock(&av_rt)
#else
#define AV_RT_LOCK() ((void)0)
#define AV_RT_UNLOCK() ((void)0)
#endif

/* Allocation. The heap is one fixed area, divided into blocks that follow each other. */
typedef struct { size_t size; size_t used; } AvBlock; /* padded to 16 bytes below */
#define AV_BLOCK 16
static _Alignas(16) unsigned char av_heap[AEVIUM_HEAP_SIZE];
static size_t av_heap_top = 0;   /* end of the last block */
static size_t av_heap_next = 0;  /* where the next search starts */
static void* av_heap_alloc(size_t n) {
  size_t need = (n + 15) & ~(size_t)15;
  if (need == 0) need = 16;
  size_t at = av_heap_next;
  for (int pass = 0; pass < 2; pass++) {
    size_t end = pass == 0 ? av_heap_top : av_heap_next;
    while (at < end) {
      AvBlock* b = (AvBlock*)(av_heap + at);
      if (!b->used) {
        /* Join the free blocks that follow. */
        for (;;) {
          size_t after = at + AV_BLOCK + b->size;
          if (after >= av_heap_top) break;
          AvBlock* nb = (AvBlock*)(av_heap + after);
          if (nb->used) break;
          b->size += AV_BLOCK + nb->size;
        }
        if (at + AV_BLOCK + b->size >= av_heap_top && b->size < need) {
          /* The last block, and free: give it back to the untouched part. */
          av_heap_top = at;
          break;
        }
        if (b->size >= need) {
          if (b->size >= need + AV_BLOCK + 16) {
            AvBlock* rest = (AvBlock*)(av_heap + at + AV_BLOCK + need);
            rest->size = b->size - need - AV_BLOCK; rest->used = 0;
            b->size = need;
          }
          b->used = 1;
          av_heap_next = at + AV_BLOCK + b->size;
          return av_heap + at + AV_BLOCK;
        }
      }
      at += AV_BLOCK + b->size;
    }
    if (pass == 0) {
      if (need + AV_BLOCK <= sizeof av_heap - av_heap_top) {
        AvBlock* b = (AvBlock*)(av_heap + av_heap_top);
        b->size = need; b->used = 1;
        av_heap_top += AV_BLOCK + need;
        av_heap_next = av_heap_top;
        return (unsigned char*)b + AV_BLOCK;
      }
      at = 0; /* no room at the end: look through the blocks before the starting point */
    }
  }
  return NULL;
}
/* With several processors: one at a time, see `av_rt` above. */
static void* malloc(size_t n) {
  AV_RT_LOCK();
  void* p = av_heap_alloc(n);
  AV_RT_UNLOCK();
  return p;
}
static void free(void* p) {
  if (!p) return;
  AV_RT_LOCK();
  AvBlock* b = (AvBlock*)((unsigned char*)p - AV_BLOCK);
  b->used = 0;
  size_t at = (size_t)((unsigned char*)b - av_heap);
  if (at < av_heap_next) av_heap_next = at;
  AV_RT_UNLOCK();
}
static void* realloc(void* p, size_t n) {
  if (!p) return malloc(n);
  size_t old = ((AvBlock*)((unsigned char*)p - AV_BLOCK))->size;
  if (n <= old) return p;
  AV_RT_LOCK();
  void* q = av_heap_alloc(n);
  if (q) { memcpy(q, p, old); free(p); }
  AV_RT_UNLOCK();
  return q;
}
static char* getenv(const char* name) { (void)name; return NULL; }

/* Output: everything goes to `aevium_putc`. */
typedef struct AvFile FILE;
#define stdin ((FILE*)0)
#define stdout ((FILE*)1)
#define stderr ((FILE*)2)
#ifdef AEVIUM_FIRMWARE
/* Firmware: when the program's own `aevium_putc` fails while it prints (it throws: its port is not made yet),
 * the report of that error would come back into it for ever. */
static int av_fw_in_putc = 0;
static const unsigned char* av_fw_text = NULL;
static size_t av_fw_text_n = 0;
__attribute__((noinline)) static void av_fw_write(const unsigned char* s, size_t n) {
  if (av_fw_in_putc) {
#ifdef AEVIUM_EARLY_CONSOLE
    if (av_fw_in_putc == 1) {
      av_fw_in_putc = 2;
      const char* m = "\n[early console: aevium_putc failed while printing this]\n";
      for (size_t i = 0; i < av_fw_text_n; i++) av_fw_early_putc(av_fw_text[i]);
      while (*m) av_fw_early_putc((uint8_t)*m++);
    }
    for (size_t i = 0; i < n; i++) av_fw_early_putc(s[i]);
#endif
    return;
  }
  av_fw_in_putc = 1; av_fw_text = s; av_fw_text_n = n;
  for (size_t i = 0; i < n; i++) aevium_putc(s[i]);
  av_fw_in_putc = 0;
}
#else
static void av_fw_write(const unsigned char* s, size_t n) { for (size_t i = 0; i < n; i++) aevium_putc(s[i]); }
#endif
static void av_fw_putc(uint8_t c) { av_fw_write(&c, 1); }
static size_t fwrite(const void* p, size_t size, size_t n, FILE* f) { (void)f; av_fw_write(p, size * n); return n; }
static int fputs(const char* s, FILE* f) { fwrite(s, 1, strlen(s), f); return 0; }
static int fputc(int c, FILE* f) { (void)f; av_fw_putc((uint8_t)c); return c; }
static int fflush(FILE* f) { (void)f; return 0; }
static FILE* fopen(const char* path, const char* mode) { (void)path; (void)mode; return NULL; }
static char* fgets(char* buf, int n, FILE* f) { (void)buf; (void)n; (void)f; return NULL; }
static int fclose(FILE* f) { (void)f; return 0; }
#define EOF (-1)
static int getchar(void) { return -1; }
#define av_isatty(fd) 0
static void exit(int code) { (void)code; aevium_halt(); for (;;) {} }

/* Math without assumptions about the hardware beyond basic floating point. */
#define NAN (__builtin_nan(""))
#define INFINITY (__builtin_inf())
#define isnan(x) __builtin_isnan(x)
#define isinf(x) __builtin_isinf(x)
#define isfinite(x) __builtin_isfinite(x)
static double fabs(double x) { return x < 0 ? -x : x; }
static double floor(double x) {
  if (x != x || x > 9.2e18 || x < -9.2e18) return x;
  double t = (double)(int64_t)x;
  return t > x ? t - 1 : t;
}
static double ceil(double x) { double f = floor(x); return f < x ? f + 1 : f; }
static double round(double x) { return x < 0 ? -floor(-x + 0.5) : floor(x + 0.5); }
static double fmod(double x, double y) {
  if (y == 0 || x != x || y != y) return NAN;
  double q = x / y;
  if (q > 9.2e18 || q < -9.2e18) return 0;
  return x - (double)(int64_t)q * y;
}
static float fmodf(float x, float y) { return (float)fmod(x, y); }
static double fmin(double a, double b) { return a < b ? a : b; }
static double fmax(double a, double b) { return a > b ? a : b; }
/* The square root, rounded correctly: worked out bit by bit (fdlibm's e_sqrt.c). */
static double sqrt(double x) {
  const uint32_t sign = 0x80000000u;
  union { double f; uint64_t i; } u = { x };
  int32_t ix0 = (int32_t)(u.i >> 32), s0, q, m, t, i;
  uint32_t r, t1, s1, ix1 = (uint32_t)u.i, q1;
  if ((ix0 & 0x7ff00000) == 0x7ff00000) return x * x + x;
  if (ix0 <= 0) {
    if (((ix0 & ~(int32_t)sign) | (int32_t)ix1) == 0) return x;
    if (ix0 < 0) return NAN;
  }
  m = ix0 >> 20;
  if (m == 0) {
    while (ix0 == 0) { m -= 21; ix0 |= (int32_t)(ix1 >> 11); ix1 <<= 21; }
    for (i = 0; (ix0 & 0x00100000) == 0; i++) ix0 <<= 1;
    m -= i - 1;
    if (i) ix0 |= (int32_t)(ix1 >> (32 - i));
    ix1 <<= i;
  }
  m -= 1023;
  ix0 = (ix0 & 0x000fffff) | 0x00100000;
  if (m & 1) { ix0 += ix0 + (int32_t)((ix1 & sign) >> 31); ix1 += ix1; }
  m >>= 1;
  ix0 += ix0 + (int32_t)((ix1 & sign) >> 31); ix1 += ix1;
  q = 0; q1 = s0 = 0; s1 = 0;
  r = 0x00200000;
  while (r != 0) {
    t = s0 + (int32_t)r;
    if (t <= ix0) { s0 = t + (int32_t)r; ix0 -= t; q += (int32_t)r; }
    ix0 += ix0 + (int32_t)((ix1 & sign) >> 31); ix1 += ix1;
    r >>= 1;
  }
  r = sign;
  while (r != 0) {
    t1 = s1 + r; t = s0;
    if (t < ix0 || (t == ix0 && t1 <= ix1)) {
      s1 = t1 + r;
      if ((t1 & sign) == sign && (s1 & sign) == 0) s0 += 1;
      ix0 -= t;
      if (ix1 < t1) ix0 -= 1;
      ix1 -= t1;
      q1 += r;
    }
    ix0 += ix0 + (int32_t)((ix1 & sign) >> 31); ix1 += ix1;
    r >>= 1;
  }
  /* Round to nearest: a remainder means the true root is above; ties cannot happen */
  if ((ix0 | (int32_t)ix1) != 0) {
    if (q1 == 0xffffffffu) { q1 = 0; q += 1; } else q1 += (q1 & 1);
  }
  int32_t hi = (q >> 1) + 0x3fe00000;
  uint32_t lo = q1 >> 1;
  if (q & 1) lo |= sign;
  hi += m << 20;
  u.i = (uint64_t)(uint32_t)hi << 32 | lo;
  return u.f;
}
static double av_lm_trunc(double x) { return x < 0 ? ceil(x) : floor(x); }
/* 10^n for the runtime's own text of numbers . */
static double av_pow10(int n) {
  double r = 1, b = 10; unsigned k = (unsigned)(n < 0 ? -n : n);
  while (k) { if (k & 1) r *= b; b *= b; k >>= 1; }
  return n < 0 ? 1 / r : r;
}

static long long strtoll(const char* s, char** end, int base) {
  (void)base;
  while (*s == ' ') s++;
  int neg = *s == '-';
  if (*s == '-' || *s == '+') s++;
  unsigned long long v = 0;
  while (*s >= '0' && *s <= '9') v = v * 10 + (unsigned long long)(*s++ - '0');
  if (end) *end = (char*)s;
  return neg ? -(long long)v : (long long)v;
}
static double strtod(const char* s, char** end) {
  while (*s == ' ') s++;
  int neg = *s == '-';
  if (*s == '-' || *s == '+') s++;
  double v = 0;
  while (*s >= '0' && *s <= '9') v = v * 10 + (*s++ - '0');
  if (*s == '.') { s++; double scale = 0.1; while (*s >= '0' && *s <= '9') { v += (*s++ - '0') * scale; scale /= 10; } }
  if (*s == 'e' || *s == 'E') {
    const char* p = s + 1; int eneg = *p == '-';
    if (*p == '-' || *p == '+') p++;
    if (*p >= '0' && *p <= '9') {
      int e = 0; while (*p >= '0' && *p <= '9') e = e * 10 + (*p++ - '0');
      v *= av_pow10(eneg ? -e : e); s = p;
    }
  }
  if (end) *end = (char*)s;
  return neg ? -v : v;
}
static float strtof(const char* s, char** end) { return (float)strtod(s, end); }

/* A small `snprintf`: %d %i %u %x %c %s %f %g %%, with `-`, `0`, width, precision (also `*`), and the `l`,
 * `ll`, `z` length marks. */
typedef struct { char* buf; size_t cap, len; } AvOut;
static void av_out_c(AvOut* o, char c) { if (o->len + 1 < o->cap) o->buf[o->len] = c; o->len++; }
static void av_out_pad(AvOut* o, const char* s, size_t n, int width, int left, char fill) {
  int pad = width > (int)n ? width - (int)n : 0;
  if (!left) while (pad-- > 0) av_out_c(o, fill);
  for (size_t i = 0; i < n; i++) av_out_c(o, s[i]);
  if (left) while (pad-- > 0) av_out_c(o, ' ');
}
static size_t av_fmt_u(char* tmp, unsigned long long v, unsigned base) {
  char rev[24]; size_t n = 0;
  do { unsigned d = (unsigned)(v % base); rev[n++] = (char)(d < 10 ? '0' + d : 'a' + d - 10); v /= base; } while (v);
  for (size_t i = 0; i < n; i++) tmp[i] = rev[n - 1 - i];
  return n;
}
/* `prec` digits after the point (`sig` < 0), or `sig` significant digits in the style of %g. */
static size_t av_fmt_f(char* tmp, double v, int prec, int sig) {
  size_t n = 0;
  if (v != v) { memcpy(tmp, "nan", 3); return 3; }
  if (v < 0) { tmp[n++] = '-'; v = -v; }
  if (isinf(v)) { memcpy(tmp + n, "inf", 3); return n + 3; }
  int exp10 = 0;
  if (sig >= 0) {
    if (sig == 0) sig = 1;
    if (v != 0) { while (v >= 10) { v /= 10; exp10++; } while (v < 1) { v *= 10; exp10--; } }
    /* Round to `sig` digits, then decide between plain and exponent notation as %g does. */
    double scale = av_pow10(sig - 1);
    double r = floor(v * scale + 0.5) / scale;
    if (r >= 10) { r /= 10; exp10++; }
    if (exp10 < -4 || exp10 >= sig) {
      char digits[24]; size_t nd = 0;
      for (int i = 0; i < sig; i++) { int d = (int)r; if (d > 9) d = 9; digits[nd++] = (char)('0' + d); r = (r - d) * 10; }
      while (nd > 1 && digits[nd - 1] == '0') nd--;
      tmp[n++] = digits[0];
      if (nd > 1) { tmp[n++] = '.'; for (size_t i = 1; i < nd; i++) tmp[n++] = digits[i]; }
      tmp[n++] = 'e'; tmp[n++] = exp10 < 0 ? '-' : '+';
      int e = exp10 < 0 ? -exp10 : exp10;
      if (e < 10) tmp[n++] = '0';
      n += av_fmt_u(tmp + n, (unsigned long long)e, 10);
      return n;
    }
    v = r * av_pow10(exp10);
    prec = sig - 1 - exp10;
    if (prec < 0) prec = 0;
  }
  if (prec > 17) prec = 17;
  double scale = av_pow10(prec);
  double whole = floor(v), frac = floor((v - whole) * scale + 0.5);
  if (frac >= scale) { whole += 1; frac = 0; }
  if (whole < 1.8e19) n += av_fmt_u(tmp + n, (unsigned long long)whole, 10);
  else { memcpy(tmp + n, "1e19", 4); n += 4; }
  if (prec > 0) {
    char digits[24]; size_t nd = av_fmt_u(digits, (unsigned long long)frac, 10);
    tmp[n++] = '.';
    for (int i = (int)nd; i < prec; i++) tmp[n++] = '0';
    for (size_t i = 0; i < nd; i++) tmp[n++] = digits[i];
    if (sig >= 0) { while (tmp[n - 1] == '0') n--; if (tmp[n - 1] == '.') n--; }
  }
  return n;
}
static int vsnprintf(char* buf, size_t cap, const char* fmt, va_list ap) {
  AvOut o = { buf, cap, 0 };
  for (; *fmt; fmt++) {
    if (*fmt != '%') { av_out_c(&o, *fmt); continue; }
    fmt++;
    int left = 0, width = 0, prec = -1, longs = 0; char fill = ' ';
    for (;; fmt++) { if (*fmt == '-') left = 1; else if (*fmt == '0') fill = '0'; else break; }
    if (*fmt == '*') { width = va_arg(ap, int); fmt++; if (width < 0) { left = 1; width = -width; } }
    else while (*fmt >= '0' && *fmt <= '9') width = width * 10 + (*fmt++ - '0');
    if (*fmt == '.') {
      fmt++; prec = 0;
      if (*fmt == '*') { prec = va_arg(ap, int); fmt++; }
      else while (*fmt >= '0' && *fmt <= '9') prec = prec * 10 + (*fmt++ - '0');
    }
    while (*fmt == 'l' || *fmt == 'z') { longs += *fmt == 'z' ? 2 : 1; fmt++; }
    char tmp[64]; size_t n = 0;
    switch (*fmt) {
      case 'd': case 'i': {
        long long v = longs >= 2 ? va_arg(ap, long long) : longs == 1 ? va_arg(ap, long) : va_arg(ap, int);
        if (v < 0) { tmp[n++] = '-'; n += av_fmt_u(tmp + n, 0ULL - (unsigned long long)v, 10); } else n = av_fmt_u(tmp, (unsigned long long)v, 10);
        av_out_pad(&o, tmp, n, width, left, fill); break;
      }
      case 'u': case 'x': {
        unsigned long long v = longs >= 2 ? va_arg(ap, unsigned long long) : longs == 1 ? va_arg(ap, unsigned long) : va_arg(ap, unsigned);
        n = av_fmt_u(tmp, v, *fmt == 'x' ? 16 : 10);
        av_out_pad(&o, tmp, n, width, left, fill); break;
      }
      case 'c': tmp[0] = (char)va_arg(ap, int); av_out_pad(&o, tmp, 1, width, left, ' '); break;
      case 's': {
        const char* s = va_arg(ap, const char*);
        if (!s) s = "(null)";
        size_t len = strlen(s);
        if (prec >= 0 && (size_t)prec < len) len = (size_t)prec;
        av_out_pad(&o, s, len, width, left, ' '); break;
      }
      case 'f': n = av_fmt_f(tmp, va_arg(ap, double), prec < 0 ? 6 : prec, -1); av_out_pad(&o, tmp, n, width, left, fill); break;
      case 'g': n = av_fmt_f(tmp, va_arg(ap, double), 0, prec < 0 ? 6 : prec); av_out_pad(&o, tmp, n, width, left, fill); break;
      case '%': av_out_c(&o, '%'); break;
      default: av_out_c(&o, '%'); av_out_c(&o, *fmt); break;
    }
  }
  if (cap) buf[o.len < cap ? o.len : cap - 1] = 0;
  return (int)o.len;
}
static int snprintf(char* buf, size_t cap, const char* fmt, ...) { va_list ap; va_start(ap, fmt); int n = vsnprintf(buf, cap, fmt, ap); va_end(ap); return n; }
static int fprintf(FILE* f, const char* fmt, ...) {
  char buf[512];
  va_list ap; va_start(ap, fmt); int n = vsnprintf(buf, sizeof buf, fmt, ap); va_end(ap);
  fwrite(buf, 1, (size_t)(n < (int)sizeof buf ? n : (int)sizeof buf - 1), f);
  return n;
}

/* Sorting (insertion sort on gaps; no recursion, no extra memory). */
static void qsort(void* base, size_t n, size_t size, int (*cmp)(const void*, const void*)) {
  unsigned char* a = base; unsigned char tmp[64];
  if (size > sizeof tmp) return;
  for (size_t gap = n / 2; gap > 0; gap /= 2)
    for (size_t i = gap; i < n; i++) {
      memcpy(tmp, a + i * size, size);
      size_t j = i;
      for (; j >= gap && cmp(a + (j - gap) * size, tmp) > 0; j -= gap) memcpy(a + j * size, a + (j - gap) * size, size);
      memcpy(a + j * size, tmp, size);
    }
}

/* Jumping out of nested calls (try / catch, panics). `setjmp` remembers where the program is;
 * `longjmp` goes back there, making `setjmp` return 1. */
#if defined(__x86_64__)
typedef uint64_t jmp_buf[10];
#ifdef _WIN32
#define AV_ARG0 "%rcx"
#else
#define AV_ARG0 "%rdi"
#endif
__attribute__((naked, noinline, returns_twice)) static int av_setjmp(uint64_t* env) {
  __asm__("movq " AV_ARG0 ", %rax\n"
          "movq %rbx, 0(%rax)\n" "movq %rbp, 8(%rax)\n" "movq %r12, 16(%rax)\n" "movq %r13, 24(%rax)\n"
          "movq %r14, 32(%rax)\n" "movq %r15, 40(%rax)\n" "movq %rdi, 48(%rax)\n" "movq %rsi, 56(%rax)\n"
          "leaq 8(%rsp), %rdx\n" "movq %rdx, 64(%rax)\n"  /* the stack as it is after returning */
          "movq (%rsp), %rdx\n" "movq %rdx, 72(%rax)\n"   /* where to return to */
          "xorl %eax, %eax\n" "ret\n");
}
__attribute__((naked, noinline, noreturn)) static void av_longjmp(uint64_t* env) {
  __asm__("movq " AV_ARG0 ", %rax\n"
          "movq 0(%rax), %rbx\n" "movq 8(%rax), %rbp\n" "movq 16(%rax), %r12\n" "movq 24(%rax), %r13\n"
          "movq 32(%rax), %r14\n" "movq 40(%rax), %r15\n" "movq 48(%rax), %rdi\n" "movq 56(%rax), %rsi\n"
          "movq 64(%rax), %rsp\n" "movq 72(%rax), %rdx\n"
          "movl $1, %eax\n" "jmp *%rdx\n");
}
#define setjmp(env) av_setjmp(env)
#define longjmp(env, value) av_longjmp(env)
#elif defined(__i386__)
typedef uint32_t jmp_buf[6];
__attribute__((naked, noinline, returns_twice)) static int av_setjmp(uint32_t* env) {
  __asm__("movl 4(%esp), %eax\n"
          "movl %ebx, 0(%eax)\n" "movl %esi, 4(%eax)\n" "movl %edi, 8(%eax)\n" "movl %ebp, 12(%eax)\n"
          "leal 4(%esp), %edx\n" "movl %edx, 16(%eax)\n"
          "movl (%esp), %edx\n" "movl %edx, 20(%eax)\n"
          "xorl %eax, %eax\n" "ret\n");
}
__attribute__((naked, noinline, noreturn)) static void av_longjmp(uint32_t* env) {
  __asm__("movl 4(%esp), %eax\n"
          "movl 0(%eax), %ebx\n" "movl 4(%eax), %esi\n" "movl 8(%eax), %edi\n" "movl 12(%eax), %ebp\n"
          "movl 16(%eax), %esp\n" "movl 20(%eax), %edx\n"
          "movl $1, %eax\n" "jmp *%edx\n");
}
#define setjmp(env) av_setjmp(env)
#define longjmp(env, value) av_longjmp(env)
#elif defined(__aarch64__)
/* 64-bit ARM. A function must preserve x19..x28, the frame pointer x29, the return address x30, the stack
 * pointer, and the low halves of the floating-point registers v8..v15 (d8..d15). */
typedef uint64_t jmp_buf[22];
__attribute__((naked, noinline, returns_twice)) static int av_setjmp(uint64_t* env) {
  __asm__("stp x19, x20, [x0, #0]\n" "stp x21, x22, [x0, #16]\n" "stp x23, x24, [x0, #32]\n" "stp x25, x26, [x0, #48]\n"
          "stp x27, x28, [x0, #64]\n" "stp x29, x30, [x0, #80]\n"
          "mov x2, sp\n" "str x2, [x0, #96]\n"
          "stp d8, d9, [x0, #104]\n" "stp d10, d11, [x0, #120]\n" "stp d12, d13, [x0, #136]\n" "stp d14, d15, [x0, #152]\n"
          "mov w0, #0\n" "ret\n");
}
__attribute__((naked, noinline, noreturn)) static void av_longjmp(uint64_t* env) {
  __asm__("ldp x19, x20, [x0, #0]\n" "ldp x21, x22, [x0, #16]\n" "ldp x23, x24, [x0, #32]\n" "ldp x25, x26, [x0, #48]\n"
          "ldp x27, x28, [x0, #64]\n" "ldp x29, x30, [x0, #80]\n"
          "ldr x2, [x0, #96]\n" "mov sp, x2\n"
          "ldp d8, d9, [x0, #104]\n" "ldp d10, d11, [x0, #120]\n" "ldp d12, d13, [x0, #136]\n" "ldp d14, d15, [x0, #152]\n"
          "mov w0, #1\n" "ret\n");  /* x30 is the saved return address: back into the caller of setjmp */
}
#define setjmp(env) av_setjmp(env)
#define longjmp(env, value) av_longjmp(env)
#elif defined(__arm__) && (!defined(__thumb__) || defined(__thumb2__))
/* 32-bit ARM (ARM or Thumb-2 instructions). A function must preserve r4..r11, the stack pointer and the
 * return address (lr), and d8..d15 when the processor has floating-point registers. */
typedef uint32_t jmp_buf[28];
__attribute__((naked, noinline, returns_twice)) static int av_setjmp(uint32_t* env) {
  __asm__("mov r12, sp\n" "stmia r0!, {r4-r11, r12, lr}\n"
#if defined(__VFP_FP__) && !defined(__SOFTFP__)
          "vstmia r0, {d8-d15}\n"
#endif
          "mov r0, #0\n" "bx lr\n");
}
__attribute__((naked, noinline, noreturn)) static void av_longjmp(uint32_t* env) {
  __asm__("ldmia r0!, {r4-r11, r12, lr}\n" "mov sp, r12\n"
#if defined(__VFP_FP__) && !defined(__SOFTFP__)
          "vldmia r0, {d8-d15}\n"
#endif
          "mov r0, #1\n" "bx lr\n");
}
#define setjmp(env) av_setjmp(env)
#define longjmp(env, value) av_longjmp(env)
#elif defined(__arm__) && defined(__thumb__)
/* Thumb-1 only: the same registers, but only r0..r7 can be stored by one instruction, so r8..r11, the stack
 * pointer and lr go through low registers. */
typedef uint32_t jmp_buf[10];
__attribute__((naked, noinline, returns_twice)) static int av_setjmp(uint32_t* env) {
  __asm__("stmia r0!, {r4-r7}\n"
          "mov r1, r8\n" "mov r2, r9\n" "mov r3, r10\n" "stmia r0!, {r1-r3}\n"
          "mov r1, r11\n" "mov r2, sp\n" "mov r3, lr\n" "stmia r0!, {r1-r3}\n"
          "movs r0, #0\n" "bx lr\n");
}
__attribute__((naked, noinline, noreturn)) static void av_longjmp(uint32_t* env) {
  __asm__("adds r0, #16\n" "ldmia r0!, {r1-r3}\n" "mov r8, r1\n" "mov r9, r2\n" "mov r10, r3\n"
          "ldmia r0!, {r1-r3}\n" "mov r11, r1\n" "mov sp, r2\n" "mov lr, r3\n"
          "subs r0, #40\n" "ldmia r0!, {r4-r7}\n" "movs r0, #1\n" "bx lr\n");
}
#define setjmp(env) av_setjmp(env)
#define longjmp(env, value) av_longjmp(env)
#elif defined(__riscv) && __riscv_xlen == 64
/* 64-bit RISC-V. A function must preserve ra, sp, s0..s11, and fs0..fs11 when floating-point values are
 * passed in registers. */
typedef uint64_t jmp_buf[26];
__attribute__((naked, noinline, returns_twice)) static int av_setjmp(uint64_t* env) {
  __asm__("sd ra, 0(a0)\n" "sd sp, 8(a0)\n" "sd s0, 16(a0)\n" "sd s1, 24(a0)\n" "sd s2, 32(a0)\n" "sd s3, 40(a0)\n"
          "sd s4, 48(a0)\n" "sd s5, 56(a0)\n" "sd s6, 64(a0)\n" "sd s7, 72(a0)\n" "sd s8, 80(a0)\n" "sd s9, 88(a0)\n"
          "sd s10, 96(a0)\n" "sd s11, 104(a0)\n"
#if defined(__riscv_float_abi_double)
          "fsd fs0, 112(a0)\n" "fsd fs1, 120(a0)\n" "fsd fs2, 128(a0)\n" "fsd fs3, 136(a0)\n" "fsd fs4, 144(a0)\n" "fsd fs5, 152(a0)\n"
          "fsd fs6, 160(a0)\n" "fsd fs7, 168(a0)\n" "fsd fs8, 176(a0)\n" "fsd fs9, 184(a0)\n" "fsd fs10, 192(a0)\n" "fsd fs11, 200(a0)\n"
#endif
          "li a0, 0\n" "ret\n");
}
__attribute__((naked, noinline, noreturn)) static void av_longjmp(uint64_t* env) {
  __asm__("ld ra, 0(a0)\n" "ld sp, 8(a0)\n" "ld s0, 16(a0)\n" "ld s1, 24(a0)\n" "ld s2, 32(a0)\n" "ld s3, 40(a0)\n"
          "ld s4, 48(a0)\n" "ld s5, 56(a0)\n" "ld s6, 64(a0)\n" "ld s7, 72(a0)\n" "ld s8, 80(a0)\n" "ld s9, 88(a0)\n"
          "ld s10, 96(a0)\n" "ld s11, 104(a0)\n"
#if defined(__riscv_float_abi_double)
          "fld fs0, 112(a0)\n" "fld fs1, 120(a0)\n" "fld fs2, 128(a0)\n" "fld fs3, 136(a0)\n" "fld fs4, 144(a0)\n" "fld fs5, 152(a0)\n"
          "fld fs6, 160(a0)\n" "fld fs7, 168(a0)\n" "fld fs8, 176(a0)\n" "fld fs9, 184(a0)\n" "fld fs10, 192(a0)\n" "fld fs11, 200(a0)\n"
#endif
          "li a0, 1\n" "ret\n");
}
#define setjmp(env) av_setjmp(env)
#define longjmp(env, value) av_longjmp(env)
#elif defined(__riscv) && __riscv_xlen == 32
/* 32-bit RISC-V (firmware): the same registers, 4 bytes each; fs0..fs11 when `f32` values are passed in
 * registers (ilp32f). */
typedef uint32_t jmp_buf[26];
__attribute__((naked, noinline, returns_twice)) static int av_setjmp(uint32_t* env) {
  __asm__("sw ra, 0(a0)\n" "sw sp, 4(a0)\n" "sw s0, 8(a0)\n" "sw s1, 12(a0)\n" "sw s2, 16(a0)\n" "sw s3, 20(a0)\n"
          "sw s4, 24(a0)\n" "sw s5, 28(a0)\n" "sw s6, 32(a0)\n" "sw s7, 36(a0)\n" "sw s8, 40(a0)\n" "sw s9, 44(a0)\n"
          "sw s10, 48(a0)\n" "sw s11, 52(a0)\n"
#if defined(__riscv_float_abi_single)
          "fsw fs0, 56(a0)\n" "fsw fs1, 60(a0)\n" "fsw fs2, 64(a0)\n" "fsw fs3, 68(a0)\n" "fsw fs4, 72(a0)\n" "fsw fs5, 76(a0)\n"
          "fsw fs6, 80(a0)\n" "fsw fs7, 84(a0)\n" "fsw fs8, 88(a0)\n" "fsw fs9, 92(a0)\n" "fsw fs10, 96(a0)\n" "fsw fs11, 100(a0)\n"
#endif
          "li a0, 0\n" "ret\n");
}
__attribute__((naked, noinline, noreturn)) static void av_longjmp(uint32_t* env) {
  __asm__("lw ra, 0(a0)\n" "lw sp, 4(a0)\n" "lw s0, 8(a0)\n" "lw s1, 12(a0)\n" "lw s2, 16(a0)\n" "lw s3, 20(a0)\n"
          "lw s4, 24(a0)\n" "lw s5, 28(a0)\n" "lw s6, 32(a0)\n" "lw s7, 36(a0)\n" "lw s8, 40(a0)\n" "lw s9, 44(a0)\n"
          "lw s10, 48(a0)\n" "lw s11, 52(a0)\n"
#if defined(__riscv_float_abi_single)
          "flw fs0, 56(a0)\n" "flw fs1, 60(a0)\n" "flw fs2, 64(a0)\n" "flw fs3, 68(a0)\n" "flw fs4, 72(a0)\n" "flw fs5, 76(a0)\n"
          "flw fs6, 80(a0)\n" "flw fs7, 84(a0)\n" "flw fs8, 88(a0)\n" "flw fs9, 92(a0)\n" "flw fs10, 96(a0)\n" "flw fs11, 100(a0)\n"
#endif
          "li a0, 1\n" "ret\n");
}
#define setjmp(env) av_setjmp(env)
#define longjmp(env, value) av_longjmp(env)
#else
/* Any other processor: the compiler's built-in version. It saves only the stack position and where to
 * continue; the garbage collector finds the registers through `__builtin_unwind_init`. */
typedef void* jmp_buf[5];
#define setjmp(env) __builtin_setjmp(env)
#define longjmp(env, value) __builtin_longjmp(env, 1)
#endif
