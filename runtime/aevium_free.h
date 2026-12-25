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
/* `internal.math` without the C library. */
static uint64_t av_lm_bits(double x) { union { double f; uint64_t i; } u = { x }; return u.i; }
static double av_lm_from(uint64_t i) { union { uint64_t i; double f; } u = { i }; return u.f; }
static uint32_t av_lm_hi(double x) { return (uint32_t)(av_lm_bits(x) >> 32); }
static double av_lm_scalbn(double x, int n) {
  if (n > 1023) {
    x *= 0x1p1023; n -= 1023;
    if (n > 1023) { x *= 0x1p1023; n -= 1023; if (n > 1023) n = 1023; }
  } else if (n < -1022) {
    x *= 0x1p-969; n += 969;
    if (n < -1022) { x *= 0x1p-969; n += 969; if (n < -1022) n = -1022; }
  }
  return x * av_lm_from((uint64_t)(0x3ff + n) << 52);
}
static double av_lm_trunc(double x) { return x < 0 ? ceil(x) : floor(x); }
static double av_lm_exp(double x) {
  static const double half[2] = { 0.5, -0.5 }, ln2hi = 6.93147180369123816490e-01, ln2lo = 1.90821492927058770002e-10,
    invln2 = 1.44269504088896338700e+00, P1 = 1.66666666666666019037e-01, P2 = -2.77777777770155933842e-03,
    P3 = 6.61375632143793436117e-05, P4 = -1.65339022054652515390e-06, P5 = 4.13813679705723846039e-08;
  uint32_t hx = av_lm_hi(x); int sign = (int)(hx >> 31), k; hx &= 0x7fffffff;
  double hi, lo, c, xx, y;
  if (hx >= 0x4086232b) { /* |x| >= 708.39 or not a number */
    if (x != x) return x;
    if (x > 709.782712893383973096) return x * 0x1p1023;
    if (x < -745.13321910194110842) return 0;
  }
  if (hx > 0x3fd62e42) { /* |x| > 0.5 ln2 */
    k = hx >= 0x3ff0a2b2 ? (int)(invln2 * x + half[sign]) : 1 - sign - sign;
    hi = x - k * ln2hi; lo = k * ln2lo; x = hi - lo;
  } else if (hx > 0x3e300000) { k = 0; hi = x; lo = 0; }
  else return 1 + x;
  xx = x * x;
  c = x - xx * (P1 + xx * (P2 + xx * (P3 + xx * (P4 + xx * P5))));
  y = 1 + (x * c / (2 - c) - lo + hi);
  return k == 0 ? y : av_lm_scalbn(y, k);
}
/* log(x) = k ln2 + log(m), m in [sqrt(2)/2, sqrt(2)], log(m) = f - hfsq + t: the parts, or 0 and the result
 * in `*special` for zero, negative numbers, infinity, not a number and 1. */
typedef struct { double t, hfsq, f; int k; } AvLogParts;
static int av_lm_log_parts(double x, AvLogParts* p, double* special) {
  static const double Lg1 = 6.666666666666735130e-01, Lg2 = 3.999999999940941908e-01, Lg3 = 2.857142874366239149e-01,
    Lg4 = 2.222219843214978396e-01, Lg5 = 1.818357216161805012e-01, Lg6 = 1.531383769920937332e-01, Lg7 = 1.479819860511658591e-01;
  uint64_t u = av_lm_bits(x); uint32_t hx = (uint32_t)(u >> 32); int k = 0;
  if (hx < 0x00100000 || hx >> 31) {
    if (u << 1 == 0) { *special = -1 / (x * x); return 0; }
    if (hx >> 31) { *special = (x - x) / 0.0; return 0; }
    k -= 54; x *= 0x1p54; u = av_lm_bits(x); hx = (uint32_t)(u >> 32);
  } else if (hx >= 0x7ff00000) { *special = x; return 0; }
  else if (hx == 0x3ff00000 && u << 32 == 0) { *special = 0; return 0; }
  hx += 0x3ff00000 - 0x3fe6a09e;
  k += (int)(hx >> 20) - 0x3ff;
  hx = (hx & 0x000fffff) + 0x3fe6a09e;
  x = av_lm_from((uint64_t)hx << 32 | (u & 0xffffffff));
  double f = x - 1.0, hfsq = 0.5 * f * f, s = f / (2.0 + f), z = s * s, w = z * z;
  double R = z * (Lg1 + w * (Lg3 + w * (Lg5 + w * Lg7))) + w * (Lg2 + w * (Lg4 + w * Lg6));
  p->t = s * (hfsq + R); p->hfsq = hfsq; p->f = f; p->k = k;
  return 1;
}
static double av_lm_log(double x) {
  AvLogParts p; double r;
  if (!av_lm_log_parts(x, &p, &r)) return r;
  double dk = p.k;
  return p.t + dk * 1.90821492927058770002e-10 - p.hfsq + p.f + dk * 6.93147180369123816490e-01;
}
static double av_lm_log2(double x) {
  AvLogParts p; double r;
  if (!av_lm_log_parts(x, &p, &r)) return r;
  return (double)p.k + (p.t - p.hfsq + p.f) * 1.44269504088896338700e+00;
}
static double av_lm_log10(double x) {
  AvLogParts p; double r;
  if (!av_lm_log_parts(x, &p, &r)) return r;
  /* K log10(2) in two parts, as fdlibm: powers of ten come out whole */
  double dk = p.k;
  return dk * 3.69423907715893078616e-13 + (p.t - p.hfsq + p.f) * 4.34294481903251816668e-01 + dk * 3.01029995663611771306e-01;
}
static double av_lm_expm1(double x) {
  double u = av_lm_exp(x);
  if (u == 1.0) return x;
  double um1 = u - 1.0;
  if (um1 == -1.0) return -1.0;
  if (u == INFINITY) return u;
  return um1 * x / av_lm_log(u);
}
static double av_lm_log1p(double x) {
  double u = 1.0 + x;
  if (u == 1.0) return x;
  if (u == INFINITY) return u;
  return av_lm_log(u) * x / (u - 1.0);
}
/* x - n pi/2 for |x| >= 2^20 pi/2: Payne-Hanek in whole numbers. */
static const char av_lm_2opi[] = "a2f9836e4e441529fc2757d1f534ddc0db6295993c439041fe5163abdebbc561b7246e3a424dd2e006492eea09d1921cfe1deb1cb129a73ee88235f52ebb4484e99c7026b45f7e413991d639835339f49c845f8bbdf9283b1ff897ffde05980fef2f118b5a0a6d1f6d367ecf27cb09b74f463f669e5fea2d7527bac7ebe5f17b3d0739f78a5292ea6bfb5fb11f8d5d0856033046fc7b6babf0cfbc209af4361da9e391615ee61b086599855f14a068408dffd8804d73273106061556ca73a8c960e27bc08c6b";
static uint64_t av_lm_2opi_nib(int64_t i) {
  if (i < 0 || i >= (int64_t)sizeof av_lm_2opi - 1) return 0;
  char c = av_lm_2opi[i];
  return (uint64_t)(c <= '9' ? c - '0' : c - 'a' + 10);
}
/* The 64 bits of 2/pi after its first `pos` bits (0 for bits before the point: `pos` < 0). */
static uint64_t av_lm_2opi_bits(int64_t pos) {
  if (pos < 0) return pos <= -64 ? 0 : av_lm_2opi_bits(0) >> -pos;
  int64_t nib = pos >> 2; int sh = (int)(pos & 3);
  uint64_t v = 0;
  for (int k = 0; k < 16; k++) v = v << 4 | av_lm_2opi_nib(nib + k);
  return sh ? v << sh | av_lm_2opi_nib(nib + 16) >> (4 - sh) : v;
}
static uint64_t av_lm_mulhi(uint64_t a, uint64_t b) {
  uint64_t a0 = a & 0xffffffff, a1 = a >> 32, b0 = b & 0xffffffff, b1 = b >> 32, p01 = a0 * b1, p10 = a1 * b0;
  uint64_t mid = ((a0 * b0) >> 32) + (p01 & 0xffffffff) + (p10 & 0xffffffff);
  return a1 * b1 + (p01 >> 32) + (p10 >> 32) + (mid >> 32);
}
static int av_lm_rem_pio2_big(double x, double* y) {
  uint64_t u = av_lm_bits(x), m = (u & 0xfffffffffffffULL) | 0x10000000000000ULL;
  /* The window of 2/pi starts at bit e - 2 of x = m 2^e */
  int64_t pos = (int64_t)((u >> 52) & 0x7ff) - 1078;
  uint64_t b1 = av_lm_2opi_bits(pos + 64), b2 = av_lm_2opi_bits(pos + 128), l0 = m * av_lm_2opi_bits(pos);
  uint64_t h1 = av_lm_mulhi(m, b1), l1 = m * b1, h2 = av_lm_mulhi(m, b2), l2 = m * b2;
  /* X * 2/pi = (w2 w1 l2) / 2^189, modulo 8 */
  uint64_t w1 = h2 + l1, w2 = h1 + l0 + (w1 < h2);
  int64_t n = (int64_t)(w2 >> 61);
  /* The fraction, 192 bits a2 a1 a0 of 2^-192 */
  uint64_t a2 = w2 << 3 | w1 >> 61, a1 = w1 << 3 | l2 >> 61, a0 = l2 << 3;
  int half = (int)(a2 >> 63), neg = x < 0;
  if (half) { /* (above 1/2: the fraction minus 1, for the next n) */
    n++;
    a0 = (0xffffffffffffffffULL - a0) + 1; a1 = (0xffffffffffffffffULL - a1) + (a0 == 0); a2 = (0xffffffffffffffffULL - a2) + (a0 == 0 && a1 == 0);
  }
  if (neg) n = -n;
  /* Four pieces of 48 bits (exact numbers), added from the smallest with their errors */
  double p3 = (double)(a2 >> 16) * av_lm_from(0x3CF0000000000000ULL), p2 = (double)((a2 & 0xffff) << 32 | a1 >> 32) * av_lm_from(0x39F0000000000000ULL);
  double p1 = (double)((a1 & 0xffffffff) << 16 | a0 >> 48) * av_lm_from(0x36F0000000000000ULL), p0 = (double)(a0 & 0xffffffffffffULL) * av_lm_from(0x33F0000000000000ULL);
  double s1 = p1 + p0, v1 = s1 - p1, e1 = (p1 - (s1 - v1)) + (p0 - v1);
  double s2 = p2 + s1, v2 = s2 - p2, e2 = (p2 - (s2 - v2)) + (s1 - v2);
  double fh = p3 + s2, v3 = fh - p3, fl = ((p3 - (fh - v3)) + (s2 - v3)) + (e2 + e1);
  /* Times pi/2 = pio2_hi + pio2_lo, the product of the high parts exact (Dekker's split) */
  const double pio2_hi = 1.57079632679489655800e+00, pio2_lo = 6.12323399573676603587e-17;
  double p = fh * pio2_hi, ca = 134217729.0 * fh, ah = ca - (ca - fh), al = fh - ah, cb = 134217729.0 * pio2_hi, bh = cb - (cb - pio2_hi), bl = pio2_hi - bh;
  double lo = (((ah * bh - p) + ah * bl + al * bh) + al * bl) + (fh * pio2_lo + fl * pio2_hi);
  double y0 = p + lo, y1 = lo - (y0 - p);
  if (half != neg) { y0 = -y0; y1 = -y1; }
  y[0] = y0; y[1] = y1;
  return (int)(n & 3);
}
/* X mod pi/2 in two parts; gives the quadrant. */
static int av_lm_rem_pio2(double x, double* y) {
  static const double invpio2 = 6.36619772367581382433e-01, pio2_1 = 1.57079632673412561417e+00, pio2_1t = 6.07710050650619224932e-11,
    pio2_2 = 6.07710050630396597660e-11, pio2_2t = 2.02226624879595063154e-21, pio2_3 = 2.02226624871116645580e-21,
    pio2_3t = 8.47842766036889956997e-32;
  if ((av_lm_hi(x) & 0x7fffffff) >= 0x413921fb) return av_lm_rem_pio2_big(x, y);
  double fn = floor(x * invpio2 + 0.5), r, w, t;
  int64_t n = (int64_t)fn;
  int j = (int)((av_lm_hi(x) >> 20) & 0x7ff), i;
  r = x - fn * pio2_1; w = fn * pio2_1t; y[0] = r - w;
  i = j - (int)((av_lm_hi(y[0]) >> 20) & 0x7ff);
  if (i > 16) {
    t = r; w = fn * pio2_2; r = t - w; w = fn * pio2_2t - ((t - r) - w); y[0] = r - w;
    i = j - (int)((av_lm_hi(y[0]) >> 20) & 0x7ff);
    if (i > 49) { t = r; w = fn * pio2_3; r = t - w; w = fn * pio2_3t - ((t - r) - w); y[0] = r - w; }
  }
  y[1] = (r - y[0]) - w;
  return (int)(n & 3);
}
static double av_lm_ksin(double x, double y, int iy) {
  static const double S1 = -1.66666666666666324348e-01, S2 = 8.33333333332248946124e-03, S3 = -1.98412698298579493134e-04,
    S4 = 2.75573137070700676789e-06, S5 = -2.50507602534068634195e-08, S6 = 1.58969099521155010221e-10;
  double z = x * x, w = z * z, r = S2 + z * (S3 + z * S4) + z * w * (S5 + z * S6), v = z * x;
  if (iy == 0) return x + v * (S1 + z * r);
  return x - ((z * (0.5 * y - v * r) - y) - v * S1);
}
static double av_lm_kcos(double x, double y) {
  static const double C1 = 4.16666666666666019037e-02, C2 = -1.38888888888741095749e-03, C3 = 2.48015872894767294178e-05,
    C4 = -2.75573143513906633035e-07, C5 = 2.08757232129817482790e-09, C6 = -1.13596475577881948265e-11;
  double z = x * x, w = z * z, r = z * (C1 + z * (C2 + z * C3)) + w * w * (C4 + z * (C5 + z * C6)), hz = 0.5 * z;
  w = 1.0 - hz;
  return w + (((1.0 - w) - hz) + (z * r - x * y));
}
static double av_lm_sin(double x) {
  uint32_t ix = av_lm_hi(x) & 0x7fffffff; double y[2];
  if (ix <= 0x3fe921fb) return ix < 0x3e500000 ? x : av_lm_ksin(x, 0, 0);
  if (ix >= 0x7ff00000) return x - x;
  switch (av_lm_rem_pio2(x, y)) {
    case 0: return av_lm_ksin(y[0], y[1], 1);
    case 1: return av_lm_kcos(y[0], y[1]);
    case 2: return -av_lm_ksin(y[0], y[1], 1);
    default: return -av_lm_kcos(y[0], y[1]);
  }
}
static double av_lm_cos(double x) {
  uint32_t ix = av_lm_hi(x) & 0x7fffffff; double y[2];
  if (ix <= 0x3fe921fb) return ix < 0x3e46a09e ? 1.0 : av_lm_kcos(x, 0);
  if (ix >= 0x7ff00000) return x - x;
  switch (av_lm_rem_pio2(x, y)) {
    case 0: return av_lm_kcos(y[0], y[1]);
    case 1: return -av_lm_ksin(y[0], y[1], 1);
    case 2: return -av_lm_kcos(y[0], y[1]);
    default: return av_lm_ksin(y[0], y[1], 1);
  }
}
/* tan(x + y), or -1 / tan(x + y) when `odd`, for |x + y| <= pi/4 (fdlibm's __kernel_tan). */
static double av_lm_ktan(double x, double y, int odd) {
  static const double T[] = { 3.33333333333334091986e-01, 1.33333333333201242699e-01, 5.39682539762260521377e-02, 2.18694882948595424599e-02,
    8.86323982359930005737e-03, 3.59207910759131235356e-03, 1.45620945432529025516e-03, 5.88041240820264096874e-04, 2.46463134818469906812e-04,
    7.81794442939557092300e-05, 7.14072491382608190305e-05, -1.85586374855275456654e-05, 2.59073051863633712884e-05 };
  const double pio4 = 7.85398163397448278999e-01, pio4lo = 3.06161699786838301793e-17;
  uint32_t hx = av_lm_hi(x); int big = (hx & 0x7fffffff) >= 0x3fe59428, neg = (int)(hx >> 31);
  /* |x| >= 0.6744: tan(pi/4 - x) is worked out instead */
  if (big) { if (neg) { x = -x; y = -y; } x = (pio4 - x) + (pio4lo - y); y = 0.0; }
  double z = x * x, w = z * z;
  double r = T[1] + w * (T[3] + w * (T[5] + w * (T[7] + w * (T[9] + w * T[11]))));
  double v = z * (T[2] + w * (T[4] + w * (T[6] + w * (T[8] + w * (T[10] + w * T[12])))));
  double s = z * x;
  r = y + z * (s * (r + v) + y) + s * T[0];
  w = x + r;
  if (big) { s = odd ? -1.0 : 1.0; v = s - 2.0 * (x + (r - (w * w) / (w + s))); return neg ? -v : v; }
  if (!odd) return w;
  /* -1 / (x + r) has up to 2 ulps of error when worked out as it is */
  double w1 = av_lm_from(av_lm_bits(w) & 0xffffffff00000000ULL);
  v = r - (w1 - x);
  double a0 = -1.0 / w, a = av_lm_from(av_lm_bits(a0) & 0xffffffff00000000ULL);
  return a + a0 * (1.0 + a * w1 + a * v);
}
static double av_lm_tan(double x) {
  uint32_t ix = av_lm_hi(x) & 0x7fffffff; double y[2];
  if (ix <= 0x3fe921fb) return ix < 0x3e400000 ? x : av_lm_ktan(x, 0, 0);
  if (ix >= 0x7ff00000) return x - x;
  int n = av_lm_rem_pio2(x, y);
  return av_lm_ktan(y[0], y[1], n & 1);
}
static double av_lm_atan(double x) {
  static const double atanhi[] = { 4.63647609000806093515e-01, 7.85398163397448278999e-01, 9.82793723247329054082e-01, 1.57079632679489655800e+00 };
  static const double atanlo[] = { 2.26987774529616870924e-17, 3.06161699786838301793e-17, 1.39033110312309984516e-17, 6.12323399573676603587e-17 };
  static const double aT[] = { 3.33333333333329318027e-01, -1.99999999998764832476e-01, 1.42857142725034663711e-01,
    -1.11111104054623557880e-01, 9.09088713343650656196e-02, -7.69187620504482999495e-02, 6.66107313738753120669e-02,
    -5.83357013379057348645e-02, 4.97687799461593236017e-02, -3.65315727442169155270e-02, 1.62858201153657823623e-02 };
  uint32_t hx = av_lm_hi(x), ix = hx & 0x7fffffff; int sign = (int)(hx >> 31), id;
  if (ix >= 0x44100000) { if (x != x) return x; double z = atanhi[3] + atanlo[3]; return sign ? -z : z; }
  if (ix < 0x3fdc0000) {
    if (ix < 0x3e400000) return x;
    id = -1;
  } else {
    x = fabs(x);
    if (ix < 0x3ff30000) {
      if (ix < 0x3fe60000) { id = 0; x = (2.0 * x - 1.0) / (2.0 + x); }
      else { id = 1; x = (x - 1.0) / (x + 1.0); }
    } else if (ix < 0x40038000) { id = 2; x = (x - 1.5) / (1.0 + 1.5 * x); }
    else { id = 3; x = -1.0 / x; }
  }
  double z = x * x, w = z * z;
  double s1 = z * (aT[0] + w * (aT[2] + w * (aT[4] + w * (aT[6] + w * (aT[8] + w * aT[10])))));
  double s2 = w * (aT[1] + w * (aT[3] + w * (aT[5] + w * (aT[7] + w * aT[9]))));
  if (id < 0) return x - x * (s1 + s2);
  z = atanhi[id] - (x * (s1 + s2) - atanlo[id] - x);
  return sign ? -z : z;
}
static double av_lm_atan2(double y, double x) {
  static const double pi = 3.1415926535897931160E+00, pi_lo = 1.2246467991473531772E-16, pio2 = 1.57079632679489655800e+00, pio4 = 7.85398163397448278999e-01;
  if (x != x || y != y) return x + y;
  uint32_t hx = av_lm_hi(x), hy = av_lm_hi(y);
  if (x == 1.0) return av_lm_atan(y);
  int m = (int)((hy >> 31) | ((hx >> 30) & 2));
  if (y == 0) { switch (m) { case 0: case 1: return y; case 2: return pi; default: return -pi; } }
  if (x == 0) return m & 1 ? -pio2 : pio2;
  if (isinf(x)) {
    if (isinf(y)) { switch (m) { case 0: return pio4; case 1: return -pio4; case 2: return 3 * pio4; default: return -3 * pio4; } }
    switch (m) { case 0: return 0.0; case 1: return -0.0; case 2: return pi; default: return -pi; }
  }
  if (isinf(y)) return m & 1 ? -pio2 : pio2;
  int ix = (int)((hx & 0x7fffffff) >> 20), iy = (int)((hy & 0x7fffffff) >> 20);
  double z;
  if (iy - ix > 64) z = pio2 + 0.5 * pi_lo;
  else if ((m & 2) && ix - iy > 64) z = 0.0;
  else z = av_lm_atan(fabs(y / x));
  switch (m) {
    case 0: return z;
    case 1: return -z;
    case 2: return pi - (z - pi_lo);
    default: return (z - pi_lo) - pi;
  }
}
static double av_lm_asin(double x) { return av_lm_atan2(x, sqrt((1.0 - x) * (1.0 + x))); }
static double av_lm_acos(double x) { return av_lm_atan2(sqrt((1.0 - x) * (1.0 + x)), x); }
static double av_lm_hypot(double a, double b) {
  a = fabs(a); b = fabs(b);
  if (isinf(a) || isinf(b)) return INFINITY;
  if (a != a || b != b) return a + b;
  if (a < b) { double t = a; a = b; b = t; }
  if (a == 0) return 0;
  double r = b / a;
  return a * sqrt(1.0 + r * r);
}
static double av_lm_cbrt(double x) {
  static const uint32_t B1 = 715094163, B2 = 696219795;
  static const double P0 = 1.87595182427177009643, P1 = -1.88497979543377169875, P2 = 1.621429720105354466140,
    P3 = -0.758397934778766047437, P4 = 0.145996192886612446982;
  uint64_t u = av_lm_bits(x); uint32_t hx = (uint32_t)(u >> 32) & 0x7fffffff;
  if (hx >= 0x7ff00000) return x + x;
  if (hx < 0x00100000) {
    u = av_lm_bits(x * 0x1p54); hx = (uint32_t)(u >> 32) & 0x7fffffff;
    if (hx == 0) return x;
    hx = hx / 3 + B2;
  } else hx = hx / 3 + B1;
  u &= 1ull << 63; u |= (uint64_t)hx << 32;
  double t = av_lm_from(u), r = (t * t) * (t / x);
  t = t * ((P0 + r * (P1 + r * P2)) + ((r * r) * r) * (P3 + r * P4));
  t = av_lm_from((av_lm_bits(t) + 0x80000000u) & 0xffffffffc0000000ull);
  double s = t * t; r = x / s;
  double w = t + t; r = (r - t) / (w + r);
  return t + t * r;
}
static double av_lm_sinh(double x) {
  double a = fabs(x), r;
  if (a != a || isinf(a)) return x;
  if (a < 22) { double e = av_lm_expm1(a); r = 0.5 * (e + e / (e + 1)); }
  else { double t = av_lm_exp(0.5 * a); r = (0.5 * t) * t; }
  return x < 0 ? -r : r;
}
static double av_lm_cosh(double x) {
  double a = fabs(x);
  if (a != a) return a;
  if (a < 22) { double w = av_lm_exp(a); return 0.5 * (w + 1 / w); }
  double t = av_lm_exp(0.5 * a);
  return (0.5 * t) * t;
}
static double av_lm_tanh(double x) {
  double a = fabs(x), r;
  if (a != a) return x;
  if (a > 22) r = 1.0;
  else { double e = av_lm_expm1(2 * a); r = e / (e + 2); }
  return x < 0 || (x == 0 && 1 / x < 0) ? -r : r;
}
static double av_lm_asinh(double x) {
  double ax = fabs(x), ix = 1.0 / ax;
  double r = fabs(av_lm_log1p(ax + ax / (av_lm_hypot(1.0, ix) + ix)));
  return x < 0 || (x == 0 && 1 / x < 0) ? -r : r;
}
static double av_lm_acosh(double x) { return x < 1.0 ? NAN : av_lm_log(x + sqrt(x - 1.0) * sqrt(x + 1.0)); }
static double av_lm_atanh(double x) { return 0.5 * av_lm_log1p((2.0 * x) / (1.0 - x)); }
/* B^e: whole exponents by repeated squaring, the rest as e^(e ln b), with the rules of C for the special
 * cases (0, 1, infinity, not a number, a negative base). */
static double av_lm_pow(double b, double e) {
  if (e == 0 || b == 1) return 1;
  if (b != b || e != e) return b + e;
  int whole = e == floor(e) && fabs(e) < 9.0e15, odd = whole && fmod(e, 2.0) != 0;
  if (isinf(e)) {
    double a = fabs(b);
    if (a == 1) return 1;
    return (a > 1) == (e > 0) ? INFINITY : 0.0;
  }
  if (b == 0 || isinf(b)) {
    int neg = 1 / b < 0 && odd; /* (-0)^odd, (-inf)^odd keep the sign */
    double r = (b == 0) == (e < 0) ? INFINITY : 0.0;
    return neg ? -r : r;
  }
  if (b < 0) {
    if (!whole) return NAN;
    double r = av_lm_pow(-b, e);
    return odd ? -r : r;
  }
  if (whole && fabs(e) <= 4096) { /* (exact for powers of two, as before) */
    double r = 1, x = b; int64_t n = (int64_t)fabs(e);
    while (n) { if (n & 1) r *= x; x *= x; n >>= 1; }
    return e < 0 ? 1 / r : r;
  }
  if (e == 0.5) return sqrt(b); /* (rounded correctly, as the C libraries give it) */
  return av_lm_exp(e * av_lm_log(b));
}
static double pow(double b, double e) { return av_lm_pow(b, e); }
/* 10^n for the runtime's own text of numbers (small, so that a program that does not use `**` or `math.pow`
 * does not carry `exp` and `log`). */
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
