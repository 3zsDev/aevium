/* Written by tools/maths/generate.av from runtime/math/functions.av: change that one.
 * The functions of `Math`, the same bits as on every other target. Compiled without fused operations. */
#if defined(_MSC_VER) && !defined(__clang__)
#define AV_LM_TABLE extern const __declspec(selectany)
#else
#define AV_LM_TABLE static const
#endif
#if defined(_MSC_VER) && defined(_M_X64) && !defined(__clang__)
#include <emmintrin.h>
static __forceinline uint64_t av_lm_u(double x) { return (uint64_t)_mm_cvtsi128_si64(_mm_castpd_si128(_mm_set_sd(x))); }
static __forceinline double av_lm_bits(uint64_t u) { return _mm_cvtsd_f64(_mm_castsi128_pd(_mm_cvtsi64_si128((int64_t)u))); }
#else
static inline uint64_t av_lm_u(double x) { uint64_t u; memcpy(&u, &x, 8); return u; }
static inline double av_lm_bits(uint64_t u) { double x; memcpy(&x, &u, 8); return x; }
#endif
static inline int32_t av_lm_hi(double x) { return (int32_t)(av_lm_u(x) >> 32); }
static inline int32_t av_lm_lo(double x) { return (int32_t)av_lm_u(x); }
static inline double av_lm_make(int32_t hi, int32_t lo) { return av_lm_bits((uint64_t)(uint32_t)hi << 32 | (uint32_t)lo); }
static inline double av_lm_top(double x) { double c = 134217729.0 * x; return c - (c - x); }
static inline int32_t av_lm_int(double x) { return (int32_t)x; }
/* 2^(i/128), and the rest of it as a part of it */
AV_LM_TABLE uint64_t av_lm_exp_t[256] = {
  0x3ff0000000000000ull, 0x0000000000000000ull, 0x3ff0163da9fb3335ull, 0x3c9b3b4f1a88bf6eull, 0x3ff02c9a3e778061ull, 0xbc7160139cd8dc5cull,
  0x3ff04315e86e7f85ull, 0xbc905e7a108766d1ull, 0x3ff059b0d3158574ull, 0x3c8cd2523567f613ull, 0x3ff0706b29ddf6deull, 0xbc8bce8023f98efaull,
  0x3ff0874518759bc8ull, 0x3c60f74e61e6c861ull, 0x3ff09e3ecac6f383ull, 0x3c90a3e45b33d399ull, 0x3ff0b5586cf9890full, 0x3c979aa65d837b6dull,
  0x3ff0cc922b7247f7ull, 0x3c8eb51a92fdeffbull, 0x3ff0e3ec32d3d1a2ull, 0x3c3ebe3d702f9cd2ull, 0x3ff0fb66affed31bull, 0xbc6a033489906e0bull,
  0x3ff11301d0125b51ull, 0xbc9556522a2fbd0eull, 0x3ff12abdc06c31ccull, 0xbc5080ef8c4eea54ull, 0x3ff1429aaea92de0ull, 0xbc91c923b9d5f415ull,
  0x3ff15a98c8a58e51ull, 0x3c80d3e3e95c55afull, 0x3ff172b83c7d517bull, 0xbc801b15eaa59348ull, 0x3ff18af9388c8deaull, 0xbc8f1ff055de323dull,
  0x3ff1a35beb6fcb75ull, 0x3c8b898c3f1353bfull, 0x3ff1bbe084045cd4ull, 0xbc96d99c7611eb26ull, 0x3ff1d4873168b9aaull, 0x3c9aecf73e3a2f60ull,
  0x3ff1ed5022fcd91dull, 0xbc8fe782cb86389eull, 0x3ff2063b88628cd6ull, 0x3c8a6f4144a6c38dull, 0x3ff21f49917ddc96ull, 0x3c807a05b0e4047dull,
  0x3ff2387a6e756238ull, 0x3c968efde3a8a894ull, 0x3ff251ce4fb2a63full, 0x3c875e18f274487dull, 0x3ff26b4565e27cddull, 0x3c80472b981fe7f2ull,
  0x3ff284dfe1f56381ull, 0xbc96b87b3f71085eull, 0x3ff29e9df51fdee1ull, 0x3c82f7e16d09ab31ull, 0x3ff2b87fd0dad990ull, 0xbc3d219b1a6fbffbull,
  0x3ff2d285a6e4030bull, 0x3c8b3782720c0ab4ull, 0x3ff2ecafa93e2f56ull, 0x3c6e149289cecb8eull, 0x3ff306fe0a31b715ull, 0x3c834d754db0abb6ull,
  0x3ff32170fc4cd831ull, 0x3c864201e2ac744cull, 0x3ff33c08b26416ffull, 0x3c8fdd395dd3f84bull, 0x3ff356c55f929ff1ull, 0xbc86a3803b8e5b04ull,
  0x3ff371a7373aa9cbull, 0xbc924aedcc4b5069ull, 0x3ff38cae6d05d866ull, 0xbc9907f81b512d8eull, 0x3ff3a7db34e59ff7ull, 0xbc71d1e83e9436d2ull,
  0x3ff3c32dc313a8e5ull, 0xbc991919b3ce1b15ull, 0x3ff3dea64c123422ull, 0x3c859f48a72a4c6dull, 0x3ff3fa4504ac801cull, 0xbc9312607a28698aull,
  0x3ff4160a21f72e2aull, 0xbc58a78f4817895bull, 0x3ff431f5d950a897ull, 0xbc7c2c9b67499a1cull, 0x3ff44e086061892dull, 0x3c4363ed60c2ac12ull,
  0x3ff46a41ed1d0057ull, 0x3c9666093b0664efull, 0x3ff486a2b5c13cd0ull, 0x3c6ecce1daa10378ull, 0x3ff4a32af0d7d3deull, 0x3c93ff8e3f0f1230ull,
  0x3ff4bfdad5362a27ull, 0x3c7690cebb7aafb0ull, 0x3ff4dcb299fddd0dull, 0x3c931dbdeb54e077ull, 0x3ff4f9b2769d2ca7ull, 0xbc8f94340071a38eull,
  0x3ff516daa2cf6642ull, 0xbc87deccdc93a349ull, 0x3ff5342b569d4f82ull, 0xbc78dec6bd0f3860ull, 0x3ff551a4ca5d920full, 0xbc861246ec7b5cf6ull,
  0x3ff56f4736b527daull, 0x3c93350518fdd78eull, 0x3ff58d12d497c7fdull, 0x3c7b98b72f8a9b06ull, 0x3ff5ab07dd485429ull, 0x3c9063e1e21c5409ull,
  0x3ff5c9268a5946b7ull, 0x3c34c7855019c6eaull, 0x3ff5e76f15ad2148ull, 0x3c9432e62b64c036ull, 0x3ff605e1b976dc09ull, 0xbc8ce44a6199769full,
  0x3ff6247eb03a5585ull, 0xbc8c33c53bef4da8ull, 0x3ff6434634ccc320ull, 0xbc845378892be9aeull, 0x3ff6623882552225ull, 0xbc93cedd78565858ull,
  0x3ff68155d44ca973ull, 0x3c5710aa807e1964ull, 0x3ff6a09e667f3bcdull, 0xbc93b3efbf5e2229ull, 0x3ff6c012750bdabfull, 0xbc6a12ad8734b982ull,
  0x3ff6dfb23c651a2full, 0xbc6367efb86da9eeull, 0x3ff6ff7df9519484ull, 0xbc80dc3d54e08851ull, 0x3ff71f75e8ec5f74ull, 0xbc781f647e5a3eceull,
  0x3ff73f9a48a58174ull, 0xbc86ee4ac08b7db0ull, 0x3ff75feb564267c9ull, 0xbc8619321e55e68aull, 0x3ff780694fde5d3full, 0x3c909ccb5e09d4d3ull,
  0x3ff7a11473eb0187ull, 0xbc7b32dcb94da51dull, 0x3ff7c1ed0130c132ull, 0x3c94ecfd5467c06cull, 0x3ff7e2f336cf4e62ull, 0x3c65ebe1abd66c55ull,
  0x3ff80427543e1a12ull, 0xbc88a1c52fb3cf42ull, 0x3ff82589994cce13ull, 0xbc9369b6f13b3734ull, 0x3ff8471a4623c7adull, 0xbc805e843a19ff1eull,
  0x3ff868d99b4492edull, 0xbc94d450d872576eull, 0x3ff88ac7d98a6699ull, 0x3c90ad675b0e8a00ull, 0x3ff8ace5422aa0dbull, 0x3c8db72fc1f0eab5ull,
  0x3ff8cf3216b5448cull, 0xbc65b6609cc5e7ffull, 0x3ff8f1ae99157736ull, 0x3c7bf68359f35f44ull, 0x3ff9145b0b91ffc6ull, 0xbc93091fa71e3d83ull,
  0x3ff93737b0cdc5e5ull, 0xbc5da9b88b6c1e29ull, 0x3ff95a44cbc8520full, 0xbc6c23f97c90b959ull, 0x3ff97d829fde4e50ull, 0xbc92434322f4f9aaull,
  0x3ff9a0f170ca07baull, 0xbc85ca6cd7668e4bull, 0x3ff9c49182a3f090ull, 0x3c71affc2b91ce27ull, 0x3ff9e86319e32323ull, 0x3c6dd235e10a73bbull,
  0x3ffa0c667b5de565ull, 0xbc87c50422622263ull, 0x3ffa309bec4a2d33ull, 0x3c8b1c86e3e231d5ull, 0x3ffa5503b23e255dull, 0xbc91bbd1d3bcbb15ull,
  0x3ffa799e1330b358ull, 0x3c90cc319cee31d2ull, 0x3ffa9e6b5579fdbfull, 0x3c8469846e735ab3ull, 0x3ffac36bbfd3f37aull, 0xbc82dfcd978e9db4ull,
  0x3ffae89f995ad3adull, 0x3c8c1a7792cb3386ull, 0x3ffb0e07298db666ull, 0xbc907b8f4ad1d9faull, 0x3ffb33a2b84f15fbull, 0xbc55c3d956dcaebaull,
  0x3ffb59728de5593aull, 0xbc90a40e3da6f640ull, 0x3ffb7f76f2fb5e47ull, 0xbc68d6f438ad9334ull, 0x3ffba5b030a1064aull, 0xbc91eee26b588a35ull,
  0x3ffbcc1e904bc1d2ull, 0x3c74ffd70a5fddcdull, 0x3ffbf2c25bd71e09ull, 0xbc91bdfbfa9298acull, 0x3ffc199bdd85529cull, 0x3c736eae30af0cb3ull,
  0x3ffc40ab5fffd07aull, 0x3c8ee3325c9ffd93ull, 0x3ffc67f12e57d14bull, 0x3c84e08fd10959acull, 0x3ffc8f6d9406e7b5ull, 0x3c63cdaf384e1a67ull,
  0x3ffcb720dcef9069ull, 0x3c676b2c6c921967ull, 0x3ffcdf0b555dc3faull, 0xbc808a1883ccb5d2ull, 0x3ffd072d4a07897cull, 0xbc8fad5d3ffffa6eull,
  0x3ffd2f87080d89f2ull, 0xbc900dae3875a949ull, 0x3ffd5818dcfba487ull, 0x3c74a385a63d07a8ull, 0x3ffd80e316c98398ull, 0xbc82919e2040220eull,
  0x3ffda9e603db3285ull, 0x3c8e5a50d5c192acull, 0x3ffdd321f301b460ull, 0x3c843a59ac016b4bull, 0x3ffdfc97337b9b5full, 0xbc82d52107b43e20ull,
  0x3ffe264614f5a129ull, 0xbc892ab93b470dc8ull, 0x3ffe502ee78b3ff6ull, 0x3c74b604603a88d3ull, 0x3ffe7a51fbc74c83ull, 0x3c83c5ec519d7271ull,
  0x3ffea4afa2a490daull, 0xbc8ff7128fd391f0ull, 0x3ffecf482d8e67f1ull, 0xbc8dae98e223747dull, 0x3ffefa1bee615a27ull, 0x3c8ec3bc41aa2008ull,
  0x3fff252b376bba97ull, 0x3c842b94c3a9eb32ull, 0x3fff50765b6e4540ull, 0x3c8a64a931d185eeull, 0x3fff7bfdad9cbe14ull, 0xbc8e37bae43be3edull,
  0x3fffa7c1819e90d8ull, 0x3c77893b4d91cd9dull, 0x3fffd3c22b8f71f1ull, 0x3c5305c14160cc89ull,
};
#define AV_LM_EXP_T(i) av_lm_bits(av_lm_exp_t[i])
/* c near 1/z for 128 ranges of z, and -ln c in two parts */
AV_LM_TABLE uint64_t av_lm_log_t[384] = {
  0x3ff6a00000000000ull, 0xbfd62c82f2b9c800ull, 0x3cfab42428375680ull, 0x3ff6800000000000ull, 0xbfd5d1bdbf580800ull, 0xbd1ca508d8e0f720ull,
  0x3ff6600000000000ull, 0xbfd5767717455800ull, 0xbd2362a4d5b6506dull, 0x3ff6400000000000ull, 0xbfd51aad872df800ull, 0xbce684e49eb067d5ull,
  0x3ff6200000000000ull, 0xbfd4be5f95777800ull, 0xbd041b6993293ee0ull, 0x3ff6000000000000ull, 0xbfd4618bc21c6000ull, 0x3d13d82f484c84ccull,
  0x3ff5e00000000000ull, 0xbfd404308686a800ull, 0x3cdc42f3ed820b3aull, 0x3ff5c00000000000ull, 0xbfd3a64c55694800ull, 0x3d20b1c686519460ull,
  0x3ff5a00000000000ull, 0xbfd347dd9a988000ull, 0x3d25594dd4c58092ull, 0x3ff5800000000000ull, 0xbfd2e8e2bae12000ull, 0x3d267b1e99b72bd8ull,
  0x3ff5600000000000ull, 0xbfd2895a13de8800ull, 0x3d15ca14b6cfb03full, 0x3ff5600000000000ull, 0xbfd2895a13de8800ull, 0x3d15ca14b6cfb03full,
  0x3ff5400000000000ull, 0xbfd22941fbcf7800ull, 0xbd165a242853da76ull, 0x3ff5200000000000ull, 0xbfd1c898c1699800ull, 0xbd1fafbc68e75404ull,
  0x3ff5000000000000ull, 0xbfd1675cababa800ull, 0x3d1f1fc63382a8f0ull, 0x3ff4e00000000000ull, 0xbfd1058bf9ae4800ull, 0xbd26a8c4fd055a66ull,
  0x3ff4c00000000000ull, 0xbfd0a324e2739000ull, 0xbd0c6bee7ef4030eull, 0x3ff4a00000000000ull, 0xbfd0402594b4d000ull, 0xbcf036b89ef42d7full,
  0x3ff4a00000000000ull, 0xbfd0402594b4d000ull, 0xbcf036b89ef42d7full, 0x3ff4800000000000ull, 0xbfcfb9186d5e4000ull, 0x3d0d572aab993c87ull,
  0x3ff4600000000000ull, 0xbfcef0adcbdc6000ull, 0x3d2b26b79c86af24ull, 0x3ff4400000000000ull, 0xbfce27076e2af000ull, 0xbd172f4f543fff10ull,
  0x3ff4200000000000ull, 0xbfcd5c216b4fc000ull, 0x3d21ba91bbca681bull, 0x3ff4000000000000ull, 0xbfcc8ff7c79aa000ull, 0x3d27794f689f8434ull,
  0x3ff4000000000000ull, 0xbfcc8ff7c79aa000ull, 0x3d27794f689f8434ull, 0x3ff3e00000000000ull, 0xbfcbc286742d9000ull, 0x3d194eb0318bb78full,
  0x3ff3c00000000000ull, 0xbfcaf3c94e80c000ull, 0x3cba4e633fcd9066ull, 0x3ff3a00000000000ull, 0xbfca23bc1fe2b000ull, 0xbd258c64dc46c1eaull,
  0x3ff3a00000000000ull, 0xbfca23bc1fe2b000ull, 0xbd258c64dc46c1eaull, 0x3ff3800000000000ull, 0xbfc9525a9cf45000ull, 0xbd2ad1d904c1d4e3ull,
  0x3ff3600000000000ull, 0xbfc87fa06520d000ull, 0x3d2bbdbf7fdbfa09ull, 0x3ff3400000000000ull, 0xbfc7ab890210e000ull, 0x3d2bdb9072534a58ull,
  0x3ff3400000000000ull, 0xbfc7ab890210e000ull, 0x3d2bdb9072534a58ull, 0x3ff3200000000000ull, 0xbfc6d60fe719d000ull, 0xbd10e46aa3b2e266ull,
  0x3ff3000000000000ull, 0xbfc5ff3070a79000ull, 0xbd1e9e439f105039ull, 0x3ff3000000000000ull, 0xbfc5ff3070a79000ull, 0xbd1e9e439f105039ull,
  0x3ff2e00000000000ull, 0xbfc526e5e3a1b000ull, 0xbd20de8b90075b8full, 0x3ff2c00000000000ull, 0xbfc44d2b6ccb8000ull, 0x3d170cc16135783cull,
  0x3ff2c00000000000ull, 0xbfc44d2b6ccb8000ull, 0x3d170cc16135783cull, 0x3ff2a00000000000ull, 0xbfc371fc201e9000ull, 0x3cf178864d27543aull,
  0x3ff2800000000000ull, 0xbfc29552f81ff000ull, 0xbd248d301771c408ull, 0x3ff2600000000000ull, 0xbfc1b72ad52f6000ull, 0xbd2e80a41811a396ull,
  0x3ff2600000000000ull, 0xbfc1b72ad52f6000ull, 0xbd2e80a41811a396ull, 0x3ff2400000000000ull, 0xbfc0d77e7cd09000ull, 0x3d0a699688e85bf4ull,
  0x3ff2400000000000ull, 0xbfc0d77e7cd09000ull, 0x3d0a699688e85bf4ull, 0x3ff2200000000000ull, 0xbfbfec9131dbe000ull, 0xbd2575545ca333f2ull,
  0x3ff2000000000000ull, 0xbfbe27076e2b0000ull, 0x3d2a342c2af0003cull, 0x3ff2000000000000ull, 0xbfbe27076e2b0000ull, 0x3d2a342c2af0003cull,
  0x3ff1e00000000000ull, 0xbfbc5e548f5bc000ull, 0xbd1d0c57585fbe06ull, 0x3ff1c00000000000ull, 0xbfba926d3a4ae000ull, 0x3d253935e85baac8ull,
  0x3ff1c00000000000ull, 0xbfba926d3a4ae000ull, 0x3d253935e85baac8ull, 0x3ff1a00000000000ull, 0xbfb8c345d631a000ull, 0x3d137c294d2f5668ull,
  0x3ff1a00000000000ull, 0xbfb8c345d631a000ull, 0x3d137c294d2f5668ull, 0x3ff1800000000000ull, 0xbfb6f0d28ae56000ull, 0xbd269737c93373daull,
  0x3ff1600000000000ull, 0xbfb51b073f062000ull, 0x3d1f025b61c65e57ull, 0x3ff1600000000000ull, 0xbfb51b073f062000ull, 0x3d1f025b61c65e57ull,
  0x3ff1400000000000ull, 0xbfb341d7961be000ull, 0x3d2c5edaccf913dfull, 0x3ff1400000000000ull, 0xbfb341d7961be000ull, 0x3d2c5edaccf913dfull,
  0x3ff1200000000000ull, 0xbfb16536eea38000ull, 0x3d147c5e768fa309ull, 0x3ff1000000000000ull, 0xbfaf0a30c0118000ull, 0x3d2d599e83368e91ull,
  0x3ff1000000000000ull, 0xbfaf0a30c0118000ull, 0x3d2d599e83368e91ull, 0x3ff0e00000000000ull, 0xbfab42dd71198000ull, 0x3d1c827ae5d6704cull,
  0x3ff0e00000000000ull, 0xbfab42dd71198000ull, 0x3d1c827ae5d6704cull, 0x3ff0c00000000000ull, 0xbfa77458f632c000ull, 0xbd2cfc4634f2a1eeull,
  0x3ff0c00000000000ull, 0xbfa77458f632c000ull, 0xbd2cfc4634f2a1eeull, 0x3ff0a00000000000ull, 0xbfa39e87b9fec000ull, 0x3cf502b7f526feaaull,
  0x3ff0a00000000000ull, 0xbfa39e87b9fec000ull, 0x3cf502b7f526feaaull, 0x3ff0800000000000ull, 0xbf9f829b0e780000ull, 0xbd2980267c7e09e4ull,
  0x3ff0800000000000ull, 0xbf9f829b0e780000ull, 0xbd2980267c7e09e4ull, 0x3ff0600000000000ull, 0xbf97b91b07d58000ull, 0xbd288d5493faa639ull,
  0x3ff0400000000000ull, 0xbf8fc0a8b0fc0000ull, 0xbcdf1e7cf6d3a69cull, 0x3ff0400000000000ull, 0xbf8fc0a8b0fc0000ull, 0xbcdf1e7cf6d3a69cull,
  0x3ff0200000000000ull, 0xbf7fe02a6b100000ull, 0xbd19e23f0dda40e4ull, 0x3ff0200000000000ull, 0xbf7fe02a6b100000ull, 0xbd19e23f0dda40e4ull,
  0x3ff0000000000000ull, 0x0000000000000000ull, 0x0000000000000000ull, 0x3ff0000000000000ull, 0x0000000000000000ull, 0x0000000000000000ull,
  0x3fefc00000000000ull, 0x3f80101575890000ull, 0xbd10c76b999d2be8ull, 0x3fef800000000000ull, 0x3f90205658938000ull, 0xbd23dc5b06e2f7d2ull,
  0x3fef400000000000ull, 0x3f98492528c90000ull, 0xbd2aa0ba325a0c34ull, 0x3fef000000000000ull, 0x3fa0415d89e74000ull, 0x3d0111c05cf1d753ull,
  0x3feec00000000000ull, 0x3fa466aed42e0000ull, 0xbd2c167375bdfd28ull, 0x3fee800000000000ull, 0x3fa894aa149fc000ull, 0xbd197995d05a267dull,
  0x3fee400000000000ull, 0x3faccb73cdddc000ull, 0xbd1a68f247d82807ull, 0x3fee200000000000ull, 0x3faeea31c006c000ull, 0xbd0e113e4fc93b7bull,
  0x3fede00000000000ull, 0x3fb1973bd1466000ull, 0xbd25325d560d9e9bull, 0x3feda00000000000ull, 0x3fb3bdf5a7d1e000ull, 0x3d2cc85ea5db4ed7ull,
  0x3fed600000000000ull, 0x3fb5e95a4d97a000ull, 0xbd2c69063c5d1d1eull, 0x3fed400000000000ull, 0x3fb700d30aeac000ull, 0x3cec1e8da99ded32ull,
  0x3fed000000000000ull, 0x3fb9335e5d594000ull, 0x3d23115c3abd47daull, 0x3fecc00000000000ull, 0x3fbb6ac88dad6000ull, 0xbd1390802bf768e5ull,
  0x3feca00000000000ull, 0x3fbc885801bc4000ull, 0x3d2646d1c65aacd3ull, 0x3fec600000000000ull, 0x3fbec739830a2000ull, 0xbd2dc068afe645e0ull,
  0x3fec400000000000ull, 0x3fbfe89139dbe000ull, 0xbd2534d64fa10afdull, 0x3fec000000000000ull, 0x3fc1178e8227e000ull, 0x3d21ef78ce2d07f2ull,
  0x3febe00000000000ull, 0x3fc1aa2b7e23f000ull, 0x3d2ca78e44389934ull, 0x3feba00000000000ull, 0x3fc2d1610c868000ull, 0x3d039d6ccb81b4a1ull,
  0x3feb800000000000ull, 0x3fc365fcb0159000ull, 0x3cc62fa8234b7289ull, 0x3feb400000000000ull, 0x3fc4913d8333b000ull, 0x3d25837954fdb678ull,
  0x3feb200000000000ull, 0x3fc527e5e4a1b000ull, 0x3d2633e8e5697dc7ull, 0x3feae00000000000ull, 0x3fc6574ebe8c1000ull, 0x3d19cf8b2c3c2e78ull,
  0x3feac00000000000ull, 0x3fc6f0128b757000ull, 0xbd25118de59c21e1ull, 0x3feaa00000000000ull, 0x3fc7898d85445000ull, 0xbd1c661070914305ull,
  0x3fea600000000000ull, 0x3fc8beafeb390000ull, 0xbd073d54aae92cd1ull, 0x3fea400000000000ull, 0x3fc95a5adcf70000ull, 0x3d07f22858a0ff6full,
  0x3fea000000000000ull, 0x3fca93ed3c8ae000ull, 0xbd28724350562169ull, 0x3fe9e00000000000ull, 0x3fcb31d8575bd000ull, 0xbd0c358d4eace1aaull,
  0x3fe9c00000000000ull, 0x3fcbd087383be000ull, 0xbd2d4bc4595412b6ull, 0x3fe9a00000000000ull, 0x3fcc6ffbc6f01000ull, 0xbcf1ec72c5962bd2ull,
  0x3fe9600000000000ull, 0x3fcdb13db0d49000ull, 0xbd2aff2af715b035ull, 0x3fe9400000000000ull, 0x3fce530effe71000ull, 0x3cc212276041f430ull,
  0x3fe9200000000000ull, 0x3fcef5ade4dd0000ull, 0xbcca211565bb8e11ull, 0x3fe9000000000000ull, 0x3fcf991c6cb3b000ull, 0x3d1bcbecca0cdf30ull,
  0x3fe8c00000000000ull, 0x3fd07138604d5800ull, 0x3cf89cdb16ed4e91ull, 0x3fe8a00000000000ull, 0x3fd0c42d67616000ull, 0x3d27188b163ceae9ull,
  0x3fe8800000000000ull, 0x3fd1178e8227e800ull, 0xbd2c210e63a5f01cull, 0x3fe8600000000000ull, 0x3fd16b5ccbacf800ull, 0x3d2b9acdf7a51681ull,
  0x3fe8400000000000ull, 0x3fd1bf99635a6800ull, 0x3d2ca6ed5147bdb7ull, 0x3fe8200000000000ull, 0x3fd214456d0eb800ull, 0x3d0a87deba46baeaull,
  0x3fe7e00000000000ull, 0x3fd2bef07cdc9000ull, 0x3d2a9cfa4a5004f4ull, 0x3fe7c00000000000ull, 0x3fd314f1e1d36000ull, 0xbd28e27ad3213cb8ull,
  0x3fe7a00000000000ull, 0x3fd36b6776be1000ull, 0x3d116ecdb0f177c8ull, 0x3fe7800000000000ull, 0x3fd3c25277333000ull, 0x3d183b54b606bd5cull,
  0x3fe7600000000000ull, 0x3fd419b423d5e800ull, 0x3d08e436ec90e09dull, 0x3fe7400000000000ull, 0x3fd4718dc271c800ull, 0xbd2f27ce0967d675ull,
  0x3fe7200000000000ull, 0x3fd4c9e09e173000ull, 0xbd2e20891b0ad8a4ull, 0x3fe7000000000000ull, 0x3fd522ae0738a000ull, 0x3d2ebe708164c759ull,
  0x3fe6e00000000000ull, 0x3fd57bf753c8d000ull, 0x3d1fadedee5d40efull, 0x3fe6c00000000000ull, 0x3fd5d5bddf596000ull, 0xbd0a0b2a08a465dcull,
};
#define AV_LM_LOG_T(i) av_lm_bits(av_lm_log_t[i])
/* sin(i/32) and cos(i/32), each as 26 bits and the rest */
AV_LM_TABLE uint64_t av_lm_trig_t[104] = {
  0x0000000000000000ull, 0x0000000000000000ull, 0x3ff0000000000000ull, 0x0000000000000000ull, 0x3f9ffeaab0000000ull, 0xbdd11179173501bfull,
  0x3feffc0018000000ull, 0xbe3556c16a76a892ull, 0x3faffaaaf0000000ull, 0xbde12b1254b45b4dull, 0x3feff00158000000ull, 0xbe35b059659af8f1ull,
  0x3fb7f70100000000ull, 0x3e092a8720d7e169ull, 0x3fefdc06c0000000ull, 0xbe10328c96737ea5ull, 0x3fbfeaaef0000000ull, 0xbdf7911ca35f9658ull,
  0x3fefc01550000000ull, 0x3e33eade9b6d1e6aull, 0x3fc3eb3130000000ull, 0xbe1d14c9a5705333ull, 0x3fef9c3408000000ull, 0x3e33e621438b6d61ull,
  0x3fc7dc1030000000ull, 0xbde14352ba952bc7ull, 0x3fef706be0000000ull, 0xbe084c791698c80cull, 0x3fcbc6f850000000ull, 0xbe0239e6698f96a5ull,
  0x3fef3cc7c0000000ull, 0x3e3d9e8b6f6f2e29ull, 0x3fcfaaeed8000000ull, 0xbe1867544a2bb10aull, 0x3fef0154a0000000ull, 0xbe10422bd161f0b3ull,
  0x3fd1c37d68000000ull, 0xbe29ca3c4d73f120ull, 0x3feebe2150000000ull, 0xbe11220b0817cf89ull, 0x3fd3ad1298000000ull, 0xbe02c584ffefc2abull,
  0x3fee733ea0000000ull, 0x3de93d3fa6f5d32bull, 0x3fd591bca0000000ull, 0xbdf7429a341c5a2aull, 0x3fee20bf48000000ull, 0x3e2acd6c0f4cfa8aull,
  0x3fd7710258000000ull, 0xbe244def616ead73ull, 0x3fedc6b7e8000000ull, 0x3e3ccac89052cd92ull, 0x3fd94a6be8000000ull, 0x3e1f546c4a58c7b0ull,
  0x3fed653f08000000ull, 0xbe1837f80bb11b22ull, 0x3fdb1d8308000000ull, 0xbe266f4f4b5c4859ull, 0x3fecfc6cf8000000ull, 0x3e32956cfb16b6aaull,
  0x3fdce9d2e0000000ull, 0x3e2ea528f6d0375full, 0x3fec8c5bf8000000ull, 0x3e19c35086acf468ull, 0x3fdeaee878000000ull, 0xbe2da7d080bc4da2ull,
  0x3fec152808000000ull, 0xbe2a482b06248445ull, 0x3fe0362938000000ull, 0x3e2c69954b49cca2ull, 0x3feb96eef0000000ull, 0xbe14ef7e3eba5c34ull,
  0x3fe110d0c8000000ull, 0xbe3a4b1e244dcecdull, 0x3feb11d040000000ull, 0x3e262a4c623baac4ull, 0x3fe1e73430000000ull, 0x3e31b2ba6122a3faull,
  0x3fea85ed40000000ull, 0x3e3b9f0168cdf032ull, 0x3fe2b91de8000000ull, 0x3e344210ec0b91c5ull, 0x3fe9f368f0000000ull, 0xbe337683da3a4019ull,
  0x3fe3865978000000ull, 0xbe3d4ebea910fadbull, 0x3fe95a67e0000000ull, 0x3dd963f97a0812efull, 0x3fe44eb380000000ull, 0x3e2cf386ab04a4f8ull,
  0x3fe8bb1058000000ull, 0x3e32ee48030c7c08ull, 0x3fe511fa00000000ull, 0xbe34265722b81d0cull, 0x3fe8158a30000000ull, 0x3e2916d5ce21746full,
  0x3fe5cffc18000000ull, 0xbe24070f29a4d324ull, 0x3fe769fec8000000ull, 0xbe2aadee11827d5dull, 0x3fe6888a50000000ull, 0xbe2ecb4d15adf4deull,
  0x3fe6b898f8000000ull, 0x3e34f7dae915ac78ull,
};
#define AV_LM_TRIG_T(i) av_lm_bits(av_lm_trig_t[i])
/* arctan(i/16) in two parts */
AV_LM_TABLE uint64_t av_lm_atan_t[34] = {
  0x0000000000000000ull, 0x0000000000000000ull, 0x3faff55bb72cfdeaull, 0xbc3c934d86d23f1dull, 0x3fbfd5ba9aac2f6eull, 0xbc4cd37686760c17ull,
  0x3fc7b97b4bce5b02ull, 0x3c5347b0b4f881caull, 0x3fcf5b75f92c80ddull, 0x3c68ab6e3cf7afbdull, 0x3fd362773707ebccull, 0xbc6963a544b672d8ull,
  0x3fd6f61941e4def1ull, 0xbc7c63aae6f6e918ull, 0x3fda64eec3cc23fdull, 0xbc724dec1b50b7ffull, 0x3fddac670561bb4full, 0x3c7a2b7f222f65e2ull,
  0x3fe0657e94db30d0ull, 0xbc7d5b495f6349e6ull, 0x3fe1e00babdefeb4ull, 0xbc5928df287a668full, 0x3fe345f01cce37bbull, 0x3c81021137c71102ull,
  0x3fe4978fa3269ee1ull, 0x3c72419a87f2a458ull, 0x3fe5d58987169b18ull, 0x3c60028e4bc5e7caull, 0x3fe700a7c5784634ull, 0xbc78c34d25aadef6ull,
  0x3fe819d0b7158a4dull, 0xbc7bf76229d3b917ull, 0x3fe921fb54442d18ull, 0x3c81a62633145c07ull,
};
#define AV_LM_ATAN_T(i) av_lm_bits(av_lm_atan_t[i])
/* 2/pi, 24 bits at a time */
AV_LM_TABLE uint64_t av_lm_pi_t[51] = {
  0x41645f3060000000ull, 0x415b939100000000ull, 0x413529fc00000000ull, 0x4143abe880000000ull, 0x416ea69ba0000000ull, 0x41681b6c40000000ull,
  0x4162b32780000000ull, 0x4150e41040000000ull, 0x416fca2c60000000ull, 0x41657bd760000000ull, 0x4168ac36e0000000ull, 0x4142371d00000000ull,
  0x4150937480000000ull, 0x416c00c920000000ull, 0x4147750480000000ull, 0x416a324380000000ull, 0x416fc3bd60000000ull, 0x413cb12900000000ull,
  0x4164e7dd00000000ull, 0x416046bea0000000ull, 0x41475da200000000ull, 0x41609d3380000000ull, 0x415c09ad00000000ull, 0x4157df9040000000ull,
  0x414cc8eb00000000ull, 0x414cc1a980000000ull, 0x414cfa4e00000000ull, 0x41608bf160000000ull, 0x4167bf2500000000ull, 0x414d8ffc00000000ull,
  0x4162fffbc0000000ull, 0x4116603c00000000ull, 0x416de5e220000000ull, 0x41616b4140000000ull, 0x415b47db40000000ull, 0x414b3f6780000000ull,
  0x4143e58480000000ull, 0x4166e9e8c0000000ull, 0x414fb34f00000000ull, 0x4157fa8b40000000ull, 0x415d49ee80000000ull, 0x4168fd7ca0000000ull,
  0x416e2f67a0000000ull, 0x411ce7dc00000000ull, 0x41614a5240000000ull, 0x416d4d7f60000000ull, 0x4157ec47c0000000ull, 0x4161aba100000000ull,
  0x415580cc00000000ull, 0x4151bf1ec0000000ull, 0x415aeafc00000000ull,
};
#define AV_LM_PI_T(i) av_lm_bits(av_lm_pi_t[i])
static double av_lm_two(int32_t n);
static double av_lm_sign_of(int minus);
static double av_lm_expt(double x, double tail, int minus);
static double av_lm_lnmul(double x, int32_t more, double tail, double m, double ml, int power, int minus);
static double av_lm_exp(double x);
static double av_lm_logs(double x, double m, double ml);
static double av_lm_log(double x);
static double av_lm_log2(double x);
static double av_lm_log10(double x);
static double av_lm_whole_pow(double a, int32_t n0, int under);
static double av_lm_pow(double x, double y);
static double av_lm_quotient(double ah, double al, double bh, double bl);
static double av_lm_hyper(double x, int32_t way);
static double av_lm_sinh(double x);
static double av_lm_cosh(double x);
static double av_lm_tanh(double x);
static double av_lm_arc_small(double x, double z);
static double av_lm_root_rest(double s, double sl, double root);
static double av_lm_arc_grown(double x, double one);
static double av_lm_asinh(double x);
static double av_lm_acosh(double x);
static double av_lm_atanh(double x);
static double av_lm_turned(double s, double sl, double n, double sign);
static double av_lm_angle(double y0, double x0, double n0, double sign0);
static double av_lm_atan(double x);
static double av_lm_atan2(double y, double x);
static double av_lm_arc(double a, int cosine, int minus);
static double av_lm_asin(double x);
static double av_lm_acos(double x);
static double av_lm_pio2_piece(double x0, double x1, double x2, int32_t at);
static double av_lm_trig_near(double x, double xl, int32_t way, int32_t n);
static double av_lm_trig_far(double x, int32_t way);
static double av_lm_trig(double x, int32_t way);
static double av_lm_sin(double x);
static double av_lm_cos(double x);
static double av_lm_tan(double x);
static double av_lm_cbrt(double x);
static double av_lm_hypot(double x, double y);
/* 2^n for n from -1022 to 1023. */
static double av_lm_two(int32_t n) {
  return av_lm_make((n + 1023) << 20, 0);
}
static double av_lm_sign_of(int minus) {
  if (minus) {
    return -1.0;
  }
  return 1.0;
}
/* e^(x + tail), negated with `minus`. `tail` is small next to `x`. */
static double av_lm_expt(double x, double tail, int minus) {
  double sign = av_lm_sign_of(minus);
  if ((av_lm_hi(x) & 0x7FFFFFFF) < 0x3C900000) {
    return sign * (1.0 + x);
  }
  if (x > 710.0) {
    return sign * av_lm_make(0x7FF00000, 0);
  }
  if (x < -746.0) {
    return sign * 0.0;
  }
  /* x + tail = k ln2/128 + r */
  double shifted = (x + tail) * 184.6649652337873 + 6755399441055744.0;
  int32_t k = av_lm_lo(shifted);
  double kd = shifted - 6755399441055744.0;
  double r = ((x + kd * -0.005415212348111709) + kd * -1.2864023111638346e-14) + tail;
  int32_t i = k & 127;
  int32_t e = (k - i) >> 7;
  double s = AV_LM_EXP_T(2 * i);
  double r2 = r * r;
  double t = ((AV_LM_EXP_T(2 * i + 1) + r) + r2 * (0.49999999999996786 + r * 0.16666666666665886)) + (r2 * r2) * (0.0416666808410674 + r * 0.008333335853059549);
  if (e > 1000) {
    /* 2^e itself may be too large where the result is not */
    double big = s * av_lm_two(e - 1);
    return (sign * (big + big * t)) * 2.0;
  }
  if (e > -960) {
    double scale = s * av_lm_two(e);
    return sign * (scale + scale * t);
  }
  /* Worked out 2^1022 times as large; below the normal numbers the sum is rounded once, at its last place */
  double low = s * av_lm_two(e + 1022);
  double y = low + low * t;
  if (y < 1.0) {
    double rest = (low - y) + low * t;
    double h = 1.0 + y;
    y = (h + (((1.0 - h) + y) + rest)) - 1.0;
  }
  return (sign * y) * 2.2250738585072014e-308;
}
/* ln(x * 2^more) + tail, times m + ml; with `power` e to that power, negated with `minus`. x is positive and normal. */
static double av_lm_lnmul(double x, int32_t more, double tail, double m, double ml, int power, int minus) {
  int32_t hx = av_lm_hi(x);
  int32_t lx = av_lm_lo(x);
  int32_t above = hx - 0x3FE69555;
  int32_t i = (above >> 13) & 127;
  int32_t k = above >> 20;
  double kd = (double)(k + more);
  /* z = x / 2^k, and c near 1/z with few digits: r = z c - 1 is exact in two parts */
  int32_t hz = hx - (k << 20);
  double z = av_lm_make(hz, lx);
  double zh = av_lm_make(hz + ((lx >> 31) & 1), 0);
  double c = AV_LM_LOG_T(3 * i);
  double rh = zh * c - 1.0;
  double rl = (z - zh) * c;
  double r = rh + rl;
  double t1 = kd * 0.6931471805598903 + AV_LM_LOG_T(3 * i + 1);
  double t2 = t1 + r;
  double a = -0.5 * r;
  double a2 = r * a;
  double a3 = r * a2;
  double ah = -0.5 * rh;
  double ah2 = rh * ah;
  double h = t2 + ah2;
  double p = a3 * ((-0.6666666666666679 + r * 0.5000000000000007) + a2 * ((0.7999999995323976 + r * -0.6666666663487739) + a2 * (-1.142909628459501 + r * 1.0000415263675542)));
  double l = ((((kd * 5.497923018708371e-14 + AV_LM_LOG_T(3 * i + 2)) + ((t1 - t2) + r)) + rl * (a + ah)) + ((t2 - h) + ah2)) + (p + tail);
  if (!power && m == 1.0) {
    return h + l;
  }
  double mh = av_lm_top(m);
  double ht = av_lm_top(h);
  double eh = mh * ht;
  double el = ((m - mh) * ht + m * ((h - ht) + l)) + ml * h;
  if (power) {
    return av_lm_expt(eh, el, minus);
  }
  return eh + el;
}
static double av_lm_exp(double x) {
  if (x != x) {
    return x;
  }
  return av_lm_expt(x, 0.0, 0);
}
/* The logarithm of x times m + ml. */
static double av_lm_logs(double x, double m, double ml) {
  if (x != x) {
    return x;
  }
  if (x <= 0.0) {
    if (x == 0.0) {
      return -av_lm_make(0x7FF00000, 0);
    }
    return av_lm_make(0x7FF80000, 0);
  }
  if (av_lm_hi(x) >= 0x7FF00000) {
    return x;
  }
  if (av_lm_hi(x) < 0x00100000) {
    return av_lm_lnmul(x * 18014398509481984.0, -54, 0.0, m, ml, 0, 0);
  }
  return av_lm_lnmul(x, 0, 0.0, m, ml, 0, 0);
}
static double av_lm_log(double x) {
  return av_lm_logs(x, 1.0, 0.0);
}
static double av_lm_log2(double x) {
  return av_lm_logs(x, 1.4426950408889634, 2.0355273740931033e-17);
}
static double av_lm_log10(double x) {
  return av_lm_logs(x, 0.4342944819032518, 1.098319650216765e-17);
}
/* a ** n for a > 0 and n >= 1 as often squared as it takes, with twice the digits (1 over it with `under`); NaN or 0 where
 * that leaves the range of the numbers. */
static double av_lm_whole_pow(double a, int32_t n0, int under) {
  int32_t n = n0;
  double b = a;
  double bl = 0.0;
  double r = 0.0;
  double rl = 0.0;
  while (n > 0) {
    double bt = av_lm_top(b);
    double bu = b - bt;
    if ((n & 1) != 0) {
      if (r == 0.0) {
        r = b;
        rl = bl;
      } else {
        double rt = av_lm_top(r);
        double ru = r - rt;
        double p = r * b;
        double e = ((((rt * bt - p) + rt * bu) + ru * bt) + ru * bu) + (r * bl + rl * b);
        r = p + e;
        rl = (p - r) + e;
      }
    }
    n = n >> 1;
    if (n > 0) {
      double s = b * b;
      double f = (((bt * bt - s) + (2.0 * bt) * bu) + bu * bu) + (2.0 * b) * bl;
      b = s + f;
      bl = (s - b) + f;
    }
  }
  if (!(r > 1e-280 && r < 1.7976931348623157e+308)) {
    return 0.0;
  }
  if (under && r > 1e+200) {
    /* So that the small parts of the quotient are numbers still */
    return av_lm_quotient(1.0, 0.0, r * av_lm_two(-200), rl * av_lm_two(-200)) * av_lm_two(-200);
  }
  if (under) {
    return av_lm_quotient(1.0, 0.0, r, rl);
  }
  return r;
}
/* x ** y, with the special cases of IEEE 754's pow. */
static double av_lm_pow(double x, double y) {
  if (y == 0.0 || x == 1.0) {
    return 1.0;
  }
  if (x != x || y != y) {
    return x + y;
  }
  if (y == 1.0) {
    return x;
  }
  if (y == 2.0) {
    return x * x;
  }
  double ax = fabs(x);
  double ay = fabs(y);
  /* From 2^53 on every number is even */
  int whole = ay >= 9007199254740992.0 || floor(ay) == ay;
  int odd = whole && ay < 9007199254740992.0 && floor(ay * 0.5) * 2.0 != ay;
  int minus = odd && av_lm_hi(x) < 0;
  if (ax == 0.0 || av_lm_hi(ax) >= 0x7FF00000) {
    if ((ax == 0.0) == (y < 0.0)) {
      return av_lm_sign_of(minus) * av_lm_make(0x7FF00000, 0);
    }
    return av_lm_sign_of(minus) * 0.0;
  }
  if (ax == 1.0 && whole) {
    return av_lm_sign_of(minus);
  }
  if (x < 0.0 && !whole) {
    return av_lm_make(0x7FF80000, 0);
  }
  if (whole && ay <= 1024.0) {
    double w = av_lm_whole_pow(ax, av_lm_int(ay), y < 0.0);
    if (w > 0.0) {
      return av_lm_sign_of(minus) * w;
    }
  }
  if (ay >= 18446744073709551616.0) {
    if ((ax > 1.0) == (y > 0.0)) {
      return av_lm_make(0x7FF00000, 0);
    }
    return 0.0;
  }
  if (ay < 2.7105054312137611e-20) {
    return 1.0;
  }
  if (av_lm_hi(ax) < 0x00100000) {
    return av_lm_lnmul(ax * 18014398509481984.0, -54, 0.0, y, 0.0, 1, minus);
  }
  return av_lm_lnmul(ax, 0, 0.0, y, 0.0, 1, minus);
}
/* (ah + al) / (bh + bl), rounded once. */
static double av_lm_quotient(double ah, double al, double bh, double bl) {
  double q = ah / bh;
  double qh = av_lm_top(q);
  double ql = q - qh;
  double th = av_lm_top(bh);
  double tl = bh - th;
  double rest = (((ah - qh * th) - qh * tl) - ql * th) - ql * tl;
  return q + (rest + (al - q * bl)) / (bh + bl);
}
/* sinh (way 0), cosh (1) and tanh (2). */
static double av_lm_hyper(double x, int32_t way) {
  double a = fabs(x);
  if (x != x) {
    return x;
  }
  if (a < 1e-9) {
    if (way == 1) {
      return 1.0;
    }
    return x;
  }
  double z = a * a;
  if (way == 0 && a < 0.35) {
    return x + (x * z) * (0.16666666666666666 + z * (0.008333333333333333 + z * (0.0001984126984126984 + z * (2.7557319223985893e-06 + z * (2.505210838544172e-08 + z * (1.6059043836821613e-10 + z * 7.647163731819816e-13))))));
  }
  if (way == 2 && a < 0.125) {
    return x + (x * z) * (-0.3333333333333333 + z * (0.13333333333333333 + z * (-0.05396825396825397 + z * (0.021869488536155203 + z * (-0.008863235529902197 + z * (0.003592128036572481 + z * (-0.0014558343870513183 + z * 0.000590027440945586)))))));
  }
  double sign = av_lm_sign_of(way != 1 && x < 0.0);
  if (way == 2 && a > 22.0) {
    return sign;
  }
  if (a > 711.0) {
    return sign * av_lm_make(0x7FF00000, 0);
  }
  /* e^a = s1 (1 + t1) and e^-a = s2 (1 + t2), halved */
  double shifted = a * 184.6649652337873 + 6755399441055744.0;
  int32_t k = av_lm_lo(shifted);
  double kd = shifted - 6755399441055744.0;
  double r = (a + kd * -0.005415212348111709) + kd * -1.2864023111638346e-14;
  int32_t i = k & 127;
  double r2 = r * r;
  double even = r2 * (0.49999999999996786 + r2 * 0.0416666808410674);
  double odd = (r * r2) * (0.16666666666665886 + r2 * 0.008333335853059549);
  double t1 = (AV_LM_EXP_T(2 * i + 1) + r) + (even + odd);
  if (a > 22.0) {
    double most = AV_LM_EXP_T(2 * i) * av_lm_two(((k - i) >> 7) - 2);
    return (sign * (most + most * t1)) * 2.0;
  }
  double s1 = AV_LM_EXP_T(2 * i) * av_lm_two(((k - i) >> 7) - 1);
  int32_t j = (0 - k) & 127;
  double s2 = AV_LM_EXP_T(2 * j) * av_lm_two(((0 - k - j) >> 7) - 1);
  double t2 = (AV_LM_EXP_T(2 * j + 1) - r) + (even - odd);
  double p1 = s1 * t1;
  double p2 = s2 * t2;
  double ch = s1 + s2;
  double cl = ((s1 - ch) + s2) + (p1 + p2);
  if (way == 1) {
    return ch + cl;
  }
  double sh = s1 - s2;
  double sl = ((s1 - sh) - s2) + (p1 - p2);
  if (way == 0) {
    return sign * (sh + sl);
  }
  return sign * av_lm_quotient(sh, sl, ch, cl);
}
static double av_lm_sinh(double x) {
  return av_lm_hyper(x, 0);
}
static double av_lm_cosh(double x) {
  return av_lm_hyper(x, 1);
}
static double av_lm_tanh(double x) {
  return av_lm_hyper(x, 2);
}
/* arcsin x for z = x^2 and arsinh x for z = -x^2, |x| up to 1/16. */
static double av_lm_arc_small(double x, double z) {
  if (fabs(z) < 1e-18) {
    return x;
  }
  return x + (x * z) * (0.16666666666666666 + z * (0.075 + z * (0.044642857142857144 + z * (0.030381944444444444 + z * (0.022372159090909092 + z * (0.017352764423076924 + z * 0.01396484375))))));
}
/* What to add to root = sqrt(s) for the root of s + sl. */
static double av_lm_root_rest(double s, double sl, double root) {
  double h = av_lm_top(root);
  double l = root - h;
  return ((((s - h * h) - (2.0 * h) * l) - l * l) + sl) / (2.0 * root);
}
/* ln(x + sqrt(x^2 + one)) for one = 1 and -1. */
static double av_lm_arc_grown(double x, double one) {
  if (x >= 268435456.0) {
    return av_lm_lnmul(x, 1, (one * 0.25 / x) / x, 1.0, 0.0, 0, 0);
  }
  double xh = av_lm_top(x);
  double xl = x - xh;
  double p = x * x;
  double pl = ((xh * xh - p) + (2.0 * xh) * xl) + xl * xl;
  double s = p + one;
  double sl = ((p - s) + one) + pl;
  if (p < 1.0) {
    sl = ((one - s) + p) + pl;
  }
  double root = sqrt(s);
  double rl = av_lm_root_rest(s, sl, root);
  double h = x + root;
  double l = ((x - h) + root) + rl;
  if (root > x) {
    l = ((root - h) + x) + rl;
  }
  return av_lm_lnmul(h, 0, l / h, 1.0, 0.0, 0, 0);
}
static double av_lm_asinh(double x) {
  double a = fabs(x);
  if (x != x || av_lm_hi(a) >= 0x7FF00000) {
    return x;
  }
  if (a < 0.0625) {
    return av_lm_arc_small(x, -(x * x));
  }
  return av_lm_sign_of(x < 0.0) * av_lm_arc_grown(a, 1.0);
}
static double av_lm_acosh(double x) {
  if (x != x) {
    return x;
  }
  if (x < 1.0) {
    return av_lm_make(0x7FF80000, 0);
  }
  if (x == 1.0) {
    return 0.0;
  }
  if (av_lm_hi(x) >= 0x7FF00000) {
    return x;
  }
  return av_lm_arc_grown(x, -1.0);
}
static double av_lm_atanh(double x) {
  double a = fabs(x);
  if (x != x || a < 1e-9) {
    return x;
  }
  if (a < 0.0625) {
    double z = a * a;
    return x + (x * z) * (0.3333333333333333 + z * (0.2 + z * (0.14285714285714285 + z * (0.1111111111111111 + z * (0.09090909090909091 + z * (0.07692307692307693 + z * (0.06666666666666667 + z * 0.058823529411764705)))))));
  }
  if (a >= 1.0) {
    if (a == 1.0) {
      return av_lm_sign_of(x < 0.0) * av_lm_make(0x7FF00000, 0);
    }
    return av_lm_make(0x7FF80000, 0);
  }
  /* ln((1 + a) / (1 - a)) / 2 */
  double u = 1.0 + a;
  double ul = (1.0 - u) + a;
  double d = 1.0 - a;
  double dl = (1.0 - d) - a;
  double q = u / d;
  double qh = av_lm_top(q);
  double ql = q - qh;
  double dh = av_lm_top(d);
  double dm = d - dh;
  double rest = ((((u - qh * dh) - qh * dm) - ql * dh) - ql * dm) + (ul - q * dl);
  return av_lm_sign_of(x < 0.0) * av_lm_lnmul(q, 0, rest / u, 0.5, 0.0, 0, 0);
}
/* n quarter turns and `sign` times the angle s + sl. */
static double av_lm_turned(double s, double sl, double n, double sign) {
  if (n == 0.0) {
    return s + sl;
  }
  double turn = n * 1.5707963267948966;
  double h = turn + sign * s;
  return h + (((turn - h) + sign * s) + (n * 6.123233995736766e-17 + sign * sl));
}
/* n quarter turns and `sign` times the angle of the point (x0, y0), both 0 or more. */
static double av_lm_angle(double y0, double x0, double n0, double sign0) {
  double y = y0;
  double x = x0;
  double n = n0;
  double sign = sign0;
  if (y > x) {
    y = x0;
    x = y0;
    n = n + sign;
    sign = -sign;
  }
  /* c = i/16 near y/x: arctan(y/x) = arctan c + arctan z, z = (y - c x) / (x + c y) */
  double q = y;
  if (x != 1.0) {
    q = y / x;
  }
  int32_t i = av_lm_int(q * 16.0 + 0.5);
  double c = (double)(i) * 0.0625;
  double xa = av_lm_top(x);
  double ya = av_lm_top(y);
  double u = (y - c * xa) - c * (x - xa);
  double cy = c * y;
  double d = x + cy;
  double dl = ((x - d) + cy) + ((c * ya - cy) + c * (y - ya));
  double one = 1.0 / d;
  double z = u * one;
  double zh = av_lm_top(z);
  double zl = z - zh;
  double dh = av_lm_top(d);
  double dm = d - dh;
  double rest = ((((u - zh * dh) - zh * dm) - zl * dh) - zl * dm) - z * dl;
  double z2 = z * z;
  double t = rest * one + (z * z2) * (-0.3333333333333333 + z2 * (0.2 + z2 * (-0.14285714285714285 + z2 * (0.1111111111111111 + z2 * (-0.09090909090909091 + z2 * 0.07692307692307693)))));
  double a = AV_LM_ATAN_T(2 * i);
  double s = a + z;
  return av_lm_turned(s, ((a - s) + z) + (AV_LM_ATAN_T(2 * i + 1) + t), n, sign);
}
static double av_lm_atan(double x) {
  double a = fabs(x);
  if (x != x || a < 1e-9) {
    return x;
  }
  if (a < 0.03125) {
    double z = x * x;
    return x + (x * z) * (-0.3333333333333333 + z * (0.2 + z * (-0.14285714285714285 + z * (0.1111111111111111 + z * (-0.09090909090909091 + z * 0.07692307692307693)))));
  }
  if (a > 1e17) {
    return av_lm_sign_of(x < 0.0) * 1.5707963267948966;
  }
  return av_lm_sign_of(x < 0.0) * av_lm_angle(a, 1.0, 0.0, 1.0);
}
/* The angle of the point (x, y), from -pi to pi. */
static double av_lm_atan2(double y, double x) {
  if (x != x || y != y) {
    return x + y;
  }
  double sign = av_lm_sign_of(av_lm_hi(y) < 0);
  int left = av_lm_hi(x) < 0;
  double ax = fabs(x);
  double ay = fabs(y);
  int far = av_lm_hi(ax) >= 0x7FF00000;
  if (av_lm_hi(ay) >= 0x7FF00000) {
    if (far && left) {
      return sign * 2.356194490192345;
    }
    if (far) {
      return sign * 0.7853981633974483;
    }
    return sign * 1.5707963267948966;
  }
  int32_t gap = (av_lm_hi(ay) >> 20) - (av_lm_hi(ax) >> 20);
  if (ay == 0.0 || far || gap < -64) {
    if (left) {
      return sign * 3.141592653589793;
    }
    if (ay == 0.0 || far) {
      return sign * 0.0;
    }
    return sign * (ay / ax);
  }
  if (ax == 0.0 || gap > 64) {
    return sign * 1.5707963267948966;
  }
  /* Away from the ends of the range, where the small parts would be lost */
  if (av_lm_hi(ay) >= 0x5F300000) {
    ax = ax * av_lm_two(-700);
    ay = ay * av_lm_two(-700);
  }
  if (av_lm_hi(ay) < 0x20000000) {
    ax = ax * av_lm_two(500);
    ay = ay * av_lm_two(500);
  }
  if (left) {
    return sign * av_lm_angle(ay, ax, 2.0, -1.0);
  }
  return sign * av_lm_angle(ay, ax, 0.0, 1.0);
}
/* arcsin and arccos of a from 0 to 1 (of -a with `minus`), by the smaller of a and sqrt(1 - a^2). */
static double av_lm_arc(double a, int cosine, int minus) {
  if (a > 1.0) {
    return av_lm_make(0x7FF80000, 0);
  }
  double ah = av_lm_top(a);
  double al = a - ah;
  double p = a * a;
  double pl = ((ah * ah - p) + (2.0 * ah) * al) + al * al;
  double s = 1.0 - p;
  double sl = ((1.0 - s) - p) - pl;
  double root = 0.0;
  double rl = 0.0;
  if (a < 1.0) {
    root = sqrt(s);
    rl = av_lm_root_rest(s, sl, root);
  }
  /* u = sin v and w = cos v, v up to pi/4 */
  int near = a > root;
  double u = a;
  double ul = 0.0;
  double w = root;
  double wl = rl;
  if (near) {
    u = root;
    ul = rl;
    w = a;
    wl = 0.0;
  }
  /* b = i/32 near v: sin(v - b) = sin v cos b - cos v sin b */
  double u2 = u * u;
  double g = (u + (u * u2) * (0.1667 + u2 * 0.105)) + 211106232532992.0;
  int32_t i = av_lm_lo(g);
  double b = g - 211106232532992.0;
  double sh = AV_LM_TRIG_T(4 * i);
  double sr = AV_LM_TRIG_T(4 * i + 1);
  double ch = AV_LM_TRIG_T(4 * i + 2);
  double cr = AV_LM_TRIG_T(4 * i + 3);
  double uh = av_lm_top(u);
  double wh = av_lm_top(w);
  double d = uh * ch - wh * sh;
  double e = ((u - uh) * ch - (w - wh) * sh) + ((u * cr - w * sr) + (ul * ch - wl * sh));
  double t = d + e;
  double t2 = t * t;
  double tl = ((d - t) + e) + (t * t2) * (0.16666666666666666 + t2 * (0.075 + t2 * (0.044642857142857144 + t2 * 0.030381944444444444)));
  double v = b + t;
  double vl = ((b - v) + t) + tl;
  if (cosine == near) {
    if (minus) {
      return av_lm_turned(v, vl, 2.0, -1.0);
    }
    return v + vl;
  }
  if (minus) {
    return av_lm_turned(v, vl, 1.0, 1.0);
  }
  return av_lm_turned(v, vl, 1.0, -1.0);
}
static double av_lm_asin(double x) {
  double a = fabs(x);
  if (x != x) {
    return x;
  }
  if (a < 0.0625) {
    return av_lm_arc_small(x, x * x);
  }
  return av_lm_sign_of(x < 0.0) * av_lm_arc(a, 0, 0);
}
static double av_lm_acos(double x) {
  if (x != x) {
    return x;
  }
  return av_lm_arc(fabs(x), 1, x < 0.0);
}
/* 24 bits of x times 24 bits of 2/pi, the pieces `at` places from the point, added up: below 2^50. */
static double av_lm_pio2_piece(double x0, double x1, double x2, int32_t at) {
  double q = x0 * AV_LM_PI_T(at);
  if (at >= 1) {
    q = q + x1 * AV_LM_PI_T(at - 1);
  }
  if (at >= 2) {
    q = q + x2 * AV_LM_PI_T(at - 2);
  }
  return q;
}
/* sin (way 0), cos (1) or tan (2) of n quarter turns and x + xl, |x| up to pi/4. */
static double av_lm_trig_near(double x, double xl, int32_t way, int32_t n) {
  double z = x * x;
  int32_t q = (way + n) & 3;
  if (z < 0.000244140625) {
    if (way == 2 && (n & 1) == 0) {
      return x + (xl + (x * z) * (0.3333333333333333 + z * (0.13333333333333333 + z * (0.05396825396825397 + z * 0.021869488536155203))));
    }
    if (way != 2) {
      double y = 0.0;
      if ((q & 1) == 0) {
        y = x + (xl * (1.0 - 0.5 * z) + (x * z) * (-0.16666666666666666 + z * (0.008333333333333333 + z * -0.0001984126984126984)));
      } else {
        double half = 0.5 * z;
        double w = 1.0 - half;
        y = w + (((1.0 - w) - half) + ((z * z) * (0.041666666666666664 + z * (-0.001388888888888889 + z * 2.48015873015873e-05)) - x * xl));
      }
      if (q >= 2) {
        return -y;
      }
      return y;
    }
  }
  int minus = av_lm_hi(x) < 0;
  double a = x;
  double b = xl;
  if (minus) {
    a = -x;
    b = -xl;
  }
  /* a = i/32 + t, by a number so large that its last place is 1/32; t = th + tl, th a multiple of 2^-33. The table */
  /* has sin and cos of i/32, each as 26 bits and the rest */
  double g = a + 211106232532992.0;
  int32_t i = av_lm_lo(g);
  double t = a - (g - 211106232532992.0);
  double th = (t + 786432.0) - 786432.0;
  double tl = t - th;
  double t2 = t * t;
  double st = (t * t2) * (-0.16666666666666666 + t2 * (0.008333333333333333 + t2 * -0.0001984126984126984));
  double ct = t2 * (-0.5 + t2 * (0.041666666666666664 + t2 * -0.001388888888888889));
  double sh = AV_LM_TRIG_T(4 * i);
  double sl = AV_LM_TRIG_T(4 * i + 1);
  double ch = AV_LM_TRIG_T(4 * i + 2);
  double cl = AV_LM_TRIG_T(4 * i + 3);
  double sin = sh + sl;
  double cos = ch + cl;
  double s = 0.0;
  double sr = 0.0;
  if (way == 2 || (q & 1) == 0) {
    double p = ch * th;
    s = sh + p;
    sr = ((sh - s) + p) + (sl + ((ch * tl + cl * t) + ((cos * st + sin * ct) + b * (cos - sin * t))));
    if (way != 2) {
      return av_lm_sign_of(minus != (q >= 2)) * (s + sr);
    }
  }
  double m = sh * th;
  double c = ch - m;
  double cr = ((ch - c) - m) + (cl - ((sh * tl + sl * t) + ((sin * st - cos * ct) + b * (sin + cos * t))));
  if (way != 2) {
    return av_lm_sign_of(q >= 2) * (c + cr);
  }
  if ((n & 1) == 0) {
    return av_lm_sign_of(minus) * av_lm_quotient(s, sr, c, cr);
  }
  /* (next to 0 all of the sine may be in the second part) */
  double s2 = s + sr;
  return av_lm_sign_of(!minus) * av_lm_quotient(c, cr, s2, (s - s2) + sr);
}
/* sin, cos or tan of x from 2^21 on, less the nearest multiple of pi/2 by M. Payne and R. Hanek's way: only the bits of
 * 2/pi that matter are used. */
static double av_lm_trig_far(double x, int32_t way) {
  double a = fabs(x);
  int32_t ha = av_lm_hi(a);
  /* a = (x0 + x1 / 2^24 + x2 / 2^48) 2^e */
  int32_t e = (ha >> 20) - 1046;
  double z0 = av_lm_make(ha - (e << 20), av_lm_lo(a));
  double x0 = floor(z0);
  double z1 = (z0 - x0) * 16777216.0;
  double x1 = floor(z1);
  double x2 = (z1 - x1) * 16777216.0;
  /* The pieces before `at` are whole multiples of 8 quarter turns */
  int32_t at = 0;
  while (e - 24 * (at + 1) >= 3) {
    at = at + 1;
  }
  double unit = av_lm_two(e - 24 * (at + 1));
  /* Eight pieces as digits of 24 bits */
  double small = 5.9604644775390625e-08;
  double q7 = av_lm_pio2_piece(x0, x1, x2, at + 7);
  double c7 = floor(q7 * small);
  double q6 = av_lm_pio2_piece(x0, x1, x2, at + 6) + c7;
  double c6 = floor(q6 * small);
  double q5 = av_lm_pio2_piece(x0, x1, x2, at + 5) + c6;
  double c5 = floor(q5 * small);
  double q4 = av_lm_pio2_piece(x0, x1, x2, at + 4) + c5;
  double c4 = floor(q4 * small);
  double q3 = av_lm_pio2_piece(x0, x1, x2, at + 3) + c4;
  double c3 = floor(q3 * small);
  double q2 = av_lm_pio2_piece(x0, x1, x2, at + 2) + c3;
  double c2 = floor(q2 * small);
  double q1 = av_lm_pio2_piece(x0, x1, x2, at + 1) + c2;
  double c1 = floor(q1 * small);
  double q0 = av_lm_pio2_piece(x0, x1, x2, at) + c1;
  double w = q0 * unit;
  double t = (w - 8.0 * floor(w * 0.125)) + ((q1 - c1 * 16777216.0) * unit) * small;
  double n = floor(t + 0.5);
  int32_t turns = av_lm_int(n) & 3;
  /* What is left, from -1/2 to 1/2 quarter turns: f1 + p2 + p3 + p4, each exact */
  double f1 = t - n;
  double s48 = (unit * small) * small;
  double p2 = ((q2 - c2 * 16777216.0) * 16777216.0 + (q3 - c3 * 16777216.0)) * (s48 * small);
  double s96 = (s48 * small) * small;
  double p3 = ((q4 - c4 * 16777216.0) * 16777216.0 + (q5 - c5 * 16777216.0)) * (s96 * small);
  double s144 = (s96 * small) * small;
  double p4 = ((q6 - c6 * 16777216.0) * 16777216.0 + (q7 - c7 * 16777216.0)) * (s144 * small);
  double g1 = p3 + p4;
  double g1l = (p3 - g1) + p4;
  double g2 = f1 + p2;
  double v2 = g2 - f1;
  double g2l = (f1 - (g2 - v2)) + (p2 - v2);
  double g3 = g2 + g1;
  double v3 = g3 - g2;
  double g3l = (g2 - (g3 - v3)) + (g1 - v3);
  double l0 = g3l + (g2l + g1l);
  double fh = g3 + l0;
  double fl = (g3 - fh) + l0;
  /* Times pi/2 */
  double fa = av_lm_top(fh);
  double fb = fh - fa;
  double p = fh * 1.5707963267948966;
  double pl = (((fa * 1.5707963109016418 - p) + fa * 1.5893254712295857e-08) + fb * 1.5707963109016418) + fb * 1.5893254712295857e-08;
  double l = pl + (fh * 6.123233995736766e-17 + fl * 1.5707963267948966);
  double y = p + l;
  double yl = (p - y) + l;
  if (x < 0.0) {
    return av_lm_trig_near(-y, -yl, way, (4 - turns) & 3);
  }
  return av_lm_trig_near(y, yl, way, turns);
}
static double av_lm_trig(double x, int32_t way) {
  int32_t size = av_lm_hi(x) & 0x7FFFFFFF;
  if (size >= 0x7FF00000) {
    return av_lm_make(0x7FF80000, 0);
  }
  if (size < 0x3E000000) {
    if (way == 1) {
      return 1.0;
    }
    return x;
  }
  if (size <= 0x3FE921FB) {
    return av_lm_trig_near(x, 0.0, way, 0);
  }
  if (size >= 0x41400000) {
    return av_lm_trig_far(x, way);
  }
  /* x less n pi/2, in pieces whose products with n are exact: a, then b + bl, then c + cl */
  double near = x * 0.6366197723675814 + 6755399441055744.0;
  double n = near - 6755399441055744.0;
  double a = x - n * 1.5707963267341256;
  double w = n * 6.077100506303966e-11;
  double b = a - w;
  double bv = a - b;
  double bl = (bv - w) + (a - (b + bv));
  double v = n * 2.0222662487111665e-21;
  double c = b - v;
  double cv = b - c;
  double cl = (cv - v) + (b - (c + cv));
  double l = (bl + cl) - n * 8.4784276603689e-32;
  if (fabs(c) < 1e-6) {
    /* So much went that l is not small next to what is left */
    double y = c + l;
    return av_lm_trig_near(y, (c - y) + l, way, av_lm_lo(near) & 3);
  }
  return av_lm_trig_near(c, l, way, av_lm_lo(near) & 3);
}
static double av_lm_sin(double x) {
  return av_lm_trig(x, 0);
}
static double av_lm_cos(double x) {
  return av_lm_trig(x, 1);
}
static double av_lm_tan(double x) {
  return av_lm_trig(x, 2);
}
static double av_lm_cbrt(double x) {
  if (x != x || x == 0.0 || av_lm_hi(fabs(x)) >= 0x7FF00000) {
    return x;
  }
  double a = fabs(x);
  double scale = av_lm_sign_of(x < 0.0);
  /* Away from the ends of the range, where parts of a would be lost */
  if (av_lm_hi(a) < 0x07B00000) {
    a = a * av_lm_two(300);
    scale = scale * av_lm_two(-100);
  }
  if (av_lm_hi(a) >= 0x7E000000) {
    a = a * av_lm_two(-300);
    scale = scale * av_lm_two(100);
  }
  /* A third of the exponent, then a polynomial: 20 bits (its numbers are those of FreeBSD's s_cbrt.c) */
  double g = av_lm_make(av_lm_int((double)(av_lm_hi(a)) * 0.3333333333333333) + 715094163, 0);
  double r = (g * g) * (g / a);
  double g2 = g * ((1.87595182427177 + r * (-1.8849797954337717 + r * 1.6214297201053545)) + ((r * r) * r) * (-0.758397934778766 + r * 0.14599619288661245));
  double t = av_lm_make(av_lm_hi(g2) + ((av_lm_lo(g2) >> 31) & 1), 0);
  /* Halley's step, with a / t^2 in two parts */
  double s = t * t;
  double q = a / s;
  double qh = av_lm_top(q);
  double ql = q - qh;
  double sh = av_lm_top(s);
  double sl = s - sh;
  double rest = (((a - qh * sh) - qh * sl) - ql * sh) - ql * sl;
  return scale * (t + t * (((q - t) + rest / s) / ((t + t) + q)));
}
static double av_lm_hypot(double x, double y) {
  double a = fabs(x);
  double b = fabs(y);
  if (av_lm_hi(a) >= 0x7FF00000 || av_lm_hi(b) >= 0x7FF00000) {
    if (a == av_lm_make(0x7FF00000, 0) || b == av_lm_make(0x7FF00000, 0)) {
      return av_lm_make(0x7FF00000, 0);
    }
    return a + b;
  }
  if (a < b) {
    double other = a;
    a = b;
    b = other;
  }
  if (b == 0.0 || (av_lm_hi(a) >> 20) - (av_lm_hi(b) >> 20) > 60) {
    return a + b;
  }
  double scale = 1.0;
  if (av_lm_hi(a) >= 0x5F300000) {
    a = a * av_lm_two(-600);
    b = b * av_lm_two(-600);
    scale = av_lm_two(600);
  }
  if (av_lm_hi(b) < 0x23D00000) {
    a = a * av_lm_two(600);
    b = b * av_lm_two(600);
    scale = av_lm_two(-600);
  }
  double ah = av_lm_top(a);
  double al = a - ah;
  double bh = av_lm_top(b);
  double bl = b - bh;
  double p = a * a;
  double pl = ((ah * ah - p) + (2.0 * ah) * al) + al * al;
  double q = b * b;
  double ql = ((bh * bh - q) + (2.0 * bh) * bl) + bl * bl;
  double s = p + q;
  double root = sqrt(s);
  return scale * (root + av_lm_root_rest(s, ((p - s) + q) + (pl + ql), root));
}
