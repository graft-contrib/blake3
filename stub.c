#include <stdint.h>
#include <string.h>
#include "stub_abi.h"

#if defined(__aarch64__) && (defined(__ARM_NEON) || defined(__ARM_NEON__))
#include <arm_neon.h>
#define MBT_BLAKE3_NEON 1
#endif

static const uint32_t MBT_B3_IV[8] = {
  0x6A09E667u, 0xBB67AE85u, 0x3C6EF372u, 0xA54FF53Au,
  0x510E527Fu, 0x9B05688Cu, 0x1F83D9ABu, 0x5BE0CD19u,
};

#define B3_CHUNK_START 1u
#define B3_CHUNK_END   2u

static inline uint32_t mbt_b3_rotr32(uint32_t x, int n) {
  return (x >> n) | (x << (32 - n));
}

static inline uint32_t mbt_b3_load32(const uint8_t *p) {
  uint32_t v;
  memcpy(&v, p, 4);
  return v;
}

static inline void mbt_b3_g(
    uint32_t *s, int a, int b, int c, int d, uint32_t mx, uint32_t my) {
  s[a] = s[a] + s[b] + mx;
  s[d] = mbt_b3_rotr32(s[d] ^ s[a], 16);
  s[c] = s[c] + s[d];
  s[b] = mbt_b3_rotr32(s[b] ^ s[c], 12);
  s[a] = s[a] + s[b] + my;
  s[d] = mbt_b3_rotr32(s[d] ^ s[a], 8);
  s[c] = s[c] + s[d];
  s[b] = mbt_b3_rotr32(s[b] ^ s[c], 7);
}

static inline void mbt_b3_round(uint32_t *s, const uint32_t *m) {
  mbt_b3_g(s, 0, 4, 8, 12, m[0], m[1]);
  mbt_b3_g(s, 1, 5, 9, 13, m[2], m[3]);
  mbt_b3_g(s, 2, 6, 10, 14, m[4], m[5]);
  mbt_b3_g(s, 3, 7, 11, 15, m[6], m[7]);
  mbt_b3_g(s, 0, 5, 10, 15, m[8], m[9]);
  mbt_b3_g(s, 1, 6, 11, 12, m[10], m[11]);
  mbt_b3_g(s, 2, 7, 8, 13, m[12], m[13]);
  mbt_b3_g(s, 3, 4, 9, 14, m[14], m[15]);
}

static inline void mbt_b3_permute(uint32_t *m) {
  uint32_t t[16] = {
    m[2], m[6], m[3], m[10], m[7], m[0], m[4], m[13],
    m[1], m[11], m[12], m[5], m[9], m[14], m[15], m[8],
  };
  memcpy(m, t, sizeof(t));
}

MOONBIT_FFI_EXPORT void mbt_blake3_compress(
    uint32_t *cv,
    uint32_t *block_words,
    uint64_t counter,
    int32_t block_len,
    uint32_t flags,
    uint32_t *out) {
  uint32_t s[16] = {
    cv[0], cv[1], cv[2], cv[3], cv[4], cv[5], cv[6], cv[7],
    MBT_B3_IV[0], MBT_B3_IV[1], MBT_B3_IV[2], MBT_B3_IV[3],
    (uint32_t)counter, (uint32_t)(counter >> 32), (uint32_t)block_len, flags,
  };
  uint32_t m[16];
  memcpy(m, block_words, sizeof(m));
  mbt_b3_round(s, m); mbt_b3_permute(m);
  mbt_b3_round(s, m); mbt_b3_permute(m);
  mbt_b3_round(s, m); mbt_b3_permute(m);
  mbt_b3_round(s, m); mbt_b3_permute(m);
  mbt_b3_round(s, m); mbt_b3_permute(m);
  mbt_b3_round(s, m); mbt_b3_permute(m);
  mbt_b3_round(s, m);
  for (int i = 0; i < 8; i++) {
    out[i] = s[i] ^ s[i + 8];
    out[i + 8] = s[i + 8] ^ cv[i];
  }
}

MOONBIT_FFI_EXPORT void mbt_blake3_compress_chunk(
    uint32_t *key,
    uint64_t counter,
    mbt_borrowed_bytes_t data,
    int32_t off,
    uint32_t flags,
    uint32_t *out_cv) {
  uint32_t cv[8];
  memcpy(cv, key, sizeof(cv));
  const uint8_t *p = data + off;
  uint32_t m[16];
  uint32_t out[16];
  for (int b = 0; b < 16; b++) {
    for (int i = 0; i < 16; i++) {
      m[i] = mbt_b3_load32(p + b * 64 + i * 4);
    }
    uint32_t bf = flags;
    if (b == 0) bf |= B3_CHUNK_START;
    if (b == 15) bf |= B3_CHUNK_END;
    mbt_blake3_compress(cv, m, counter, 64, bf, out);
    memcpy(cv, out, sizeof(cv));
  }
  memcpy(out_cv, cv, sizeof(cv));
}

#if defined(MBT_BLAKE3_NEON)
static inline uint32x4_t mbt_rotr16_neon(uint32x4_t x) {
  return vreinterpretq_u32_u16(vrev32q_u16(vreinterpretq_u16_u32(x)));
}

static inline uint32x4_t mbt_rotr12_neon(uint32x4_t x) {
  return vorrq_u32(vshrq_n_u32(x, 12), vshlq_n_u32(x, 20));
}

static inline uint32x4_t mbt_rotr8_neon(uint32x4_t x) {
  return vorrq_u32(vshrq_n_u32(x, 8), vshlq_n_u32(x, 24));
}

static inline uint32x4_t mbt_rotr7_neon(uint32x4_t x) {
  return vorrq_u32(vshrq_n_u32(x, 7), vshlq_n_u32(x, 25));
}

static inline void mbt_b3_g_neon(
    uint32x4_t *s, int a, int b, int c, int d, uint32x4_t mx, uint32x4_t my) {
  s[a] = vaddq_u32(vaddq_u32(s[a], s[b]), mx);
  s[d] = mbt_rotr16_neon(veorq_u32(s[d], s[a]));
  s[c] = vaddq_u32(s[c], s[d]);
  s[b] = mbt_rotr12_neon(veorq_u32(s[b], s[c]));
  s[a] = vaddq_u32(vaddq_u32(s[a], s[b]), my);
  s[d] = mbt_rotr8_neon(veorq_u32(s[d], s[a]));
  s[c] = vaddq_u32(s[c], s[d]);
  s[b] = mbt_rotr7_neon(veorq_u32(s[b], s[c]));
}

static inline void mbt_b3_round_neon(uint32x4_t *s, const uint32x4_t *m) {
  mbt_b3_g_neon(s, 0, 4, 8, 12, m[0], m[1]);
  mbt_b3_g_neon(s, 1, 5, 9, 13, m[2], m[3]);
  mbt_b3_g_neon(s, 2, 6, 10, 14, m[4], m[5]);
  mbt_b3_g_neon(s, 3, 7, 11, 15, m[6], m[7]);
  mbt_b3_g_neon(s, 0, 5, 10, 15, m[8], m[9]);
  mbt_b3_g_neon(s, 1, 6, 11, 12, m[10], m[11]);
  mbt_b3_g_neon(s, 2, 7, 8, 13, m[12], m[13]);
  mbt_b3_g_neon(s, 3, 4, 9, 14, m[14], m[15]);
}

static inline void mbt_b3_permute_neon(uint32x4_t *m) {
  uint32x4_t t[16] = {
    m[2], m[6], m[3], m[10], m[7], m[0], m[4], m[13],
    m[1], m[11], m[12], m[5], m[9], m[14], m[15], m[8],
  };
  memcpy(m, t, sizeof(t));
}

static inline void mbt_transpose4x4(uint32x4_t *r0, uint32x4_t *r1, uint32x4_t *r2, uint32x4_t *r3) {
  uint32x4x2_t t01 = vtrnq_u32(*r0, *r1);
  uint32x4x2_t t23 = vtrnq_u32(*r2, *r3);
  *r0 = vcombine_u32(vget_low_u32(t01.val[0]), vget_low_u32(t23.val[0]));
  *r1 = vcombine_u32(vget_low_u32(t01.val[1]), vget_low_u32(t23.val[1]));
  *r2 = vcombine_u32(vget_high_u32(t01.val[0]), vget_high_u32(t23.val[0]));
  *r3 = vcombine_u32(vget_high_u32(t01.val[1]), vget_high_u32(t23.val[1]));
}
#endif

MOONBIT_FFI_EXPORT void mbt_blake3_hash4(
    uint32_t *key,
    uint64_t start_counter,
    mbt_borrowed_bytes_t data,
    int32_t off,
    uint32_t flags,
    uint32_t *out_cvs) {
#if defined(MBT_BLAKE3_NEON)
  const uint8_t *c0 = data + off;
  const uint8_t *c1 = c0 + 1024;
  const uint8_t *c2 = c0 + 2048;
  const uint8_t *c3 = c0 + 3072;
  uint32x4_t cv[8];
  for (int i = 0; i < 8; i++) {
    cv[i] = vdupq_n_u32(key[i]);
  }
  uint32_t ctr_lo_arr[4] = {
    (uint32_t)(start_counter + 0),
    (uint32_t)(start_counter + 1),
    (uint32_t)(start_counter + 2),
    (uint32_t)(start_counter + 3),
  };
  uint32_t ctr_hi_arr[4] = {
    (uint32_t)((start_counter + 0) >> 32),
    (uint32_t)((start_counter + 1) >> 32),
    (uint32_t)((start_counter + 2) >> 32),
    (uint32_t)((start_counter + 3) >> 32),
  };
  uint32x4_t ctr_lo = vld1q_u32(ctr_lo_arr);
  uint32x4_t ctr_hi = vld1q_u32(ctr_hi_arr);
  uint32x4_t vblen = vdupq_n_u32(64u);
  uint32x4_t viv0 = vdupq_n_u32(MBT_B3_IV[0]);
  uint32x4_t viv1 = vdupq_n_u32(MBT_B3_IV[1]);
  uint32x4_t viv2 = vdupq_n_u32(MBT_B3_IV[2]);
  uint32x4_t viv3 = vdupq_n_u32(MBT_B3_IV[3]);

  for (int b = 0; b < 16; b++) {
    uint32x4_t m[16];
    int boff = b * 64;
    for (int g = 0; g < 4; g++) {
      uint32x4_t r0, r1, r2, r3;
      memcpy(&r0, c0 + boff + g * 16, 16);
      memcpy(&r1, c1 + boff + g * 16, 16);
      memcpy(&r2, c2 + boff + g * 16, 16);
      memcpy(&r3, c3 + boff + g * 16, 16);
      mbt_transpose4x4(&r0, &r1, &r2, &r3);
      m[g * 4 + 0] = r0;
      m[g * 4 + 1] = r1;
      m[g * 4 + 2] = r2;
      m[g * 4 + 3] = r3;
    }
    uint32_t bf = flags;
    if (b == 0) bf |= B3_CHUNK_START;
    if (b == 15) bf |= B3_CHUNK_END;
    uint32x4_t s[16] = {
      cv[0], cv[1], cv[2], cv[3], cv[4], cv[5], cv[6], cv[7],
      viv0, viv1, viv2, viv3, ctr_lo, ctr_hi, vblen, vdupq_n_u32(bf),
    };
    mbt_b3_round_neon(s, m); mbt_b3_permute_neon(m);
    mbt_b3_round_neon(s, m); mbt_b3_permute_neon(m);
    mbt_b3_round_neon(s, m); mbt_b3_permute_neon(m);
    mbt_b3_round_neon(s, m); mbt_b3_permute_neon(m);
    mbt_b3_round_neon(s, m); mbt_b3_permute_neon(m);
    mbt_b3_round_neon(s, m); mbt_b3_permute_neon(m);
    mbt_b3_round_neon(s, m);
    for (int i = 0; i < 8; i++) {
      cv[i] = veorq_u32(s[i], s[i + 8]);
    }
  }
  uint32x4_t lo0 = cv[0], lo1 = cv[1], lo2 = cv[2], lo3 = cv[3];
  uint32x4_t hi0 = cv[4], hi1 = cv[5], hi2 = cv[6], hi3 = cv[7];
  mbt_transpose4x4(&lo0, &lo1, &lo2, &lo3);
  mbt_transpose4x4(&hi0, &hi1, &hi2, &hi3);
  vst1q_u32(out_cvs + 0, lo0);  vst1q_u32(out_cvs + 4, hi0);
  vst1q_u32(out_cvs + 8, lo1);  vst1q_u32(out_cvs + 12, hi1);
  vst1q_u32(out_cvs + 16, lo2); vst1q_u32(out_cvs + 20, hi2);
  vst1q_u32(out_cvs + 24, lo3); vst1q_u32(out_cvs + 28, hi3);
#else
  for (int lane = 0; lane < 4; lane++) {
    mbt_blake3_compress_chunk(
        key, start_counter + (uint64_t)lane, data, off + lane * 1024, flags,
        out_cvs + lane * 8);
  }
#endif
}
