#pragma once
#include "platform.hpp" // IWYU pragma: keep
#include "math.hpp"

#ifdef __AVX512F__
    using reg = __m512;
    using ireg = __m512i;
    using mask = __mmask16;

    static inline constexpr size_t width = 16;
    static inline constexpr size_t last = 15;
    static inline const __m512 _epsl = _mm512_set1_ps(epsl);
    static inline const __m512 _opf = _mm512_set1_ps(1.5f);
    static inline const __m512 _pf = _mm512_set1_ps(0.5f);

    static inline reg load(const float* p) { return _mm512_load_ps(p); }
    static inline void store(float* p, reg r) { _mm512_store_ps(p, r); }

    static inline reg loadu(const float* p) { return _mm512_loadu_ps(p); }
    static inline void storeu(float* p, reg r) { _mm512_storeu_ps(p, r); }

    static inline reg gather(const float* __restrict p, const ireg i) {
        return _mm512_i32gather_ps(i, p, 4);
    }
    static inline ireg gather(const size_t* __restrict p, const ireg i) {
        return _mm512_i32gather_epi32(i, p, 8);
    }

    static inline mask mall() { return 0xffff; }
    static inline bool mnone(mask m) { return m == 0; }
    static inline mask mand(mask a, mask b) { return a & b; }
    static inline mask mor(mask a, mask b) { return a | b; }
    static inline mask mnand(mask a, mask b) { return static_cast<mask>(a & ~b); }

    static inline mask lt(reg a, reg b) { return _mm512_cmp_ps_mask(a, b, _CMP_LT_OQ); }
    static inline mask eq0(ireg a) { return _mm512_cmpeq_epi32_mask(a, _mm512_setzero_si512()); }

    static inline reg select(mask m, reg a, reg b) { return _mm512_mask_blend_ps(m, b, a); }
    static inline ireg select(mask m, ireg a, ireg b) { return _mm512_mask_blend_epi32(m, b, a); }
    static inline reg madd(reg s, mask m, reg v) { return _mm512_mask_add_ps(s, m, s, v); }

    static inline reg set1(float v) { return _mm512_set1_ps(v); }
    static inline ireg set1i(int v) { return _mm512_set1_epi32(v); }

    static inline reg zero() { return _mm512_setzero_ps(); }

    static inline reg min(reg a, reg b) { return _mm512_min_ps(a, b); }
    static inline reg max(reg a, reg b) { return _mm512_max_ps(a, b); }

    static inline reg rsqrtn(reg d2) {
        reg r = _mm512_rsqrt14_ps(d2);
        return r * (_opf - _pf * d2 * r * r);
    }

    // https://stackoverflow.com/questions/26896432/horizontal-add-with-m512-avx512
    static inline float hsum(reg r) {
        __m256 low256  = _mm512_castps512_ps256(r);
        __m256 high256 = _mm512_extractf32x8_ps(r, 1);
        __m256 res256  = _mm256_add_ps(low256, high256);

        __m128 low128  = _mm256_castps256_ps128(res256);
        __m128 high128 = _mm256_extractf128_ps(res256, 1);
        __m128 res128  = _mm_add_ps(low128, high128);

        __m128 shuf64  = _mm_movehdup_ps(res128);
        __m128 res64   = _mm_add_ps(res128, shuf64);

        __m128 final   = _mm_add_ss(res64, _mm_movehl_ps(res64, res64));

        return _mm_cvtss_f32(final);
    }
#elif defined(__AVX2__)
    using reg = __m256;
    using ireg = __m256i;
    using mask = __m256;

    static inline constexpr size_t width = 8;
    static inline constexpr size_t last = 7;
    static inline const __m256 _epsl = _mm256_set1_ps(epsl);
    static inline const __m256 _opf = _mm256_set1_ps(1.5f);
    static inline const __m256 _pf = _mm256_set1_ps(0.5f);
    static inline const __m256 _zero = _mm256_setzero_ps();
    static inline const __m256 _m2ds = _mm256_set1_ps(65535.0f);

    static inline reg load(const float* p) { return _mm256_load_ps(p); }
    static inline void store(float* p, reg r) { _mm256_store_ps(p, r); }

    static inline reg loadu(const float* p) { return _mm256_loadu_ps(p); }
    static inline void storeu(float* p, reg r) { _mm256_storeu_ps(p, r); }

    static inline reg gather(const float* __restrict p, const ireg i) {
        return _mm256_i32gather_ps(p, i, 4);
    }
    static inline ireg gather(const size_t* __restrict p, const ireg i) {
        return _mm256_i32gather_epi32(reinterpret_cast<const int*>(p), i, 8);
    }

    static inline mask mall() { return _mm256_castsi256_ps(_mm256_set1_epi32(-1)); }
    static inline bool mnone(mask m) { return _mm256_movemask_ps(m) == 0; }
    static inline mask mand(mask a, mask b) { return _mm256_and_ps(a, b); }
    static inline mask mor(mask a, mask b) { return _mm256_or_ps(a, b); }
    static inline mask mnand(mask a, mask b) { return _mm256_andnot_ps(b, a); }

    static inline mask lt(reg a, reg b) { return _mm256_cmp_ps(a, b, _CMP_LT_OQ); }
    static inline mask eq0(ireg a) {
        return _mm256_castsi256_ps(_mm256_cmpeq_epi32(a, _mm256_setzero_si256()));
    }

    static inline reg select(mask m, reg a, reg b) { return _mm256_blendv_ps(b, a, m); }
    static inline ireg select(mask m, ireg a, ireg b) {
        return _mm256_castps_si256(_mm256_blendv_ps(
            _mm256_castsi256_ps(b), _mm256_castsi256_ps(a), m
        ));
    }
    static inline reg madd(reg s, mask m, reg v) { return _mm256_add_ps(s, _mm256_and_ps(m, v)); }

    static inline reg set1(float f) { return _mm256_set1_ps(f); }
    static inline ireg set1i(int v) { return _mm256_set1_epi32(v); }

    static inline reg zero() { return _zero; }

    static inline reg min(reg a, reg b) { return _mm256_min_ps(a, b); }
    static inline reg max(reg a, reg b) { return _mm256_max_ps(a, b); }

    static inline reg rsqrtn(reg d2) {
        reg r = _mm256_rsqrt_ps(d2);
        return r * (_opf - _pf * d2 * r * r);
    }

    // https://stackoverflow.com/questions/49941645/get-sum-of-values-stored-in-m256d-with-sse-avx
    static inline float hsum(reg r) {
        __m128 vlow  = _mm256_castps256_ps128(r);
        __m128 vhigh = _mm256_extractf128_ps(r, 1);
        __m128 v128  = _mm_add_ps(vlow, vhigh);

        __m128 shuf  = _mm_movehl_ps(v128, v128);
        __m128 v64   = _mm_add_ps(v128, shuf);

        __m128 swiz  = _mm_shuffle_ps(v64, v64, _MM_SHUFFLE(1, 1, 1, 1));
        __m128 v32   = _mm_add_ss(v64, swiz);

        return _mm_cvtss_f32(v32);
    }
#else
    using reg = float;
    using ireg = int32_t;
    using mask = bool;

    static inline constexpr size_t width = 1;
    static inline constexpr size_t last = 0;
    static inline const float _epsl = epsl;
    static inline const float _opf = 1.5f;
    static inline const float _pf = 0.5f;

    static inline reg load(const float* p) { return *p; }
    static inline void store(float* p, reg r) { *p = r; }

    static inline reg loadu(const float* p) { return load(p); }
    static inline void storeu(float* p, reg r) { store(p, r); }

    static inline reg gather(const float* __restrict p, const ireg i) { return p[i]; }
    static inline ireg gather(const size_t* __restrict p, const ireg i) {
        return static_cast<ireg>(p[i]);
    }

    static inline mask mall() { return true; }
    static inline bool mnone(mask m) { return !m; }
    static inline mask mand(mask a, mask b) { return a && b; }
    static inline mask mor(mask a, mask b) { return a || b; }
    static inline mask mnand(mask a, mask b) { return a && !b; }

    static inline mask lt(reg a, reg b) { return a < b; }
    static inline mask eq0(ireg a) { return a == 0; }

    static inline reg select(mask m, reg a, reg b) { return m ? a : b; }
    static inline ireg select(mask m, ireg a, ireg b) { return m ? a : b; }
    static inline reg madd(reg s, mask m, reg v) { return m ? s + v : s; }

    static inline reg set1(float f) { return f; }
    static inline ireg set1i(int v) { return v; }

    static inline reg zero() { return 0.0f; }

    static inline reg min(reg a, reg b) { return std::min(a, b); }
    static inline reg max(reg a, reg b) { return std::max(a, b); }

    static inline reg rsqrtn(reg d2) {
        return frsqrtn(d2);
    }
    static inline float hsum(reg r) {
        return r;
    }
#endif
