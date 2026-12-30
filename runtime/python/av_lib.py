# The Python target's library: what `internal.math`, `text`, `bits`, `random`, `time`, `path`, `json`, `test`,
# `fs`, `process` and `regex` do, written in plain Python that CircuitPython also runs. compiler/python_lib.av
# embeds this file and copies into each generated file only the sections its program uses, with the sections
# they need.

#@ _av_stdio
# (`-t python`, every file: the interpreter reads and writes UTF-8 and "\n" on every system, where
# CPython on Windows uses the code page and "\r\n" for a pipe or a file. Boards have no `reconfigure`.)
for _av_io in (sys.stdout, sys.stderr):
    try:
        _av_io.reconfigure(encoding="utf-8", newline="\n")
    except Exception:
        pass
try:
    sys.stdin.reconfigure(encoding="utf-8")
except Exception:
    pass

#@ _av_os
import os as _av_os

# Stops at U+0000 in a path, program, argument or environment entry (the same message on every target).
def _av_nonul(*xs):
    for s in xs:
        if s is not None and "\0" in s:
            _av_panic("a path, program, argument or environment entry contains the character U+0000, where the system would cut it off")

#@ _av_time
import time as _av_time

#@ _av_struct
import struct as _av_struct

#@ _av_mf
# `f(x)`, NaN where Python's `math` raises (a value outside the function's domain).
def _av_mf(f, x):
    try:
        return f(x)
    except (ValueError, OverflowError):
        return _AV_NAN

#@ _av_mfn
# A function of `math`, or the same worked out from `exp` / `log` where a board's `math` lacks it.
def _av_mfn(n):
    f = getattr(math, n, None)
    if f is not None:
        return f
    e = math.exp
    lg = math.log
    if n == "sinh":
        return lambda x: (e(x) - e(-x)) / 2.0
    if n == "cosh":
        return lambda x: (e(x) + e(-x)) / 2.0
    if n == "tanh":
        return lambda x: (1.0 if x > 0 else -1.0) if abs(x) > 20 else (e(2.0 * x) - 1.0) / (e(2.0 * x) + 1.0)
    if n == "asinh":
        return lambda x: x if x == 0 or x != x or abs(x) == _AV_INF else (lg(abs(x) + math.sqrt(x * x + 1.0)) * (1.0 if x > 0 else -1.0))
    if n == "acosh":
        return lambda x: lg(x + math.sqrt(x * x - 1.0))
    if n == "atanh":
        return lambda x: x if x == 0 else 0.5 * lg((1.0 + x) / (1.0 - x))
    if n == "log2":
        return lambda x: lg(x) / 0.6931471805599453
    if n == "log10":
        return lambda x: lg(x) / 2.302585092994046
    if n == "hypot":
        return _av_hyp
    return None

# Hypot without `math.hypot`: the plain sum when it neither overflows nor underflows, else scaled.
def _av_hyp(a, b):
    a = abs(a)
    b = abs(b)
    if a == _AV_INF or b == _AV_INF:
        return _AV_INF
    if a != a or b != b:
        return a + b
    s = a * a + b * b
    if s != _AV_INF and s > 1e-290:
        return math.sqrt(s)
    if a < b:
        a, b = b, a
    if a == 0:
        return a + b
    r = b / a
    return a * math.sqrt(1.0 + r * r)

# MicroPython's `math` raises ValueError where `exp(x)` overflows, also inside `sinh` / `cosh` whose result is
# still finite up to about 710: e^(x/2) * e^(x/2) / 2 then.
def _av_bigsh(x):
    try:
        t = math.exp(x / 2.0)
    except (OverflowError, ValueError):
        return _AV_INF
    return (t / 2.0) * t

#@ _av_exp
def _av_exp(x):
    try:
        return math.exp(x)
    except (OverflowError, ValueError):
        return _AV_INF

#@ _av_log _av_mfn
# `log`, `log2`, `log10`: -inf at 0, NaN below.
def _av_log(n, x):
    if x != x or x < 0:
        return _AV_NAN
    if x == 0:
        return -_AV_INF
    if x == _AV_INF:
        return _AV_INF
    return _av_mfn(n)(x)

#@ _av_cbrt
# (not `math.cbrt`: glibc's is an ulp off for 27.0; a Newton step rounds the cube root right)
def _av_cbrt(x):
    if x != x or x == 0 or x == _AV_INF or x == -_AV_INF:
        return x
    a = abs(x)
    r = a ** (1.0 / 3.0)
    n = r - (r * r * r - a) / (3.0 * r * r)
    if n - n == 0:
        r = n
    # A whole cube root exactly: single-precision floats land an ulp off
    if r < 1048576.0:
        t = float(int(r + 0.5))
        if t * t * t == a:
            r = t
    return r if x > 0 else -r

#@ _av_hypot _av_mfn
def _av_hypot(a, b):
    try:
        return _av_mfn("hypot")(a, b)
    except (OverflowError, ValueError):
        return _AV_INF

#@ _av_sinh _av_mfn
# (odd: worked out on the positive side, as the interpreter does)
def _av_sinh(x):
    if x < 0:
        return -_av_sinh(-x)
    try:
        return _av_mfn("sinh")(x)
    except (OverflowError, ValueError):
        return _av_bigsh(x)

#@ _av_cosh _av_mfn
def _av_cosh(x):
    try:
        return _av_mfn("cosh")(x)
    except (OverflowError, ValueError):
        return _av_bigsh(abs(x))

#@ _av_tanh _av_mfn
def _av_tanh(x):
    return _av_mfn("tanh")(x)

#@ _av_asinh _av_mfn
def _av_asinh(x):
    return _av_mfn("asinh")(x)

#@ _av_acosh _av_mfn
def _av_acosh(x):
    if x != x or x < 1:
        return _AV_NAN
    if x == _AV_INF:
        return x
    return _av_mfn("acosh")(x)

#@ _av_atanh _av_mfn
def _av_atanh(x):
    if x == 1:
        return _AV_INF
    if x == -1:
        return -_AV_INF
    if x != x or x > 1 or x < -1:
        return _AV_NAN
    return _av_mfn("atanh")(x)

#@ _av_trunc
# (`x % 1.0 == 0`: already whole; a board without long integers cannot make an int past 2^30)
def _av_trunc(x):
    if x != x or x == _AV_INF or x == -_AV_INF or x % 1.0 == 0:
        return x
    t = float(math.trunc(x))
    return t if t != 0 else math.copysign(0.0, x)

#@ _av_floor
def _av_floor(x):
    if x != x or x == _AV_INF or x == -_AV_INF or x % 1.0 == 0:
        return x
    t = float(math.floor(x))
    return t if t != 0 else math.copysign(0.0, x)

#@ _av_ceil
def _av_ceil(x):
    if x != x or x == _AV_INF or x == -_AV_INF or x % 1.0 == 0:
        return x
    t = float(math.ceil(x))
    return t if t != 0 else math.copysign(0.0, x)

#@ _av_mround
# Half away from zero.
def _av_mround(x):
    if x != x or x == _AV_INF or x == -_AV_INF or x % 1.0 == 0:
        return x
    t = float(math.trunc(x))
    d = x - t
    if d >= 0.5:
        return t + 1.0
    if d <= -0.5:
        return t - 1.0
    return t if t != 0 else math.copysign(0.0, x)

#@ _av_sign
def _av_sign(x):
    if x != x or x == 0:
        return x
    return 1.0 if x > 0 else -1.0

#@ _av_fmin
def _av_fmin(a, b):
    if a != a:
        return b
    if b != b:
        return a
    return a if a <= b else b

#@ _av_fmax
def _av_fmax(a, b):
    if a != a:
        return b
    if b != b:
        return a
    return a if a >= b else b

#@ _av_fpow
# (CPython raises OverflowError for a result too large and ValueError outside the domain; MicroPython
# raises ValueError for both)
def _av_fpow(a, b):
    try:
        return math.pow(a, b)
    except (OverflowError, ValueError):
        if b != b or a != a:
            return _AV_NAN
        odd = b - b == 0 and abs(math.fmod(b, 2.0)) == 1.0
        if a == 0:
            return -_AV_INF if odd and math.copysign(1.0, a) < 0 else _AV_INF
        if a < 0 and b - b == 0 and math.fmod(b, 1.0) != 0:
            return _AV_NAN
        return -_AV_INF if a < 0 and odd else _AV_INF

#@ _av_isnan
def _av_isnan(x):
    return x != x

#@ _av_isfin
def _av_isfin(x):
    return x == x and x != _AV_INF and x != -_AV_INF

#@ _av_gcd
def _av_gcd(a, b):
    a = abs(a)
    b = abs(b)
    while b:
        a, b = b, a % b
    return a

#@ _av_lcm _av_gcd
def _av_lcm(a, b):
    if a == 0 or b == 0:
        return 0
    return abs(a) // _av_gcd(a, b) * abs(b)

#@ _av_powmod
def _av_powmod(b, e, m):
    if e < 0 or m <= 0:
        _av_panic("powMod needs an exponent of 0 or more and a modulus above 0 (got " + str(e) + " and " + str(m) + ")")
    b = b % m
    r = 1 % m
    while e > 0:
        if e & 1:
            r = r * b % m
        b = b * b % m
        e >>= 1
    return r

#@ _av_m64
# The 64-bit mask, made at run time: a board without long integers can hold neither it nor a
# literal of it (one such literal stops the whole file from compiling there); there the helpers
# work on the bits the board has.
try:
    _AV_M64 = (1 << 64) - 1
    _AV_B63 = 1 << 63
except Exception:
    _AV_M64 = -1
    _AV_B63 = 0

#@ _av_i64 _av_m64
def _av_i64(v):
    v &= _AV_M64
    return v - _AV_M64 - 1 if _AV_B63 and v >= _AV_B63 else v

def _av_ushr(a, n):
    return _av_i64((a & _AV_M64) >> (n & 63))

#@ _av_popcount _av_m64
def _av_popcount(a):
    return bin(a & _AV_M64).count("1")

#@ _av_clz _av_m64
def _av_clz(a):
    v = a & _AV_M64
    return 64 if v == 0 else 66 - len(bin(v))

#@ _av_ctz _av_m64
def _av_ctz(a):
    v = a & _AV_M64
    return 64 if v == 0 else len(bin(v & -v)) - 3

#@ _av_rotl _av_i64
def _av_rotl(a, n):
    v = a & _AV_M64
    k = n & 63
    return _av_i64((v << k) | (v >> (64 - k)))

#@ _av_rotr _av_i64
def _av_rotr(a, n):
    v = a & _AV_M64
    k = n & 63
    return _av_i64((v >> k) | (v << (64 - k)))

#@ _av_fbytes _av_struct
def _av_fbytes(x):
    return list(_av_struct.pack("<d", x))

#@ _av_ffrombytes _av_struct
def _av_ffrombytes(b):
    if len(b) != 8:
        _av_panic("floatFromBytes needs 8 bytes, but got " + str(len(b)))
    return _av_struct.unpack("<d", bytes(b))[0]

#@ _av_tobase
def _av_tobase(n, base, digits=0):
    if base < 2 or base > 36:
        _av_panic("toBase needs a base from 2 to 36 (got " + str(base) + ")")
    v = -n if n < 0 else n
    out = []
    while True:
        out.append("0123456789abcdefghijklmnopqrstuvwxyz"[v % base])
        v //= base
        if v == 0:
            break
    want = 1024 if digits is not None and digits > 1024 else (digits or 0)
    while len(out) < want:
        out.append("0")
    if n < 0:
        out.append("-")
    out.reverse()
    return "".join(out)

#@ _av_frombase
def _av_frombase(t, base):
    if base < 2 or base > 36:
        _av_panic("fromBase needs a base from 2 to 36 (got " + str(base) + ")")
    neg = t[:1] == "-"
    ds = t[1:] if neg or t[:1] == "+" else t
    if ds == "":
        _av_panic("`" + t + "` is not a base-" + str(base) + " number")
    limit = (1 << 63) if neg else (1 << 63) - 1
    v = 0
    for ch in ds:
        c = ord(ch)
        d = c - 48 if 48 <= c <= 57 else (c - 87 if 97 <= c <= 122 else (c - 55 if 65 <= c <= 90 else 99))
        if d >= base:
            _av_panic("`" + t + "` is not a base-" + str(base) + " number")
        v = v * base + d
        if v > limit:
            _av_panic("`" + t + "` is too large for an integer")
    return -v if neg else v

#@ _av_tohex
def _av_tohex(data):
    return "".join(["%02x" % (b & 255) for b in data])

#@ _av_fromhex
def _av_fromhex(t):
    b = t.encode("utf-8")
    if len(b) % 2 != 0:
        _av_panic("invalid hexadecimal text: it needs two characters per byte")
    out = []
    for i in range(0, len(b), 2):
        hi = _av_hexd(b[i])
        lo = _av_hexd(b[i + 1])
        if hi < 0 or lo < 0:
            _av_panic("invalid hexadecimal text: only 0-9 and a-f are allowed")
        out.append(hi * 16 + lo)
    return out

def _av_hexd(c):
    if 48 <= c <= 57:
        return c - 48
    if 97 <= c <= 102:
        return c - 87
    if 65 <= c <= 70:
        return c - 55
    return -1

#@ _av_tob64
_AV_B64 = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/"

def _av_tob64(data):
    out = []
    n0 = len(data)
    for i in range(0, n0, 3):
        n = min(3, n0 - i)
        v = (data[i] << 16) | ((data[i + 1] if n > 1 else 0) << 8) | (data[i + 2] if n > 2 else 0)
        out.append(_AV_B64[v >> 18] + _AV_B64[(v >> 12) & 63] + (_AV_B64[(v >> 6) & 63] if n > 1 else "=") + (_AV_B64[v & 63] if n > 2 else "="))
    return "".join(out)

#@ _av_fromb64 _av_tob64
def _av_fromb64(t):
    b = t.encode("utf-8")
    end = len(b)
    k = 0
    while k < 2 and end > 0 and b[end - 1] == 61:
        end -= 1
        k += 1
    out = []
    acc = 0
    bits = 0
    for i in range(end):
        d = _AV_B64.find(chr(b[i])) if b[i] < 128 else -1
        if d < 0:
            _av_panic("invalid Base64 text")
        acc = ((acc << 6) | d) & 0xFFFFFF
        bits += 6
        if bits >= 8:
            bits -= 8
            out.append((acc >> bits) & 255)
    if end % 4 == 1:
        _av_panic("invalid Base64 text")
    return out

#@ _av_toutf16
def _av_toutf16(s):
    out = []
    for ch in s:
        c = ord(ch)
        if c < 0x10000:
            out.append(c)
        else:
            out.append(0xD800 + ((c - 0x10000) >> 10))
            out.append(0xDC00 + ((c - 0x10000) & 1023))
    return out

#@ _av_fromutf16
def _av_fromutf16(units):
    out = []
    n = len(units)
    i = 0
    while i < n:
        u = units[i] & 0xFFFF
        i += 1
        if u < 0xD800 or u > 0xDFFF:
            out.append(chr(u))
        elif u <= 0xDBFF and i < n and 0xDC00 <= (units[i] & 0xFFFF) <= 0xDFFF:
            out.append(chr(0x10000 + (u - 0xD800) * 1024 + ((units[i] & 0xFFFF) - 0xDC00)))
            i += 1
        else:
            out.append("�")
    return "".join(out)

#@ _av_tobytes
def _av_tobytes(s):
    return list(s.encode("utf-8"))

#@ _av_frombytes
# MicroPython's `decode` lets overlong forms, surrogates and values past U+10FFFF through: there only bytes
# below 0x80 take the short way
try:
    bytes([192, 128]).decode("utf-8")
    _AV_U8LAX = True
except Exception:
    _AV_U8LAX = False

def _av_frombytes(data):
    try:
        if not _AV_U8LAX or len(data) == 0 or max(data) < 0x80:
            return bytes(data).decode("utf-8")
    except Exception:
        pass
    out = []
    n = len(data)
    i = 0
    while i < n:
        b = data[i]
        if b < 0x80:
            out.append(chr(b))
            i += 1
            continue
        w = 2 if 0xC2 <= b <= 0xDF else (3 if 0xE0 <= b <= 0xEF else (4 if 0xF0 <= b <= 0xF4 else 0))
        good = 0
        bad = 1
        if w > 0 and i + 1 < n:
            b1 = data[i + 1]
            c1 = 0x80 <= b1 < 0xC0
            if w == 2:
                ok = c1
            elif w == 3:
                ok = (b == 0xE0 and 0xA0 <= b1 <= 0xBF) or (0xE1 <= b <= 0xEC and c1) or (b == 0xED and 0x80 <= b1 <= 0x9F) or (b >= 0xEE and c1)
            else:
                ok = (b == 0xF0 and 0x90 <= b1 <= 0xBF) or (0xF1 <= b <= 0xF3 and c1) or (b == 0xF4 and 0x80 <= b1 <= 0x8F)
            if ok:
                bad = 2
                if w == 2:
                    good = 2
                elif i + 2 < n and 0x80 <= data[i + 2] < 0xC0:
                    bad = 3
                    if w == 3:
                        good = 3
                    elif i + 3 < n and 0x80 <= data[i + 3] < 0xC0:
                        good = 4
        if good > 0:
            out.append(bytes(data[i:i + good]).decode("utf-8"))
            i += good
        else:
            out.append("�")
            i += bad
    return "".join(out)

#@ _av_fromcode
def _av_fromcode(c):
    if c < 0 or c > 0x10FFFF or 0xD800 <= c <= 0xDFFF:
        _av_panic("invalid character code " + str(c))
    return chr(c)

#@ _av_chars
# The upper- (`up`) or lower-case partner of a character, for the alphabets every target agrees
# on: ASCII, accented Latin, Greek, Cyrillic.
def _av_casecp(c, up):
    if c < 0x80:
        if up:
            return c - 32 if 97 <= c <= 122 else c
        return c + 32 if 65 <= c <= 90 else c
    if up:
        if 0xE0 <= c <= 0xFE and c != 0xF7:
            return c - 32
        if c == 0xFF:
            return 0x178
        if 0x3B1 <= c <= 0x3C9 and c != 0x3C2:
            return c - 32
        if c == 0x3AC:
            return 0x386
        if 0x3AD <= c <= 0x3AF:
            return c - 37
        if c == 0x3CC:
            return 0x38C
        if c == 0x3CD or c == 0x3CE:
            return c - 63
        if 0x430 <= c <= 0x44F:
            return c - 32
        if 0x450 <= c <= 0x45F:
            return c - 80
    else:
        if 0xC0 <= c <= 0xDE and c != 0xD7:
            return c + 32
        if c == 0x178:
            return 0xFF
        if 0x391 <= c <= 0x3A9 and c != 0x3A2:
            return c + 32
        if c == 0x386:
            return 0x3AC
        if 0x388 <= c <= 0x38A:
            return c + 37
        if c == 0x38C:
            return 0x3CC
        if c == 0x38E or c == 0x38F:
            return c + 63
        if 0x410 <= c <= 0x42F:
            return c + 32
        if 0x400 <= c <= 0x40F:
            return c + 80
    if 0x100 <= c <= 0x17F and c not in (0x130, 0x131, 0x138, 0x149, 0x178, 0x17F):
        odd = (0x139 <= c <= 0x148) or (0x179 <= c <= 0x17E)
        is_up = (c & 1) == 1 if odd else (c & 1) == 0
        if up and not is_up:
            return c - 1
        if not up and is_up:
            return c + 1
    return c

# Whether every character of `s` is of the kind (0 digit, 1 letter, 2 letter or digit, 3 space,
# 4 upper case, 5 lower case); false for "".
def _av_chars(s, kind):
    if len(s) == 0:
        return False
    for ch in s:
        c = ord(ch)
        digit = 0x30 <= c <= 0x39
        upper = _av_casecp(c, False) != c or c == 0x130
        lower = _av_casecp(c, True) != c or c in (0xDF, 0x131, 0x138, 0x149, 0x17F, 0x390, 0x3B0, 0x3C2)
        if kind == 0:
            ok = digit
        elif kind == 1:
            ok = upper or lower
        elif kind == 2:
            ok = digit or upper or lower
        elif kind == 3:
            ok = c == 0x20 or 0x09 <= c <= 0x0D
        elif kind == 4:
            ok = upper
        else:
            ok = lower
        if not ok:
            return False
    return True

#@ _av_tformat
# Fixed decimals as JS `toFixed`: the exact value of the double, rounded to `d` decimals, half
# and above away from zero.
def _av_tformat(x, d):
    if x != x:
        return "nan"
    if x == _AV_INF:
        return "inf"
    if x == -_AV_INF:
        return "-inf"
    d = 0 if d < 0 else (20 if d > 20 else d)
    try:
        return _av_tformat1(x, d)
    except (OverflowError, ValueError):
        return "%.*f" % (d, x)

def _av_tformat1(x, d):
    neg = x < 0
    m, e = math.frexp(-x if neg else x)
    n = int(m * 9007199254740992.0)
    e -= 53
    s = 10 ** d
    if e >= 0:
        q = (n * s) << e
    else:
        den = 1 << -e
        q, r = divmod(n * s, den)
        if 2 * r >= den:
            q += 1
    t = str(q)
    if d > 0:
        if len(t) <= d:
            t = "0" * (d + 1 - len(t)) + t
        t = t[:len(t) - d] + "." + t[len(t) - d:]
    return "-" + t if neg else t

#@ _av_fs
# A float as `print` writes it: whole numbers below 1e21 with `.0`, else the shortest digits that
# read back the same, laid out as JS `Number#toString`.
def _av_fs(x):
    if x != x:
        return "nan"
    if x == _AV_INF:
        return "inf"
    if x == -_AV_INF:
        return "-inf"
    neg = x < 0 or (x == 0 and math.copysign(1.0, x) < 0)
    a = -x if neg else x
    sign = "-" if neg else ""
    if a < 1e21 and a % 1.0 == 0:
        try:
            return sign + str(int(a)) + ".0"
        except (OverflowError, ValueError):
            return sign + ("%.0f" % a) + ".0"
    r = _av_repr(a)
    e = 0
    at = r.find("e")
    if at >= 0:
        e = int(r[at + 1:])
        r = r[:at]
    dot = r.find(".")
    ip = r if dot < 0 else r[:dot]
    digits = ip + ("" if dot < 0 else r[dot + 1:])
    st = digits.lstrip("0")
    n = len(ip) + e - (len(digits) - len(st))
    digits = st.rstrip("0") or "0"
    k = len(digits)
    if k <= n <= 21:
        body = digits + "0" * (n - k)
    elif 0 < n <= 21:
        body = digits[:n] + "." + digits[n:]
    elif -6 < n <= 0:
        body = "0." + "0" * (-n) + digits
    else:
        x1 = n - 1
        body = digits[:1] + ("." + digits[1:] if k > 1 else "") + "e" + ("+" if x1 >= 0 else "-") + str(abs(x1))
    return sign + body

#@ _av_path
# File paths as text: `/` and `\` both separate parts, `C:` at the start is a drive, the
# results use `/` (runtime/x86/path.av).
def _av_psep(c):
    return c == "/" or c == "\\"

def _av_pdrive(p):
    return len(p) >= 2 and p[1] == ":" and (("a" <= p[0] <= "z") or ("A" <= p[0] <= "Z"))

def _av_pisabs(p):
    return (len(p) > 0 and _av_psep(p[0])) or _av_pdrive(p)

def _av_pslash(p):
    return p.replace("\\", "/")

def _av_pjoin(a, b):
    if b == "":
        return _av_pslash(a)
    if a == "" or _av_pisabs(b):
        return _av_pslash(b)
    return _av_pslash(a.rstrip("/\\") + "/" + b)

def _av_pjoinall(parts):
    acc = ""
    for p in parts:
        acc = _av_pjoin(acc, p)
    return acc

def _av_plast(p):
    return max(p.rfind("/"), p.rfind("\\"))

def _av_pbase(p):
    return p[_av_plast(p) + 1:]

def _av_pext(p):
    b = _av_pbase(p)
    i = b.rfind(".")
    return b[i:] if i > 0 else ""

def _av_pstem(p):
    b = _av_pbase(p)
    i = b.rfind(".")
    return b[:i] if i > 0 else b

def _av_pdir(p):
    q = _av_pslash(p)
    d = 2 if _av_pdrive(q) else 0
    i = q.rfind("/")
    if i < 0:
        return "."
    j = i
    while j > d and q[j - 1] == "/":
        j -= 1
    if j > d:
        return q[:j]
    return q[:d] + ("//" if d == 0 and i == 1 and i + 1 < len(q) else "/")

def _av_pnorm(p):
    drive = p[:2] if _av_pdrive(p) else ""
    rest = p[len(drive):]
    lead = 0
    while lead < len(rest) and _av_psep(rest[lead]):
        lead += 1
    root = "" if lead == 0 else ("//" if lead == 2 and drive == "" else "/")
    parts = []
    for part in _av_pslash(rest).split("/"):
        if part == "" or part == ".":
            continue
        if part != "..":
            parts.append(part)
        elif len(parts) > 0 and parts[-1] != "..":
            parts.pop()
        elif root == "":
            parts.append("..")
    return (drive + root + "/".join(parts)) or "."

def _av_pabs(p):
    if _av_pisabs(p):
        return _av_pnorm(p)
    return _av_pnorm(_av_cwd() + "/" + p)

def _av_cwd():
    try:
        import os
        return os.getcwd()
    except Exception:
        return "/"

def _av_proot(n):
    root = 2 if _av_pdrive(n) else 0
    while root < len(n) and n[root] == "/":
        root += 1
    rest = n[root:]
    return (n[:root], [] if rest == "" or rest == "." else rest.split("/"))

def _av_prel(frm, to):
    a = _av_pnorm(frm)
    b = _av_pnorm(to)
    if _av_pisabs(a) != _av_pisabs(b) or a == ".." or a.startswith("../"):
        a = _av_pabs(frm)
        b = _av_pabs(to)
    ra, pa = _av_proot(a)
    rb, pb = _av_proot(b)
    if ra != rb:
        return b
    same = 0
    while same < len(pa) and same < len(pb) and pa[same] == pb[same]:
        same += 1
    return "/".join([".."] * (len(pa) - same) + pb[same:]) or "."

#@ _av_rbytes _av_os
# The per-target part of `internal.random` (lib/crypto/random.av, which checks what it gets): os.urandom, the
# system's random source (on a board, its hardware generator). Never Python's `random` module; without
# a source the program stops.
def _av_rbytes(n):
    if n <= 0:
        return []
    try:
        b = list(_av_os.urandom(n))
    except Exception:
        _av_panic("random: os.urandom gave no random bytes (Python), so the program stops (there is no weaker source to fall back on)")
    if len(b) != n:
        _av_panic("random: os.urandom gave " + str(len(b)) + " of " + str(n) + " random bytes (Python), so the program stops")
    return b

#@ _av_rnd _av_rbytes
# `Math.random()`: 53 random bits / 2^53, worked out in floats; a board with single
# floats can round up to 1.0, which is drawn again.
def _av_rnd():
    while True:
        b = _av_rbytes(7)
        v = float(b[0] % 32)
        for i in range(1, 7):
            v = v * 256.0 + b[i]
        r = v / 9007199254740992.0
        if r < 1.0:
            return r

#@ _av_now _av_time
def _av_now():
    f = getattr(_av_time, "time_ns", None)
    if f is not None:
        return f() // 1000000
    return int(_av_time.time()) * 1000

#@ _av_clock _av_time
# Milliseconds since the program started.
def _av_clock_ms():
    f = getattr(_av_time, "perf_counter_ns", None)
    if f is not None:
        return f() / 1000000.0
    return _av_time.monotonic() * 1000.0

_av_t0 = _av_clock_ms()

def _av_clock():
    return _av_clock_ms() - _av_t0

#@ _av_sleep _av_time
def _av_sleep(ms):
    try:
        sys.stdout.flush()
    except Exception:
        pass
    if ms > 0:
        _av_time.sleep(ms / 1000.0)

#@ _av_iso
def _av_dig(n, w):
    if n < 0:
        s = str(-n)
        return "-" + "0" * (w - 1 - len(s)) + s
    s = str(n)
    return "0" * (w - len(s)) + s

def _av_iso(ms):
    days = ms // 86400000
    rem = ms % 86400000
    z = days + 719468
    era = z // 146097
    doe = z % 146097
    yoe = (doe - doe // 1460 + doe // 36524 - doe // 146096) // 365
    doy = doe - (365 * yoe + yoe // 4 - yoe // 100)
    mp = (5 * doy + 2) // 153
    d = doy - (153 * mp + 2) // 5 + 1
    m = mp + 3 if mp < 10 else mp - 9
    y = yoe + era * 400 + (1 if m <= 2 else 0)
    return _av_dig(y, 4) + "-" + _av_dig(m, 2) + "-" + _av_dig(d, 2) + "T" + _av_dig(rem // 3600000, 2) + ":" + _av_dig(rem // 60000 % 60, 2) + ":" + _av_dig(rem // 1000 % 60, 2) + "." + _av_dig(rem % 1000, 3) + "Z"

#@ _av_parseiso
def _av_isonum(t, at, count):
    if at + count > len(t):
        return -1
    v = 0
    for k in range(count):
        c = ord(t[at + k])
        if c < 48 or c > 57:
            return -1
        v = v * 10 + (c - 48)
    return v

def _av_isois(t, at, ch):
    return at < len(t) and t[at] == ch

def _av_parseiso(t):
    r = _av_parseiso1(t)
    if r is None:
        _av_panic("invalid date `" + t + "` (expected YYYY-MM-DD or YYYY-MM-DDTHH:MM:SSZ)")
    return r

def _av_parseiso1(t):
    n = len(t)
    y = _av_isonum(t, 0, 4)
    m = _av_isonum(t, 5, 2)
    d = _av_isonum(t, 8, 2)
    if y < 0 or m < 0 or d < 0 or not _av_isois(t, 4, "-") or not _av_isois(t, 7, "-"):
        return None
    h = 0
    mi = 0
    sec = 0
    millis = 0
    offset = 0
    at = 10
    if at < n:
        if not _av_isois(t, 10, "T") or not _av_isois(t, 13, ":") or not _av_isois(t, 16, ":"):
            return None
        h = _av_isonum(t, 11, 2)
        mi = _av_isonum(t, 14, 2)
        sec = _av_isonum(t, 17, 2)
        if h < 0 or mi < 0 or sec < 0:
            return None
        at = 19
        if _av_isois(t, at, "."):
            at += 1
            count = 0
            scale = 100
            while count < 3 and at < n and "0" <= t[at] <= "9":
                millis += (ord(t[at]) - 48) * scale
                scale //= 10
                count += 1
                at += 1
            if count == 0:
                return None
        if _av_isois(t, at, "Z"):
            at += 1
        elif _av_isois(t, at, "+") or _av_isois(t, at, "-"):
            oh = _av_isonum(t, at + 1, 2)
            om = _av_isonum(t, at + 4, 2)
            if oh < 0 or om < 0 or not _av_isois(t, at + 3, ":") or oh > 23 or om > 59:
                return None
            offset = (oh * 3600000 + om * 60000) * (-1 if t[at] == "-" else 1)
            at += 6
        if at != n:
            return None
    dim = (29 if (y % 4 == 0 and y % 100 != 0) or y % 400 == 0 else 28) if m == 2 else (30 if m in (4, 6, 9, 11) else 31)
    if m < 1 or m > 12 or d < 1 or d > dim or h > 23 or mi > 59 or sec > 59:
        return None
    y2 = y - 1 if m <= 2 else y
    era = y2 // 400
    yoe = y2 % 400
    doy = (153 * (m - 3 if m > 2 else m + 9) + 2) // 5 + d - 1
    doe = yoe * 365 + yoe // 4 - yoe // 100 + doy
    days = era * 146097 + doe - 719468
    return days * 86400000 + h * 3600000 + mi * 60000 + sec * 1000 + millis - offset

#@ _av_aeq
def _av_aeq(a, b):
    x = _av_s(a, True)
    y = _av_s(b, True)
    if x != y:
        _av_panic("assertEq failed: expected " + y + ", got " + x)

#@ _av_ane
def _av_ane(a, b):
    x = _av_s(a, True)
    if x == _av_s(b, True):
        _av_panic("assertNe failed: both are " + x)

#@ _av_anear _av_fs
def _av_anear(a, b, tol=None):
    tol = 1e-9 if tol is None else tol
    if not (a == b or abs(a - b) <= tol):
        _av_panic("assertNear failed: expected " + _av_fs(b) + " (give or take " + _av_fs(tol) + "), got " + _av_fs(a))

#@ _av_athrows
# The error message of a function that is expected to fail.
def _av_athrows(name, f, text=None):
    if not callable(f):
        _av_panic(name + " needs a function to call, written as `() => { ... }`")
    failed = False
    message = ""
    try:
        f()
    except Exception as e:
        failed = True
        v = _av_caught(e)
        if type(v) is _AvError:
            message = v.message
        elif type(v) is str:
            message = v
        elif type(v).__name__ == "Error" and hasattr(v, "message"):
            message = _av_s(v.message)
        else:
            message = _av_s(v, True)
    if not failed:
        _av_panic(name + " failed: the function finished without an error")
    if text is not None and text not in message:
        _av_panic(name + " failed: the error message `" + message + "` does not contain `" + text + "`")

#@ _av_jstr
# A JSON string: quoted, with `"`, `\` and control characters escaped.
def _av_jstr(s):
    out = ["\""]
    for c in s:
        o = ord(c)
        if c == "\"":
            out.append("\\\"")
        elif c == "\\":
            out.append("\\\\")
        elif o < 0x20:
            if o == 8:
                out.append("\\b")
            elif o == 9:
                out.append("\\t")
            elif o == 10:
                out.append("\\n")
            elif o == 12:
                out.append("\\f")
            elif o == 13:
                out.append("\\r")
            else:
                out.append("\\u%04x" % o)
        else:
            out.append(c)
    out.append("\"")
    return "".join(out)

#@ _av_jwrite _av_jstr _av_fs
# `json.stringify(v, indent)`.
def _av_jwrite(v, indent, tab):
    ind = 0 if indent is None else indent
    ind = 0 if ind < 0 else (10 if ind > 10 else ind)
    byclass = {}
    if tab is not None:
        for k in tab:
            e = tab[k]
            byclass[e[0]] = e
    out = []
    _av_jw(v, ind, 0, out, byclass)
    return "".join(out)

def _av_jnl(out, ind, d):
    if ind > 0:
        out.append("\n" + " " * (ind * d))

def _av_jlist(items, ind, d, out, byc):
    if len(items) == 0:
        out.append("[]")
        return
    out.append("[")
    first = True
    for x in items:
        if not first:
            out.append(",")
        first = False
        _av_jnl(out, ind, d + 1)
        _av_jw(x, ind, d + 1, out, byc)
    _av_jnl(out, ind, d)
    out.append("]")

def _av_jobj(entries, ind, d, out, byc):
    if len(entries) == 0:
        out.append("{}")
        return
    out.append("{")
    first = True
    for k, x in entries:
        if not first:
            out.append(",")
        first = False
        _av_jnl(out, ind, d + 1)
        out.append(_av_jstr(k))
        out.append(": " if ind > 0 else ":")
        _av_jw(x, ind, d + 1, out, byc)
    _av_jnl(out, ind, d)
    out.append("}")

def _av_jw(v, ind, d, out, byc):
    if v is None:
        out.append("null")
        return
    t = type(v)
    if t is bool:
        out.append("true" if v else "false")
    elif t is int:
        out.append(str(v))
    elif t is float:
        if v != v or v == _AV_INF or v == -_AV_INF:
            out.append("null")
        else:
            s = _av_fs(v)
            out.append(s[:-2] if s.endswith(".0") else s)
    elif t is str:
        out.append(_av_jstr(v))
    elif t is list or t is set:
        _av_jlist(list(v), ind, d, out, byc)
    elif t.__name__ == "_AvSet":
        # An Aevium `Set`: python_prelude.av `set`, an `_AvMap` in the order the values were added
        _av_jlist(list(v.d), ind, d, out, byc)
    elif t is _AvMap:
        _av_jobj([(_av_s(k), v[k]) for k in v], ind, d, out, byc)
    elif t is tuple:
        _av_jobj([("_" + str(i), v[i]) for i in range(len(v))], ind, d, out, byc)
    elif t in byc:
        e = byc[t]
        if e[1] == 0:
            _av_jobj([(f[0], getattr(v, f[1])) for f in e[3]], ind, d, out, byc)
        else:
            name, fields = e[3][v._tag]
            if len(fields) == 0:
                out.append(_av_jstr(name))
            else:
                es = [("type", name)]
                for k in range(len(fields)):
                    es.append((fields[k][0], v._v[k]))
                _av_jobj(es, ind, d, out, byc)
    elif t is _AvError or isinstance(v, _AvError):
        _av_jobj([("message", v.message)], ind, d, out, byc)
    elif callable(v):
        _av_panic("cannot convert a function to JSON")
    else:
        _av_panic("cannot convert a Python object to JSON; convert it to Aevium values first")

#@ _av_jparse
# `json.parse(text)`: numbers that are whole (and not too big) are integers; an object is a Map
# in the order of the text.
class _AvJsonBad(Exception):
    pass

class _AvJ:
    def __init__(self, s):
        self.s = s
        self.n = len(s)
        self.pos = 0
        self.odd = False

    def bad(self):
        raise _AvJsonBad()

    def ws(self):
        s = self.s
        while self.pos < self.n and s[self.pos] in " \n\t\r":
            self.pos += 1

    def hex4(self):
        v = 0
        for k in range(4):
            if self.pos >= self.n:
                self.bad()
            c = self.s[self.pos]
            if "0" <= c <= "9":
                d = ord(c) - 48
            elif "a" <= c <= "f":
                d = ord(c) - 87
            elif "A" <= c <= "F":
                d = ord(c) - 55
            else:
                self.bad()
            v = v * 16 + d
            self.pos += 1
        return v

    def string(self):
        s = self.s
        self.pos += 1
        out = []
        start = self.pos
        while True:
            if self.pos >= self.n:
                self.bad()
            c = s[self.pos]
            if c == "\"":
                out.append(s[start:self.pos])
                self.pos += 1
                return "".join(out)
            if ord(c) < 0x20:
                self.bad()
            if c != "\\":
                self.pos += 1
                continue
            out.append(s[start:self.pos])
            self.pos += 1
            if self.pos >= self.n:
                self.bad()
            e = s[self.pos]
            k = "ntrbf\"\\/".find(e)
            if k >= 0:
                out.append("\n\t\r\b\f\"\\/"[k])
                self.pos += 1
            elif e == "u":
                self.pos += 1
                cp = self.hex4()
                if 0xD800 <= cp <= 0xDBFF and s[self.pos:self.pos + 2] == "\\u":
                    self.pos += 2
                    lo = self.hex4()
                    if 0xDC00 <= lo <= 0xDFFF:
                        out.append(chr(0x10000 + (cp - 0xD800) * 1024 + (lo - 0xDC00)))
                    else:
                        self.odd = True
                elif 0xD800 <= cp <= 0xDFFF:
                    self.odd = True
                else:
                    out.append(chr(cp))
            else:
                self.bad()
            start = self.pos

    def digits(self):
        st = self.pos
        s = self.s
        while self.pos < self.n and "0" <= s[self.pos] <= "9":
            self.pos += 1
        return self.pos - st

    def number(self):
        s = self.s
        start = self.pos
        neg = s[self.pos] == "-"
        if neg:
            self.pos += 1
        first = self.pos
        nd = self.digits()
        if nd == 0:
            self.bad()
        if nd > 1 and s[first] == "0":
            self.pos = first + 1
            self.bad()
        whole = True
        if self.pos < self.n and s[self.pos] == ".":
            whole = False
            self.pos += 1
            if self.digits() == 0:
                self.bad()
        if self.pos < self.n and s[self.pos] in "eE":
            whole = False
            self.pos += 1
            if self.pos < self.n and s[self.pos] in "+-":
                self.pos += 1
            if self.digits() == 0:
                self.bad()
        if whole:
            try:
                v = int(s[first:self.pos])
                if not neg and v <= (1 << 63) - 1:
                    return v
                if neg and v <= (1 << 63):
                    return -v
            except OverflowError:
                pass
        x = float(s[start:self.pos])
        if x == _AV_INF or x == -_AV_INF:
            self.odd = True
            return 0
        if abs(x) < 9007199254740992.0 and x % 1.0 == 0:
            try:
                return int(x)
            except (OverflowError, ValueError):
                pass
        return x

    def value(self, depth):
        if depth > 512:
            self.bad()
        if depth > 128:
            self.odd = True
        self.ws()
        if self.pos >= self.n:
            self.bad()
        s = self.s
        c = s[self.pos]
        if c == "\"":
            return self.string()
        if c == "[":
            self.pos += 1
            self.ws()
            xs = []
            if self.pos < self.n and s[self.pos] == "]":
                self.pos += 1
                return xs
            while True:
                xs.append(self.value(depth + 1))
                self.ws()
                c = s[self.pos] if self.pos < self.n else ""
                if c == ",":
                    self.pos += 1
                elif c == "]":
                    self.pos += 1
                    return xs
                else:
                    self.bad()
        if c == "{":
            self.pos += 1
            self.ws()
            o = _AvMap()
            if self.pos < self.n and s[self.pos] == "}":
                self.pos += 1
                return o
            while True:
                self.ws()
                if self.pos >= self.n or s[self.pos] != "\"":
                    self.bad()
                k = self.string()
                self.ws()
                if self.pos >= self.n or s[self.pos] != ":":
                    self.bad()
                self.pos += 1
                o[k] = self.value(depth + 1)
                self.ws()
                c = s[self.pos] if self.pos < self.n else ""
                if c == ",":
                    self.pos += 1
                elif c == "}":
                    self.pos += 1
                    return o
                else:
                    self.bad()
        for w, v in (("true", True), ("false", False), ("null", None)):
            if s.startswith(w, self.pos):
                self.pos += len(w)
                return v
        return self.number()

def _av_jparse(s):
    p = _AvJ(s)
    try:
        v = p.value(0)
        p.ws()
        if p.pos != p.n:
            p.bad()
    except _AvJsonBad:
        line = 1
        col = 1
        for ch in s[:p.pos]:
            if ch == "\n":
                line += 1
                col = 1
            else:
                col += 1
        _av_panic("invalid JSON (line " + str(line) + ", column " + str(col) + ")")
    if p.odd:
        _av_panic("invalid JSON")
    return v

#@ _av_jdecode _av_jparse
# `json.parse` into a type.
def _av_jdecode(s, d, tab):
    v = _av_jparse(s)
    return _av_jto(v, d, "$", tab)

def _av_jkind(v):
    if v is None:
        return "null"
    t = type(v)
    if t is bool:
        return "boolean"
    if t is int or t is float:
        return "number"
    if t is str:
        return "string"
    if t is list:
        return "array"
    return "object"

def _av_jbad(what, path, v):
    _av_panic("JSON does not match: expected " + what + " at " + path + ", found " + _av_jkind(v))

def _av_jto(v, d, path, tab):
    if d == "a":
        return v
    if d == "i":
        if type(v) is int:
            return v
        if type(v) is float:
            _av_panic("JSON does not match: expected integer at " + path + ", found a number with a fraction")
        _av_jbad("integer", path, v)
    if d == "f":
        if type(v) is int or type(v) is float:
            return float(v)
        _av_jbad("number", path, v)
    if d == "b":
        if type(v) is bool:
            return v
        _av_jbad("boolean", path, v)
    if d == "s":
        if type(v) is str:
            return v
        _av_jbad("string", path, v)
    k = d[0]
    if k == "n":
        return None if v is None else _av_jto(v, d[1], path, tab)
    if k == "l":
        if type(v) is not list:
            _av_jbad("array", path, v)
        return [_av_jto(v[i], d[1], path + "[" + str(i) + "]", tab) for i in range(len(v))]
    if k == "m":
        if type(v) is not _AvMap:
            _av_jbad("object", path, v)
        o = _AvMap()
        for key in v:
            o[key] = _av_jto(v[key], d[1], path + "." + key, tab)
        return o
    e = tab[d[1]]
    if k == "e":
        if type(v) is not str and type(v) is not _AvMap:
            _av_panic("JSON does not match: expected a `" + e[2] + "` at " + path + ", found " + _av_jkind(v))
        o = None
        name = v
        if type(v) is _AvMap:
            name = v.get("type")
            if type(name) is not str:
                _av_panic("JSON does not match: expected a `" + e[2] + "` at " + path + ": an object needs a \"type\" with the name of a case")
            o = v
        tag = -1
        for i in range(len(e[3])):
            if e[3][i][0] == name:
                tag = i
                break
        if tag < 0:
            _av_panic("JSON does not match: `" + e[2] + "` has no case \"" + name + "\" (at " + path + ")")
        vals = []
        for f, fd in e[3][tag][1]:
            if o is not None and f in o:
                vals.append(_av_jto(o[f], fd, path + "." + f, tab))
            elif fd != "a" and fd[0] == "n":
                vals.append(None)
            else:
                _av_panic("JSON does not match: missing field " + path + "." + f)
        return e[0](tag, vals)
    if type(v) is not _AvMap:
        _av_jbad("object", path, v)
    kw = {}
    for f, pf, fd, dflt in e[3]:
        if f in v:
            kw[pf] = _av_jto(v[f], fd, path + "." + f, tab)
        elif fd != "a" and fd[0] == "n":
            kw[pf] = None
        elif dflt is not None:
            kw[pf] = dflt()
        else:
            _av_panic("JSON does not match: missing field " + path + "." + f)
    return e[0](**kw)

#@ _av_fs0 _av_os _av_path
# Files and folders through `os` only (CircuitPython has `os.stat`, `listdir`, `mkdir`, `remove`,
# `rmdir`, `rename`; not `os.path`). A stat's [0] is the mode, [6] the size, [8] the time.
def _av_ferr(what, p, e):
    n = getattr(e, "errno", None)
    if n is None and len(getattr(e, "args", ())) > 0 and type(e.args[0]) is int:
        n = e.args[0]
    if n == 2 or isinstance(e, FileNotFoundError):
        why = "no such file or folder"
    elif n == 13 or n == 1:
        why = "permission denied"
    elif n == 17:
        why = "it already exists"
    else:
        why = getattr(e, "strerror", None) or str(e)
    _av_panic(what + " `" + p + "`: " + why)

def _av_fstat(p):
    try:
        return _av_os.stat(p)
    except Exception:
        return None

def _av_fisdir(p):
    s = _av_fstat(p)
    return s is not None and (s[0] & 0o170000) == 0o040000

def _av_fisfile(p):
    s = _av_fstat(p)
    return s is not None and (s[0] & 0o170000) == 0o100000

def _av_fexists(p):
    return _av_fstat(p) is not None

def _av_fread(p, what="cannot read"):
    _av_nonul(p)
    if _av_fisdir(p):
        _av_panic(what + " `" + p + "`: it is a folder")
    try:
        f = open(p, "rb")
        try:
            return f.read()
        finally:
            f.close()
    except OSError as e:
        _av_ferr(what, p, e)

def _av_freadfile(p):
    b = _av_fread(p)
    try:
        return b.decode("utf-8")
    except Exception:
        _av_panic("cannot read `" + p + "`: stream did not contain valid UTF-8")

def _av_freadbytes(p):
    return list(_av_fread(p))

def _av_freadpart(p, at, most):
    if at < 0:
        _av_panic("cannot read `" + p + "`: the position is negative")
    _av_nonul(p)
    if _av_fisdir(p):
        _av_panic("cannot read `" + p + "`: it is a folder")
    try:
        f = open(p, "rb")
        try:
            f.seek(at)
            return list(f.read() if most is None or most < 0 else f.read(most))
        finally:
            f.close()
    except OSError as e:
        _av_ferr("cannot read", p, e)

def _av_flines(t):
    xs = t.split("\n")
    if len(xs) > 0 and xs[-1] == "":
        xs.pop()
    return [x[:-1] if x.endswith("\r") else x for x in xs]

def _av_freadlines(p):
    return _av_flines(_av_freadfile(p))

def _av_fwrite(p, data, mode, what="cannot write", shown=None):
    _av_nonul(p)
    try:
        f = open(p, mode)
        try:
            f.write(data)
        finally:
            f.close()
    except OSError as e:
        _av_ferr(what, p if shown is None else shown, e)

def _av_fwritefile(p, t):
    _av_fwrite(p, t.encode("utf-8"), "wb")

def _av_fappend(p, t):
    _av_fwrite(p, t.encode("utf-8"), "ab")

def _av_fwritebytes(p, b):
    _av_fwrite(p, bytes([x & 255 for x in b]), "wb")

def _av_fsize(p):
    _av_nonul(p)
    if _av_fisdir(p):
        _av_panic("cannot read `" + p + "`: it is a folder")
    try:
        return _av_os.stat(p)[6]
    except OSError as e:
        _av_ferr("cannot read", p, e)

def _av_fmodified(p):
    _av_nonul(p)
    try:
        s = _av_os.stat(p)
    except OSError as e:
        _av_ferr("cannot read", p, e)
    ns = getattr(s, "st_mtime_ns", None)
    return ns // 1000000 if ns is not None else int(s[8]) * 1000

def _av_freaddir(p):
    _av_nonul(p)
    try:
        return sorted(_av_os.listdir(p))
    except OSError as e:
        if _av_fexists(p) and not _av_fisdir(p):
            _av_panic("cannot read folder `" + p + "`: it is not a folder")
        _av_ferr("cannot read folder", p, e)

def _av_fmkdir(p, exclusive=None):
    _av_nonul(p)
    if exclusive:
        up = p.rstrip("/\\")
        i = max(up.rfind("/"), up.rfind("\\"))
        if i > 0:
            _av_fmkdir(up[:i])
        try:
            _av_os.mkdir(p)
        except OSError as e:
            _av_ferr("cannot create folder", p, e)
        return
    if _av_fisdir(p):
        return
    q = p.rstrip("/\\")
    i = max(q.rfind("/"), q.rfind("\\"))
    if i > 0 and not (i == 2 and _av_pdrive(q)) and not _av_fisdir(q[:i]):
        _av_fmkdir(q[:i])
    try:
        _av_os.mkdir(q)
    except OSError as e:
        if not _av_fisdir(q):
            _av_ferr("cannot create folder", p, e)

def _av_fremove(p):
    _av_nonul(p)
    try:
        if _av_fisdir(p) and not _av_fislink(p):
            _av_os.rmdir(p)
        else:
            _av_os.remove(p)
    except OSError as e:
        _av_ferr("cannot remove", p, e)

def _av_fislink(p):
    f = getattr(_av_os, "lstat", None)
    if f is None:
        return False
    try:
        s = f(p)
        # A Windows junction is a link too; `os.path.isjunction` is only in newer Pythons
        return (s[0] & 0o170000) == 0o120000 or getattr(s, "st_reparse_tag", 0) == 0xA0000003
    except Exception:
        return False

def _av_fremoveall(p, force=None):
    _av_nonul(p)
    if p == "":
        _av_panic("refusing to remove ``: the path is empty")
    t = _av_pabs(p).lower()
    # A board has no environment, so no home folder and no folder for temporary files
    e = getattr(_av_os, "environ", {})
    win = sys.platform == "win32"
    held = [_av_pnorm(_av_cwd()).lower()]
    home = e.get("USERPROFILE" if win else "HOME")
    if home:
        held.append(_av_pabs(home).lower())
    tmp = ""
    if hasattr(_av_os, "environ"):
        tmp = (e.get("TMP") or e.get("TEMP") or home or "C:\\Windows\\Temp") if win else (e.get("TMPDIR") or "/tmp")
        tmp = _av_pabs(tmp).lower()
    if not force and (t.endswith("/") or (len(t) == 2 and _av_pdrive(t)) or t == tmp or any([h == t or h.startswith(t + "/") for h in held])):
        _av_panic("refusing to remove `" + p + "`: it is a root folder, the home folder, the folder for temporary files, the folder the program is running in, or a folder above one of these (`fs.removeAll(path, true)` removes it anyway)")
    if not _av_fexists(p) and not _av_fislink(p):
        _av_panic("cannot remove `" + p + "`: no such file or folder")
    _av_frm(p)

# Python's own `rmtree` goes through open folders, so a folder that somebody swaps for a link on the way is
# not followed, and knows a Windows junction.
def _av_frm(p0):
    # `link/` would name what the link points to
    p = p0.rstrip("/\\" if _av_os.sep == "\\" else "/") or p0
    try:
        if _av_fisdir(p) and not _av_fislink(p):
            try:
                import shutil
            except ImportError:
                shutil = None
            if shutil is not None:
                shutil.rmtree(p)
                return
            for n in _av_os.listdir(p):
                _av_frm(p.rstrip("/\\") + "/" + n)
            _av_os.rmdir(p)
        else:
            try:
                _av_os.remove(p)
            except OSError:
                _av_os.rmdir(p)
    except OSError as e:
        _av_ferr("cannot remove", p0, e)

def _av_frename(a, b):
    _av_nonul(a, b)
    try:
        f = getattr(_av_os, "replace", None) or _av_os.rename
        f(a, b)
    except OSError as e:
        _av_ferr("cannot rename", a, e)

def _av_fcopy(a, b):
    _av_nonul(a, b)
    data = _av_fread(a, "cannot copy")
    # The message names the file copied, as the interpreter's does
    _av_fwrite(b, data, "wb", "cannot copy", a)

def _av_fwalk(root):
    _av_nonul(root)
    if not _av_fisdir(root):
        _av_panic("cannot read folder `" + root + "`: " + ("it is not a folder" if _av_fexists(root) else "no such file or folder"))
    out = []
    _av_fvisit(root, out)
    return sorted(out, key=lambda s: s.encode("utf-8"))

def _av_fvisit(d, out):
    for n in _av_freaddir(d):
        p = n if d == "" or _av_psep(n[:1]) or n[1:2] == ":" else d.rstrip("/\\") + "/" + n
        if _av_fisdir(p) and not _av_fislink(p):
            _av_fvisit(p, out)
        else:
            out.append(p)

#@ _av_fsx _av_fs0
# (CPython only: the board's file system has no links, modes, times to set or temporary folder)
def _av_ftempdir():
    win = sys.platform == "win32"
    names = ["TMP", "TEMP", "USERPROFILE"] if win else ["TMPDIR"]
    d = None
    for n in names:
        v = _av_os.environ.get(n)
        if v:
            d = v
            break
    if d is None:
        d = "C:\\Windows\\Temp" if win else "/tmp"
    while len(d) > 1 and _av_psep(d[-1]) and not (len(d) == 3 and _av_pdrive(d)):
        d = d[:-1]
    return d

def _av_fmaketempdir(name=None):
    name = "av" if name is None else name
    if any(c in name for c in "/\\:\0"):
        _av_panic("cannot make a temporary folder named `" + name + "`: the name must not contain `/`, `\\` or `:`")
    p = _av_ftempdir() + "/" + name + "-" + _av_os.urandom(16).hex()
    try:
        _av_os.mkdir(p, 0o700)
    except OSError as e:
        _av_ferr("cannot create folder", p, e)
    return p

def _av_frealpath(p):
    _av_nonul(p)
    import os.path
    try:
        if p == "":
            raise FileNotFoundError(2, "no such file or folder")
        return os.path.realpath(p, strict=True)
    except OSError as e:
        _av_ferr("cannot resolve", p, e)

# O_EXCL: an error when anything is there, also a link.
def _av_fcreate(p, m=None):
    _av_nonul(p)
    m = 0o600 if m is None else m
    if not (0 <= m <= 0o777):
        _av_panic("cannot create `" + p + "`: " + str(m) + " is not a mode for a new file (0 to 0o777)")
    try:
        how = _av_os.O_WRONLY | _av_os.O_CREAT | _av_os.O_EXCL | getattr(_av_os, "O_NOFOLLOW", 0)
        _av_os.close(_av_os.open(p, how, 0o600 if sys.platform == "win32" else m))
    except OSError as e:
        _av_ferr("cannot create", p, e)

def _av_fsetmode(p, m):
    _av_nonul(p)
    if not (0 <= m <= 0o7777):
        _av_panic("cannot set the mode of `" + p + "`: " + str(m) + " is not a mode (0 to 0o7777)")
    try:
        if sys.platform == "win32":
            _av_os.stat(p)
            return
        _av_os.chmod(p, m)
    except OSError as e:
        _av_ferr("cannot set the mode of", p, e)

def _av_fsetmodified(p, ms):
    _av_nonul(p)
    try:
        s = _av_os.stat(p)
        _av_os.utime(p, ns=(s.st_atime_ns, ms * 1000000))
    except OSError as e:
        _av_ferr("cannot set the time of", p, e)

#@ _av_pwrite
def _av_pwrite(s):
    sys.stdout.write(s)

def _av_pflush():
    try:
        sys.stdout.flush()
    except Exception:
        pass

def _av_pwerr(s):
    _av_pflush()
    e = getattr(sys, "stderr", None)
    if e is None:
        sys.stdout.write(s)
    else:
        e.write(s)
        try:
            e.flush()
        except Exception:
            pass

#@ _av_preadline _av_pwrite
def _av_preadline():
    _av_pflush()
    try:
        line = sys.stdin.readline()
    except Exception:
        return None
    if line == "":
        return None
    if line.endswith("\n"):
        line = line[:-1]
    if line.endswith("\r"):
        line = line[:-1]
    return line

def _av_preadall():
    _av_pflush()
    return sys.stdin.read()

def _av_preadbytes(n, ms=None):
    _av_pflush()
    if ms is not None and ms >= 0:
        _av_panic("process.readBytes: a time limit on standard input is not available on the Python target")
    b = sys.stdin.buffer.read(n if n > 0 else 0)
    return list(b)

#@ _av_penv _av_os
def _av_penv(name):
    f = getattr(_av_os, "getenv", None)
    return f(name) if f is not None else None

def _av_psetenv(n, v):
    _av_nonul(n, v)
    if n == "" or "=" in n:
        _av_panic("cannot set the environment variable `" + n + "`: the name must not be empty or contain `=`")
    _av_os.environ[n] = v

def _av_prmenv(n):
    _av_nonul(n)
    if n == "" or "=" in n:
        _av_panic("cannot remove the environment variable `" + n + "`: the name must not be empty or contain `=`")
    _av_os.environ.pop(n, None)

def _av_penvlist():
    xs = [k + "=" + _av_os.environ[k] for k in _av_os.environ if k != "" and k[0] != "="]
    return sorted(xs, key=lambda s: s.encode("utf-8"))

#@ _av_pchdir _av_os _av_fs0
def _av_pchdir(p):
    _av_nonul(p)
    try:
        _av_os.chdir(p)
    except OSError as e:
        _av_ferr("cannot change to folder", p, e)

#@ _av_pplatform
def _av_pplatform():
    p = sys.platform
    if p == "win32":
        return "windows"
    if p == "darwin":
        return "macos"
    if p.startswith("linux"):
        return "linux"
    return p

def _av_parch():
    import platform
    m = platform.machine().lower()
    return {"amd64": "x86_64", "x64": "x86_64", "i386": "x86", "i686": "x86", "arm64": "aarch64"}.get(m, m)

#@ _av_prun _av_os _av_fs0 _av_pwrite
# Programs started by `run` / `exec` (CPython: `subprocess`).
_av_plastrun = ["", ""]

def _av_penvfor(cmd, env):
    e = dict(_av_os.environ)
    for kv in env or []:
        _av_nonul(kv)
        i = kv.find("=")
        if i <= 0:
            _av_panic("cannot run `" + cmd + "`: the variable `" + kv + "` is not written as `NAME=value`")
        e[kv[:i]] = kv[i + 1:]
    return e

# Which program a name means: the system is always given the program's full path,
# because left to look for a bare name itself it would look in the current folder too (Windows: first).
def _av_pwinat(path):
    full = _av_os.path.abspath(path)
    ends = [".com", ".exe", ".bat", ".cmd"]
    for e in ([""] + ends if "." in _av_os.path.basename(path) else ends + [""]):
        if _av_os.path.exists(full + e) and not _av_os.path.isdir(full + e):
            return full + e
    return None

# The program `cmd` names: as given when it has a folder in it, else from the folders of PATH that say where
# they start (not `.` or an empty one).
def _av_pprogram(cmd):
    win = sys.platform == "win32"
    if cmd == "":
        return None
    if "/" in cmd or (win and ("\\" in cmd or ":" in cmd)):
        return _av_pwinat(cmd) if win else cmd
    refused = None
    for d in _av_os.environ.get("PATH", "" if win else "/bin:/usr/bin").split(";" if win else ":"):
        if win:
            d = d.replace('"', "")
            if len(d) >= 3 and ((d[1] == ":" and d[2] in "\\/") or (d[0] in "\\/" and d[1] in "\\/")):
                at = _av_pwinat(d + "\\" + cmd)
                if at is not None:
                    return at
        elif d[:1] == "/":
            at = d + "/" + cmd
            if _av_os.path.exists(at) and not _av_os.path.isdir(at):
                if _av_os.access(at, _av_os.X_OK):
                    return at
                refused = refused or at
    # One that is there but may not be run: the system says why
    return refused

# The command line for cmd.exe that runs a batch file: each argument in quotes where cmd.exe could read something in
# it, `"` doubled, `%` after a piece of a variable that is empty (CVE-2024-24576).
def _av_pbatch(cmd, program, args):
    import re
    if re.search('["%^]', program):
        _av_panic("cannot run `" + cmd + "`: the path of a batch file cannot contain `%` or `^`")
    line = 'cmd.exe /e:ON /v:OFF /d /c ""' + program + '"'
    for a in args:
        if "\n" in a or "\r" in a:
            _av_panic("cannot run `" + cmd + "`: an argument for a batch file cannot contain a line break")
        q = '"' if a == "" or a[-1] == "\\" or re.search(r"[^0-9A-Za-z#$*+\-./:?@\\_\u00a0-\U0010ffff]", a) else ""
        t = re.sub(r'(\\*)"', r'\1\1""', a).replace("%", "%%cd:~,%")
        if q:
            t += "\\" * (len(t) - len(t.rstrip("\\")))
        line += " " + q + t + q
    return line + '"'

# `subprocess.run` of `cmd`.
def _av_pstart(cmd, args, **more):
    import subprocess
    args = list(args)
    _av_nonul(cmd, *args)
    try:
        program = _av_pprogram(cmd)
        if program is None:
            raise FileNotFoundError(2, "")
        what = [cmd] + args
        if sys.platform == "win32" and program[-4:].lower() in (".bat", ".cmd"):
            what = _av_pbatch(cmd, program, args)
            program = _av_os.environ.get("SystemRoot", "C:\\Windows") + "\\System32\\cmd.exe"
        return subprocess.run(what, executable=program, stdout=subprocess.PIPE, stderr=subprocess.PIPE, **more)
    except FileNotFoundError:
        _av_panic("cannot run `" + cmd + "`: program not found")
    except OSError as e:
        _av_panic("cannot run `" + cmd + "`: " + str(e))

def _av_prun(cmd, args):
    _av_pflush()
    r = _av_pstart(cmd, args)
    out = r.stdout.decode("utf-8", "replace")
    if r.returncode != 0:
        err = r.stderr.decode("utf-8", "replace").strip()
        _av_panic("`" + cmd + "` failed with exit code " + str(r.returncode) + (": " + err if err else ""))
    return out

def _av_pexec(cmd, args, inp=None, folder=None, env=None):
    _av_pflush()
    _av_nonul(cmd, folder, *list(args))
    e = _av_penvfor(cmd, env)
    if folder and not _av_fisdir(folder):
        _av_panic("cannot run `" + cmd + "`: the folder `" + folder + "` does not exist")
    r = _av_pstart(cmd, args, input=(inp or "").encode("utf-8"), cwd=folder or None, env=e)
    _av_plastrun[0] = r.stdout.decode("utf-8", "replace")
    _av_plastrun[1] = r.stderr.decode("utf-8", "replace")
    return r.returncode if r.returncode >= 0 else -1

#@ _av_refold
# Ignoring case: the case classes of Unicode's simple case folding, as the interpreter's engine
# has them (runtime/x86/regex.av `RE_FOLDS`: `D:o1,o2*R` = R classes, each D after the previous
# one, with its other members at the offsets o1, o2). Only copied when a pattern may start
# with `(?i)`.
_AV_RE_FOLDS = "65:32 1:32*9 1:32,8415 1:32*7 1:32,300 1:32*7 91:743,775 11:32 1:32*4 1:32,8294 1:32*17 2:32 1:32*6 1:7615 32:121 1:1 2:1*23 4:1 2:1*2 3:1 2:1*7 3:1 2:1*22 3:1 2:1*2 3:195 1:210 1:1 2:1 2:206 1:1 2:205 1:205 1:1 3:79 1:202 1:203 1:1 2:205 1:207 1:97 1:211 1:209 1:1 2:163 1:42561 1:211 1:213 1:130 1:214 1:1 2:1*2 2:218 1:1 2:218 3:1 2:218 1:1 2:217 1:217 1:1 2:1 2:219 1:1 4:1 3:56 5:1,2 3:1,2*2 3:1 2:1*7 3:1 2:1*8 3:1,2 3:1 4:1 2:1*19 4:1 2:1*8 8:10795 1:1 3:10792 1:10815*2 1:1 3:69 1:71 1:1 2:1*4 2:10783 1:10780 1:10782 10:42319 5:42315 3:42343 1:42280 1:42308 4:42308 1:10743 1:42305 5:10749 12:10727 5:42307 5:42282 22:42261 1:42258 167:84,116,7289 43:1 2:1 4:1 5:130 1:130*2 2:116 7:38 2:37 1:37*2 2:64 2:63 1:63 1:7235 1:32 1:32,62 1:32*2 1:32,96 1:32*2 1:32,57,92 2:32,86 1:32 2:32 1:32*2 1:32,54 1:32,80 2:31,32 1:32*2 1:32,47 1:32*2 1:32,7549 1:32*2 5:7219 31:8 9:1 2:1*11 4:7 5:1 3:1 6:80 1:80*15 1:32*2 1:32,6254 1:32 1:32,6253 1:32*9 1:32,6244 1:32*2 1:32,6242 1:32,6242,6243 1:32*7 1:32,6236 1:32*5 49:1 2:1,6181 2:1*15 10:1 2:1*26 2:15 1:1 2:1*6 3:1 2:1*47 3:48 1:48*37 2890:7264 1:7264*37 2:7264 6:7264 3:3008 1:3008*42 3:3008 1:3008*2 673:38864 1:38864*79 1:8*6 2195:35266,35267 1:1 240:35332 4:3814 17:35384 114:1 2:1*47 2:1,59 2:1*26 12:1 2:1*47 2:8 1:8*7 9:8 1:8*5 11:8 1:8*7 9:8 1:8*7 9:8 1:8*5 12:8 2:8*3 9:8 1:8*7 9:74 1:74 1:86*4 1:100*2 1:128*2 1:112*2 1:126*2 3:8 1:8*7 9:8 1:8*7 9:8 1:8*7 9:8 1:8 2:9 16:9 13:8 1:8 15:8 1:8 4:7 14:9 319:28 46:16 1:16*15 20:1 819:26 1:26*25 1841:48 1:48*47 49:1 7:1 2:1*2 7:1 3:1 11:1 2:1*49 9:1 2:1 5:1 31054:1 2:1*4 4:1 2:1*16 20:1 2:1*13 136:1 2:1*6 4:1 2:1*30 11:1 2:1 3:1 2:1*4 5:1*2 2:1 2:48 2:1*10 11:928 1:1 2:1*7 5:1 2:1 3:1 4:1 6:1 2:1*2 27:1 21264:1 1052:32 1:32*25 1222:40 1:40*39 137:40 1:40*35 157:39 1:39*10 2:39 1:39*14 2:39 1:39*6 2:39 1:39 1771:64 1:64*50 158:32 1:32*21 2875:32 1:32*31 21889:32 1:32*31 31393:34 1:34*33"

#@ _av_regex
# Regular expressions: the engine every target has, not Python's `re`.
def _av_recp(p, n, pos):
    c = p[pos]
    k = 1 if c < 0x80 else (2 if c < 0xE0 else (3 if c < 0xF0 else 4))
    if pos + k > n:
        k = 1
    if k == 1:
        return c, 1
    if k == 2:
        return ((c & 0x1F) << 6) | (p[pos + 1] & 0x3F), 2
    if k == 3:
        return ((c & 0x0F) << 12) | ((p[pos + 1] & 0x3F) << 6) | (p[pos + 2] & 0x3F), 3
    return ((c & 0x07) << 18) | ((p[pos + 1] & 0x3F) << 12) | ((p[pos + 2] & 0x3F) << 6) | (p[pos + 3] & 0x3F), 4

def _av_rewidth(b):
    return 1 if b < 0x80 else (2 if b < 0xE0 else (3 if b < 0xF0 else 4))

class _AvReN:
    # 0 char, 1 any, 2 class, 3 bol, 4 eol, 5 word boundary, 6 not one, 7 group, 8 alt, 9 cat, 10 rep.
    def __init__(self, t):
        self.t = t
        self.cp = 0
        self.neg = False
        self.group = -1
        self.min = 0
        self.max = 0
        self.lazy = False
        self.ranges = []
        self.a = None
        self.kids = []

class _AvReP:
    def __init__(self, p):
        self.p = p
        self.n = len(p)
        self.pos = 0
        self.ngroups = 0
        self.bad = False

    def at(self, i):
        return self.p[i] if i < self.n else -1

def _av_reshort(nd, e):
    r = nd.ranges
    if e == 0x64 or e == 0x44:
        r.extend([0x30, 0x39])
    elif e == 0x77 or e == 0x57:
        r.extend([0x30, 0x39, 0x41, 0x5A, 0x61, 0x7A, 0x5F, 0x5F])
    elif e == 0x73 or e == 0x53:
        r.extend([9, 13, 0x20, 0x20, 0x85, 0x85, 0xA0, 0xA0, 0x1680, 0x1680, 0x2000, 0x200A, 0x2028, 0x2029, 0x202F, 0x202F, 0x205F, 0x205F, 0x3000, 0x3000])
    else:
        return False
    return True

def _av_reescch(e):
    m = {0x6E: 10, 0x74: 9, 0x72: 13, 0x66: 12, 0x76: 11, 0x30: 0}
    if e in m:
        return m[e]
    if 0x61 <= e <= 0x7A or 0x41 <= e <= 0x5A or 0x31 <= e <= 0x39:
        return -1
    return e

def _av_reesc(rp, e):
    if e != 0x78 and e != 0x75:
        return _av_reescch(e)
    braces = e == 0x75 and rp.pos < rp.n and rp.p[rp.pos] == 0x7B
    want = 2 if e == 0x78 else 4
    v = 0
    k = 0
    if braces:
        rp.pos += 1
    while rp.pos < rp.n and (rp.p[rp.pos] != 0x7D if braces else k < want):
        c = rp.p[rp.pos]
        d = c - 0x30 if 0x30 <= c <= 0x39 else (c - 0x61 + 10 if 0x61 <= c <= 0x66 else (c - 0x41 + 10 if 0x41 <= c <= 0x46 else -1))
        if d < 0 or k >= 6:
            return -1
        v = v * 16 + d
        k += 1
        rp.pos += 1
    if braces:
        if rp.pos >= rp.n or k == 0:
            return -1
        rp.pos += 1
    elif k < want:
        return -1
    return -1 if v > 0x10FFFF else v

def _av_reatom(rp, depth):
    c, w = _av_recp(rp.p, rp.n, rp.pos)
    if c == 0x28:
        rp.pos += 1
        g = _AvReN(7)
        if rp.at(rp.pos) == 0x3F:
            if rp.at(rp.pos + 1) == 0x3A:
                rp.pos += 2
            elif rp.at(rp.pos + 1) == 0x3C or rp.at(rp.pos + 1) == 0x50:
                rp.pos += 2 if rp.at(rp.pos + 1) == 0x50 else 1
                if rp.at(rp.pos) != 0x3C or rp.at(rp.pos + 1) == 0x3D or rp.at(rp.pos + 1) == 0x21:
                    rp.bad = True
                    return g
                while rp.pos < rp.n and rp.p[rp.pos] != 0x3E:
                    rp.pos += 1
                if rp.pos >= rp.n:
                    rp.bad = True
                    return g
                rp.pos += 1
                rp.ngroups += 1
                g.group = rp.ngroups
            else:
                rp.bad = True
                return g
        else:
            rp.ngroups += 1
            g.group = rp.ngroups
        g.a = _av_realt(rp, depth + 1)
        if rp.at(rp.pos) != 0x29:
            rp.bad = True
            return g
        rp.pos += 1
        return g
    if c == 0x5B:
        cl = _AvReN(2)
        rp.pos += 1
        if rp.at(rp.pos) == 0x5E:
            cl.neg = True
            rp.pos += 1
        first = True
        while True:
            if rp.pos >= rp.n:
                rp.bad = True
                return cl
            lo, w = _av_recp(rp.p, rp.n, rp.pos)
            if lo == 0x5D and not first:
                rp.pos += 1
                break
            first = False
            rp.pos += w
            if lo == 0x5C:
                if rp.pos >= rp.n:
                    rp.bad = True
                    return cl
                e, w = _av_recp(rp.p, rp.n, rp.pos)
                rp.pos += w
                if e == 0x64 or e == 0x77 or e == 0x73:
                    _av_reshort(cl, e)
                    continue
                if e == 0x44 or e == 0x57 or e == 0x53:
                    rp.bad = True
                    return cl
                lo = _av_reesc(rp, e)
                if lo < 0:
                    rp.bad = True
                    return cl
            hi = lo
            if rp.pos + 1 < rp.n and rp.p[rp.pos] == 0x2D and rp.p[rp.pos + 1] != 0x5D:
                rp.pos += 1
                hi, w = _av_recp(rp.p, rp.n, rp.pos)
                rp.pos += w
                if hi == 0x5C:
                    if rp.pos >= rp.n:
                        rp.bad = True
                        return cl
                    e2, w = _av_recp(rp.p, rp.n, rp.pos)
                    rp.pos += w
                    hi = _av_reesc(rp, e2)
                    if hi < 0:
                        rp.bad = True
                        return cl
                if hi < lo:
                    rp.bad = True
                    return cl
            cl.ranges.extend([lo, hi])
        return cl
    rp.pos += w
    if c == 0x2E:
        return _AvReN(1)
    if c == 0x5E:
        return _AvReN(3)
    if c == 0x24:
        return _AvReN(4)
    if c == 0x5C:
        if rp.pos >= rp.n:
            rp.bad = True
            return _AvReN(0)
        e, w = _av_recp(rp.p, rp.n, rp.pos)
        rp.pos += w
        if e == 0x62:
            return _AvReN(5)
        if e == 0x42:
            return _AvReN(6)
        cl = _AvReN(2)
        if _av_reshort(cl, e):
            cl.neg = e == 0x44 or e == 0x57 or e == 0x53
            return cl
        ch = _AvReN(0)
        ch.cp = _av_reesc(rp, e)
        if ch.cp < 0:
            rp.bad = True
        return ch
    if c in (0x2A, 0x2B, 0x3F, 0x7B, 0x7D, 0x5D):
        rp.bad = True
    ch = _AvReN(0)
    ch.cp = c
    return ch

def _av_rerep(rp, depth):
    a = _av_reatom(rp, depth)
    stacked = 0
    while not rp.bad and rp.pos < rp.n:
        c = rp.p[rp.pos]
        if c == 0x2A:
            mn, mx = 0, -1
            rp.pos += 1
        elif c == 0x2B:
            mn, mx = 1, -1
            rp.pos += 1
        elif c == 0x3F:
            mn, mx = 0, 1
            rp.pos += 1
        elif c == 0x7B:
            q = rp.pos + 1
            have = False
            mn = 0
            while q < rp.n and 0x30 <= rp.p[q] <= 0x39:
                mn = mn * 10 + (rp.p[q] - 0x30)
                q += 1
                have = True
                if mn > 1000:
                    rp.bad = True
                    return a
            if not have:
                rp.bad = True
                return a
            mx = mn
            if q < rp.n and rp.p[q] == 0x2C:
                q += 1
                mx = -1
                if q < rp.n and 0x30 <= rp.p[q] <= 0x39:
                    mx = 0
                    while q < rp.n and 0x30 <= rp.p[q] <= 0x39:
                        mx = mx * 10 + (rp.p[q] - 0x30)
                        q += 1
                        if mx > 1000:
                            rp.bad = True
                            return a
                    if mx < mn:
                        rp.bad = True
                        return a
            if q >= rp.n or rp.p[q] != 0x7D:
                rp.bad = True
                return a
            rp.pos = q + 1
        else:
            break
        # Each operator of `a****` is one more level of the recursion below
        stacked += 1
        if stacked > 100:
            rp.bad = True
            return a
        r = _AvReN(10)
        r.a = a
        r.min = mn
        r.max = mx
        if rp.pos < rp.n and rp.p[rp.pos] == 0x3F:
            r.lazy = True
            rp.pos += 1
        a = r
    return a

def _av_recat(rp, depth):
    cat = _AvReN(9)
    while not rp.bad and rp.pos < rp.n and rp.p[rp.pos] != 0x7C and rp.p[rp.pos] != 0x29:
        cat.kids.append(_av_rerep(rp, depth))
    return cat

def _av_realt(rp, depth):
    if depth > 200:
        rp.bad = True
        return _AvReN(9)
    first = _av_recat(rp, depth)
    if rp.bad or rp.pos >= rp.n or rp.p[rp.pos] != 0x7C:
        return first
    alt = _AvReN(8)
    alt.kids.append(first)
    while not rp.bad and rp.pos < rp.n and rp.p[rp.pos] == 0x7C:
        rp.pos += 1
        alt.kids.append(_av_recat(rp, depth))
    return alt

# The fold table, read once: keys sorted, each with its class; the classes' members
_av_refolds = [None]

def _av_refoldinit():
    if _av_refolds[0] is not None:
        return _av_refolds[0]
    try:
        src = _AV_RE_FOLDS
    except NameError:
        src = ""
    pairs = []
    at = []
    cps = []
    first = 0
    for tok in src.split(" "):
        if tok == "":
            continue
        star = tok.find("*")
        body = tok if star < 0 else tok[:star]
        times = 1 if star < 0 else int(tok[star + 1:])
        colon = body.find(":")
        d = int(body[:colon])
        offs = [int(o) for o in body[colon + 1:].split(",")]
        for r in range(times):
            first += d
            o = len(at)
            at.append(len(cps))
            cps.append(first)
            pairs.append((first, o))
            for off in offs:
                cps.append(first + off)
                pairs.append((first + off, o))
    at.append(len(cps))
    pairs.sort()
    f = ([x[0] for x in pairs], [x[1] for x in pairs], at, cps)
    _av_refolds[0] = f
    return f

def _av_refoldfrom(f, c):
    keys = f[0]
    lo = 0
    hi = len(keys)
    while lo < hi:
        mid = (lo + hi) >> 1
        if keys[mid] < c:
            lo = mid + 1
        else:
            hi = mid
    return lo

# One character for all the cases of `c` (the lowest of them).
def _av_recanon(c):
    if c < 128:
        return c - 32 if 0x61 <= c <= 0x7A else c
    f = _av_refoldinit()
    k = _av_refoldfrom(f, c)
    return f[3][f[2][f[1][k]]] if k < len(f[0]) and f[0][k] == c else c

class _AvReProg:
    # 4 numbers per instruction: 1 char, 2 char ignoring case, 3 any, 4 class, 5 bol, 6 eol,
    # 7 word boundary, 8 not one, 9 save, 10 split, 12 jump, 13 repeat one character, 14 match
    def __init__(self):
        self.code = []
        self.cls = []
        self.reps = []
        self.ngroups = 0
        self.nmemo = 0
        self.icase = False
        self.dotall = False
        self.multiline = False
        self.big = False
        self.steps = 0

    def here(self):
        return len(self.code) // 4

    def emit(self, op, x, y, z):
        at = self.here()
        self.code.extend([op, x, y, z])
        if at > 1000000:
            self.big = True
        return at

    def patch(self, at, slot, v):
        self.code[at * 4 + slot] = v

    def fork(self, at, a, b, lazy):
        self.patch(at, 1, b if lazy else a)
        self.patch(at, 2, a if lazy else b)

    def memo(self, n):
        at = self.nmemo
        self.nmemo += n
        return at

def _av_reempty(nd):
    t = nd.t
    if t <= 2:
        return False
    if t == 7:
        return _av_reempty(nd.a)
    if t == 9:
        for k in nd.kids:
            if not _av_reempty(k):
                return False
        return True
    if t == 8:
        for k in nd.kids:
            if _av_reempty(k):
                return True
        return False
    if t == 10:
        return nd.min == 0 or _av_reempty(nd.a)
    return True

def _av_reclass(re, nd):
    items = []
    r = nd.ranges
    for i in range(0, len(r), 2):
        lo = r[i]
        hi = r[i + 1]
        items.append((lo, hi))
        if re.icase:
            f = _av_refoldinit()
            k = _av_refoldfrom(f, lo)
            while k < len(f[0]) and f[0][k] <= hi:
                o = f[1][k]
                for j in range(f[2][o], f[2][o + 1]):
                    items.append((f[3][j], f[3][j]))
                k += 1
    items.sort()
    off = len(re.cls)
    re.cls.extend([1 if nd.neg else 0, 0])
    count = 0
    for lo, hi in items:
        last = len(re.cls) - 1
        if count > 0 and lo <= re.cls[last] + 1:
            if hi > re.cls[last]:
                re.cls[last] = hi
        else:
            re.cls.extend([lo, hi])
            count += 1
    re.cls[off + 1] = count
    re.emit(4, off, 0, 0)

def _av_regen(re, nd):
    re.steps += 1
    if re.steps > 10000000:
        re.big = True
    if re.big:
        return
    t = nd.t
    if t == 0:
        if re.icase:
            re.emit(2, _av_recanon(nd.cp), 0, 0)
        else:
            re.emit(1, nd.cp, 0, 0)
    elif t == 1:
        re.emit(3, 0, 0, 0)
    elif t == 2:
        _av_reclass(re, nd)
    elif t == 3:
        re.emit(5, 0, 0, 0)
    elif t == 4:
        re.emit(6, 0, 0, 0)
    elif t == 5:
        re.emit(7, 0, 0, 0)
    elif t == 6:
        re.emit(8, 0, 0, 0)
    elif t == 7:
        if nd.group < 0:
            _av_regen(re, nd.a)
            return
        if nd.group > re.ngroups:
            re.ngroups = nd.group
        re.emit(9, nd.group * 2, 0, 0)
        _av_regen(re, nd.a)
        re.emit(9, nd.group * 2 + 1, 0, 0)
    elif t == 9:
        for k in nd.kids:
            _av_regen(re, k)
    elif t == 8:
        jumps = []
        last = len(nd.kids) - 1
        for i in range(last):
            split = re.emit(10, 0, 0, re.memo(1))
            _av_regen(re, nd.kids[i])
            jumps.append(re.emit(12, 0, 0, 0))
            re.fork(split, split + 1, re.here(), False)
        _av_regen(re, nd.kids[last])
        for j in jumps:
            re.patch(j, 1, re.here())
    else:
        _av_rerepgen(re, nd)

def _av_rerepgen(re, nd):
    body = nd.a
    mn = nd.min
    mx = nd.max
    lazy = nd.lazy
    if body.t <= 2:
        rid = len(re.reps) // 3
        re.reps.extend([mn, mx, 1 if lazy else 0])
        re.emit(13, rid, 0, re.memo(mx - mn if mx >= 0 else 1))
        _av_regen(re, body)
        return
    if mx < 0:
        if mn == 0 and not _av_reempty(body):
            s = re.emit(10, 0, 0, re.memo(1))
            _av_regen(re, body)
            re.emit(12, s, 0, 0)
            re.fork(s, s + 1, re.here(), lazy)
        elif mn == 0:
            q = re.emit(10, 0, 0, re.memo(1))
            b = re.here()
            _av_regen(re, body)
            s = re.emit(10, 0, 0, re.memo(1))
            re.fork(q, b, re.here(), lazy)
            re.fork(s, b, re.here(), lazy)
        else:
            i = 1
            while i < mn and not re.big:
                h = re.here()
                _av_regen(re, body)
                i += 1
                if re.here() == h:
                    break
            b = re.here()
            _av_regen(re, body)
            s = re.emit(10, 0, 0, re.memo(1))
            re.fork(s, b, re.here(), lazy)
        return
    i = 0
    while i < mn and not re.big:
        h = re.here()
        _av_regen(re, body)
        i += 1
        # A part that emits nothing, such as `(?:)`, once
        if re.here() == h:
            i = mn
    splits = []
    while i < mx and not re.big:
        splits.append(re.emit(10, 0, 0, re.memo(1)))
        _av_regen(re, body)
        i += 1
    end = re.here()
    for s in splits:
        re.fork(s, s + 1, end, lazy)

_av_recache = {}

def _av_recompile(pat):
    re = _av_recache.get(pat)
    if re is not None:
        return re
    p = pat.encode("utf-8")
    re = _AvReProg()
    rp = _AvReP(p)
    if len(p) >= 4 and p[0] == 0x28 and p[1] == 0x3F:
        q = 2
        while q < len(p) and p[q] in (0x69, 0x73, 0x6D):
            q += 1
        if q > 2 and q < len(p) and p[q] == 0x29:
            for k in range(2, q):
                if p[k] == 0x69:
                    re.icase = True
                elif p[k] == 0x73:
                    re.dotall = True
                else:
                    re.multiline = True
            rp.pos = q + 1
    root = _av_realt(rp, 0)
    if not rp.bad and rp.pos == rp.n:
        _av_regen(re, root)
        re.emit(14, 0, 0, 0)
    if rp.bad or rp.pos != rp.n or re.big:
        _av_panic("invalid regular expression `" + pat + "`")
    if len(_av_recache) >= 64:
        _av_recache.clear()
    _av_recache[pat] = re
    return re

# The machine for one text: `caps`, 2 per group (0: the whole match), -1 when not set.
class _AvReM:
    def __init__(self, re, s):
        self.re = re
        self.p = s.encode("utf-8")
        self.len = len(self.p)
        self.end = 0
        self.caps = [-1] * ((re.ngroups + 1) * 2)
        self.bt = []
        self.seenset = set()
        self.stride = re.nmemo + 1

    def seen(self, mid, pos):
        k = pos * self.stride + mid
        if k in self.seenset:
            return True
        self.seenset.add(k)
        return False

    def one(self, op, x, pos):
        if pos >= self.len:
            return 0
        c = self.p[pos]
        w = 1
        if c >= 0x80:
            c, w = _av_recp(self.p, self.len, pos)
        if op == 1:
            return w if c == x else 0
        if op == 2:
            return w if _av_recanon(c) == x else 0
        if op == 3:
            return 0 if c == 10 and not self.re.dotall else w
        cls = self.re.cls
        n = cls[x + 1]
        hit = False
        for i in range(n):
            at = x + 2 + i * 2
            if c < cls[at]:
                break
            if c <= cls[at + 1]:
                hit = True
                break
        return w if ((not hit) if cls[x] == 1 else hit) else 0

    def word(self, pos):
        if pos < 0 or pos >= self.len:
            return False
        c = self.p[pos]
        return (0x30 <= c <= 0x39) or (0x41 <= c <= 0x5A) or (0x61 <= c <= 0x7A) or c == 0x5F

    def starat(self, pc, count, q):
        code = self.re.code
        r = code[pc * 4 + 1] * 3
        mn = self.re.reps[r]
        mx = self.re.reps[r + 1]
        if mx < 0:
            return not self.seen(code[pc * 4 + 3], q)
        if count >= mx:
            return True
        return not self.seen(code[pc * 4 + 3] + count - mn, q)

    def run(self, start):
        code = self.re.code
        reps = self.re.reps
        caps = self.caps
        p = self.p
        bt = self.bt
        del bt[:]
        pc = 0
        pos = start
        while True:
            at = pc * 4
            op = code[at]
            ok = True
            if op <= 4:
                w = self.one(op, code[at + 1], pos)
                if w == 0:
                    ok = False
                else:
                    pos += w
                    pc += 1
            elif op == 9:
                s = code[at + 1]
                bt.extend([1, s, caps[s], 0])
                caps[s] = pos
                pc += 1
            elif op == 10:
                if self.seen(code[at + 3], pos):
                    ok = False
                else:
                    bt.extend([0, code[at + 2], pos, 0])
                    pc = code[at + 1]
            elif op == 12:
                pc = code[at + 1]
            elif op == 13:
                rid = code[at + 1]
                mn = reps[rid * 3]
                mx = reps[rid * 3 + 1]
                mop = code[at + 4]
                mx1 = code[at + 5]
                count = 0
                q = pos
                w = 1
                while count < mn and w > 0:
                    w = self.one(mop, mx1, q)
                    if w > 0:
                        q += w
                        count += 1
                if count < mn or not self.starat(pc, count, q):
                    ok = False
                elif reps[rid * 3 + 2] == 0:
                    low = q
                    while mx < 0 or count < mx:
                        w = self.one(mop, mx1, q)
                        if w == 0 or not self.starat(pc, count + 1, q + w):
                            break
                        q += w
                        count += 1
                    if q > low:
                        bt.extend([4, pc, low, q])
                    pos = q
                    pc += 2
                else:
                    if mx < 0 or count < mx:
                        bt.extend([5, pc, q, count])
                    pos = q
                    pc += 2
            elif op == 5:
                if pos == 0 or (self.re.multiline and p[pos - 1] == 10):
                    pc += 1
                else:
                    ok = False
            elif op == 6:
                if pos == self.len or (self.re.multiline and p[pos] == 10):
                    pc += 1
                else:
                    ok = False
            elif op == 7:
                if self.word(pos - 1) != self.word(pos):
                    pc += 1
                else:
                    ok = False
            elif op == 8:
                if self.word(pos - 1) == self.word(pos):
                    pc += 1
                else:
                    ok = False
            else:
                self.end = pos
                return True
            while not ok:
                if len(bt) == 0:
                    return False
                sp = len(bt) - 4
                t = bt[sp]
                a = bt[sp + 1]
                b = bt[sp + 2]
                c = bt[sp + 3]
                del bt[sp:]
                if t == 0:
                    pc = a
                    pos = b
                    ok = True
                elif t == 1:
                    caps[a] = b
                elif t == 4:
                    q = c - 1
                    while q > b and (p[q] & 0xC0) == 0x80:
                        q -= 1
                    if q > b:
                        bt.extend([4, a, b, q])
                    pc = a + 2
                    pos = q
                    ok = True
                elif t == 5:
                    w = self.one(code[a * 4 + 4], code[a * 4 + 5], b)
                    if w > 0 and self.starat(a, c + 1, b + w):
                        mx = reps[code[a * 4 + 1] * 3 + 1]
                        if mx < 0 or c + 1 < mx:
                            bt.extend([5, a, b + w, c + 1])
                        pc = a + 2
                        pos = b + w
                        ok = True

    # The leftmost match starting at or after `frm`: `caps` holds it and its groups.
    def search(self, frm):
        for i in range(len(self.caps)):
            self.caps[i] = -1
        self.seenset = set()
        re = self.re
        code = re.code
        p = self.p
        n = self.len
        anchored = code[0] == 5 and not re.multiline
        lead = 0
        while code[lead * 4] == 9:
            lead += 1
        lop = code[lead * 4]
        lx = code[lead * 4 + 1]
        if lop == 13 and re.reps[lx * 3] > 0:
            lop = code[lead * 4 + 4]
            lx = code[lead * 4 + 5]
        first = lx if lop == 1 and lx < 0x80 else -1
        leadone = lop <= 4
        start = frm
        while start <= n:
            if anchored and start > 0:
                return False
            if first >= 0:
                while start < n and p[start] != first:
                    start += 1
                if start >= n:
                    return False
            elif leadone:
                while start < n and self.one(lop, lx, start) == 0:
                    start += _av_rewidth(p[start])
                if start >= n:
                    return False
            if self.run(start):
                self.caps[0] = start
                self.caps[1] = self.end
                return True
            if start >= n:
                return False
            start += _av_rewidth(p[start])
        return False

    def part(self, a, b):
        return self.p[a:b].decode("utf-8")

    def groups(self):
        out = []
        for g in range(self.re.ngroups + 1):
            out.append(None if self.caps[g * 2] < 0 else self.part(self.caps[g * 2], self.caps[g * 2 + 1]))
        return out

# All matches, as the interpreter: an empty match right where the previous one ended is skipped.
def _av_rematches(pat, s):
    m = _AvReM(_av_recompile(pat), s)
    frm = 0
    last = -1
    out = []
    while frm <= m.len:
        if not m.search(frm):
            break
        a = m.caps[0]
        b = m.caps[1]
        if a == b:
            frm = b + _av_rewidth(m.p[b]) if b < m.len else m.len + 1
            if a == last:
                continue
        else:
            frm = b
        last = b
        out.append((a, b, m.groups()))
    return m, out

def _av_retest(pat, s):
    return _AvReM(_av_recompile(pat), s).search(0)

def _av_refind(pat, s):
    m = _AvReM(_av_recompile(pat), s)
    return m.part(m.caps[0], m.caps[1]) if m.search(0) else None

def _av_refindall(pat, s):
    m, ms = _av_rematches(pat, s)
    return [m.part(a, b) for a, b, g in ms]

def _av_regroups(pat, s):
    m = _AvReM(_av_recompile(pat), s)
    if not m.search(0):
        return None
    return [x if x is not None else "" for x in m.groups()]

# `$1`..`$99` are groups (empty if the group did not match), `$$` is a dollar sign.
def _av_reexpand(r, g):
    out = []
    i = 0
    n = len(r)
    while i < n:
        c = r[i]
        d = r[i + 1] if i + 1 < n else ""
        if c == "$" and d == "$":
            out.append("$")
            i += 2
            continue
        if c == "$" and "0" <= d <= "9" and d != "":
            k = ord(d) - 48
            i += 1
            if i + 1 < n and "0" <= r[i + 1] <= "9":
                k = k * 10 + ord(r[i + 1]) - 48
                i += 1
            out.append(g[k] if k < len(g) and g[k] is not None else "")
            i += 1
            continue
        out.append(c)
        i += 1
    return "".join(out)

def _av_rereplace(pat, s, r):
    m, ms = _av_rematches(pat, s)
    if len(ms) == 0:
        return s
    out = []
    last = 0
    for a, b, g in ms:
        out.append(m.part(last, a))
        out.append(_av_reexpand(r, g))
        last = b
    out.append(m.part(last, m.len))
    return "".join(out)

def _av_resplit(pat, s):
    m, ms = _av_rematches(pat, s)
    if len(ms) == 0:
        return [s]
    out = []
    last = 0
    for a, b, g in ms:
        out.append(m.part(last, a))
        last = b
    out.append(m.part(last, m.len))
    return out
