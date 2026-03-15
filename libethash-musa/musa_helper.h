#pragma once

#include <musa.h>

#include <musa_runtime.h>

#define DEV_INLINE __device__ __forceinline__

#ifdef __INTELLISENSE__
/* reduce vstudio warnings (__byteperm, blockIdx...) */
#include <device_functions.h>
#include <device_launch_parameters.h>
#define __launch_bounds__(max_tpb, min_blocks)
#define asm("a" : "=l"(result) : "l"(a))
#define __MUSA_ARCH__ 220

uint32_t __byte_perm(uint32_t x, uint32_t y, uint32_t z);
uint32_t __shfl(uint32_t x, uint32_t y, uint32_t z);
uint32_t atomicExch(uint32_t* x, uint32_t y);
uint32_t atomicAdd(uint32_t* x, uint32_t y);
void __syncthreads(void);
void __threadfence(void);
void __threadfence_block(void);
#endif

#include <stdint.h>

#ifndef MAX_GPUS
#define MAX_GPUS 32
#endif

extern "C" int device_map[MAX_GPUS];
extern "C" long device_sm[MAX_GPUS];
extern musaStream_t gpustream[MAX_GPUS];

// common functions
extern void musa_check_cpu_init(int thr_id, uint32_t threads);
extern void musa_check_cpu_setTarget(const void* ptarget);
extern void musa_check_cpu_setTarget_mod(const void* ptarget, const void* ptarget2);
extern uint32_t musa_check_hash(
    int thr_id, uint32_t threads, uint32_t startNounce, uint32_t* d_inputHash);
extern uint32_t musa_check_hash_suppl(
    int thr_id, uint32_t threads, uint32_t startNounce, uint32_t* d_inputHash, uint32_t foundnonce);
extern void musaReportHardwareFailure(int thr_id, musaError_t error, const char* func);

#ifndef __MUSA_ARCH__
// define blockDim and threadIdx for host
extern const dim3 blockDim;
extern const uint3 threadIdx;
#endif


#ifndef SPH_C32
#define SPH_C32(x) ((x##U))
#endif

#ifndef SPH_C64
#define SPH_C64(x) ((x##ULL))
#endif

#ifndef SPH_T32
#define SPH_T32(x) (x)
#endif
#ifndef SPH_T64
#define SPH_T64(x) (x)
#endif

#define ROTL32c(x, n) ((x) << (n)) | ((x) >> (32 - (n)))

// Use portable C++ implementations for MUSA compatibility
DEV_INLINE uint32_t ROTL32(const uint32_t x, const uint32_t n)
{
    return (x << n) | (x >> (32 - n));
}

DEV_INLINE uint32_t ROTR32(const uint32_t x, const uint32_t n)
{
    return (x >> n) | (x << (32 - n));
}

DEV_INLINE uint64_t MAKE_ULONGLONG(uint32_t LO, uint32_t HI)
{
    return ((uint64_t)HI << 32) | (uint64_t)LO;
}

// Endian swap for 32 bit types
#ifdef __MUSA_ARCH__
DEV_INLINE uint32_t cuda_swab32(const uint32_t x)
{
    return __byte_perm(x, x, 0x0123);
}
#else
/* host */
#define cuda_swab32(x)                                                                       \
    ((((x) << 24) & 0xff000000u) | (((x) << 8) & 0x00ff0000u) | (((x) >> 8) & 0x0000ff00u) | \
        (((x) >> 24) & 0x000000ffu))
#endif

#ifdef __MUSA_ARCH__
DEV_INLINE uint64_t cuda_swab64(const uint64_t x)
{
    // Portable byte swap
    return ((x & 0x00000000000000ffULL) << 56) |
           ((x & 0x000000000000ff00ULL) << 40) |
           ((x & 0x0000000000ff0000ULL) << 24) |
           ((x & 0x00000000ff000000ULL) <<  8) |
           ((x & 0x000000ff00000000ULL) >>  8) |
           ((x & 0x0000ff0000000000ULL) >> 24) |
           ((x & 0x00ff000000000000ULL) >> 40) |
           ((x & 0xff00000000000000ULL) >> 56);
}
#else
/* host */
#define cuda_swab64(x)                                          \
    ((uint64_t)((((uint64_t)(x)&0xff00000000000000ULL) >> 56) | \
                (((uint64_t)(x)&0x00ff000000000000ULL) >> 40) | \
                (((uint64_t)(x)&0x0000ff0000000000ULL) >> 24) | \
                (((uint64_t)(x)&0x000000ff00000000ULL) >> 8) |  \
                (((uint64_t)(x)&0x00000000ff000000ULL) << 8) |  \
                (((uint64_t)(x)&0x0000000000ff0000ULL) << 24) | \
                (((uint64_t)(x)&0x000000000000ff00ULL) << 40) | \
                (((uint64_t)(x)&0x00000000000000ffULL) << 56)))
#endif


#ifdef _WIN64
#define USE_XOR_ASM_OPTS 0
#else
#define USE_XOR_ASM_OPTS 0
#endif

// Use portable C++ for all operations on MUSA
#define xor1(a, b) (a ^ b)

#define xor8(a, b, c, d, e, f, g, h) ((a ^ b) ^ (c ^ d) ^ (e ^ f) ^ (g ^ h))

// device functions for x17 - portable C++ implementations
DEV_INLINE uint64_t xandx(const uint64_t a, const uint64_t b, const uint64_t c)
{
    return ((b ^ c) & a) ^ c;
}

DEV_INLINE uint64_t andor(uint64_t a, uint64_t b, uint64_t c)
{
    return (a & b) | ((a | b) & c);
}

DEV_INLINE uint64_t shr_t64(uint64_t x, uint32_t n)
{
    return x >> n;
}

DEV_INLINE uint64_t shl_t64(uint64_t x, uint32_t n)
{
    return x << n;
}

#ifndef USE_ROT_ASM_OPT
#define USE_ROT_ASM_OPT 0
#endif

// 64-bit ROTATE RIGHT - portable C++
DEV_INLINE uint64_t ROTR64(const uint64_t x, const int offset)
{
    return (x >> offset) | (x << (64 - offset));
}

// 64-bit ROTATE LEFT - portable C++
DEV_INLINE uint64_t ROTL64(const uint64_t x, const int offset)
{
    return (x << offset) | (x >> (64 - offset));
}

DEV_INLINE uint64_t SWAPDWORDS(uint64_t value)
{
    return ROTL64(value, 32);
}

/* lyra2 - int2 operators */

DEV_INLINE void LOHI(uint32_t& lo, uint32_t& hi, uint64_t x)
{
    lo = (uint32_t)(x);
    hi = (uint32_t)(x >> 32);
}

DEV_INLINE uint64_t devectorize(uint2 x)
{
    return ((uint64_t)x.y << 32) | (uint64_t)x.x;
}


DEV_INLINE uint2 vectorize(const uint64_t x)
{
    uint2 result;
    result.x = (uint32_t)(x);
    result.y = (uint32_t)(x >> 32);
    return result;
}
DEV_INLINE void devectorize2(uint4 inn, uint2& x, uint2& y)
{
    x.x = inn.x;
    x.y = inn.y;
    y.x = inn.z;
    y.y = inn.w;
}


DEV_INLINE uint4 vectorize2(uint2 x, uint2 y)
{
    uint4 result;
    result.x = x.x;
    result.y = x.y;
    result.z = y.x;
    result.w = y.y;

    return result;
}

DEV_INLINE uint4 vectorize2(uint2 x)
{
    uint4 result;
    result.x = x.x;
    result.y = x.y;
    result.z = x.x;
    result.w = x.y;
    return result;
}


DEV_INLINE uint4 vectorize4(uint64_t x, uint64_t y)
{
    uint4 result;
    result.x = (uint32_t)(x);
    result.y = (uint32_t)(x >> 32);
    result.z = (uint32_t)(y);
    result.w = (uint32_t)(y >> 32);
    return result;
}
DEV_INLINE void devectorize4(uint4 inn, uint64_t& x, uint64_t& y)
{
    x = ((uint64_t)inn.y << 32) | (uint64_t)inn.x;
    y = ((uint64_t)inn.w << 32) | (uint64_t)inn.z;
}


static DEV_INLINE uint2 vectorizelow(uint32_t v)
{
    uint2 result;
    result.x = v;
    result.y = 0;
    return result;
}
static DEV_INLINE uint2 vectorizehigh(uint32_t v)
{
    uint2 result;
    result.x = 0;
    result.y = v;
    return result;
}

static DEV_INLINE uint2 operator^(uint2 a, uint32_t b)
{
    return make_uint2(a.x ^ b, a.y);
}
static DEV_INLINE uint2 operator^(uint2 a, uint2 b)
{
    return make_uint2(a.x ^ b.x, a.y ^ b.y);
}
static DEV_INLINE uint2 operator&(uint2 a, uint2 b)
{
    return make_uint2(a.x & b.x, a.y & b.y);
}
static DEV_INLINE uint2 operator|(uint2 a, uint2 b)
{
    return make_uint2(a.x | b.x, a.y | b.y);
}
static DEV_INLINE uint2 operator~(uint2 a)
{
    return make_uint2(~a.x, ~a.y);
}
static DEV_INLINE void operator^=(uint2& a, uint2 b)
{
    a = a ^ b;
}
static DEV_INLINE uint2 operator+(uint2 a, uint2 b)
{
    uint2 result;
    uint64_t va = ((uint64_t)a.y << 32) | (uint64_t)a.x;
    uint64_t vb = ((uint64_t)b.y << 32) | (uint64_t)b.x;
    uint64_t vr = va + vb;
    result.x = (uint32_t)(vr);
    result.y = (uint32_t)(vr >> 32);
    return result;
}

static DEV_INLINE uint2 operator+(uint2 a, uint32_t b)
{
    uint2 result;
    uint64_t va = ((uint64_t)a.y << 32) | (uint64_t)a.x;
    uint64_t vr = va + (uint64_t)b;
    result.x = (uint32_t)(vr);
    result.y = (uint32_t)(vr >> 32);
    return result;
}


static DEV_INLINE uint2 operator-(uint2 a, uint32_t b)
{
    uint2 result;
    uint64_t va = ((uint64_t)a.y << 32) | (uint64_t)a.x;
    uint64_t vr = va - (uint64_t)b;
    result.x = (uint32_t)(vr);
    result.y = (uint32_t)(vr >> 32);
    return result;
}


static DEV_INLINE uint2 operator-(uint2 a, uint2 b)
{
    uint2 result;
    uint64_t va = ((uint64_t)a.y << 32) | (uint64_t)a.x;
    uint64_t vb = ((uint64_t)b.y << 32) | (uint64_t)b.x;
    uint64_t vr = va - vb;
    result.x = (uint32_t)(vr);
    result.y = (uint32_t)(vr >> 32);
    return result;
}


static DEV_INLINE uint4 operator^(uint4 a, uint4 b)
{
    return make_uint4(a.x ^ b.x, a.y ^ b.y, a.z ^ b.z, a.w ^ b.w);
}
static DEV_INLINE uint4 operator&(uint4 a, uint4 b)
{
    return make_uint4(a.x & b.x, a.y & b.y, a.z & b.z, a.w & b.w);
}
static DEV_INLINE uint4 operator|(uint4 a, uint4 b)
{
    return make_uint4(a.x | b.x, a.y | b.y, a.z | b.z, a.w | b.w);
}
static DEV_INLINE uint4 operator~(uint4 a)
{
    return make_uint4(~a.x, ~a.y, ~a.z, ~a.w);
}
static DEV_INLINE void operator^=(uint4& a, uint4 b)
{
    a = a ^ b;
}
static DEV_INLINE uint4 operator^(uint4 a, uint2 b)
{
    return make_uint4(a.x ^ b.x, a.y ^ b.y, a.z ^ b.x, a.w ^ b.y);
}


static DEV_INLINE void operator+=(uint2& a, uint2 b)
{
    a = a + b;
}

/**
 * basic multiplication between 64bit no carry outside that range (ie mul.lo.b64(a*b))
 */
static DEV_INLINE uint2 operator*(uint2 a, uint2 b)
{
    uint64_t va = ((uint64_t)a.y << 32) | (uint64_t)a.x;
    uint64_t vb = ((uint64_t)b.y << 32) | (uint64_t)b.x;
    uint64_t vr = va * vb;
    uint2 result;
    result.x = (uint32_t)(vr);
    result.y = (uint32_t)(vr >> 32);
    return result;
}

// uint2 rotate methods - portable C++ implementations
DEV_INLINE uint2 ROR2(const uint2 a, const int offset)
{
    uint2 result;
    if (offset < 32)
    {
        result.x = (a.x >> offset) | (a.y << (32 - offset));
        result.y = (a.y >> offset) | (a.x << (32 - offset));
    }
    else
    {
        result.x = (a.y >> (offset - 32)) | (a.x << (64 - offset));
        result.y = (a.x >> (offset - 32)) | (a.y << (64 - offset));
    }
    return result;
}


DEV_INLINE uint32_t ROL8(const uint32_t x)
{
    return __byte_perm(x, x, 0x2103);
}
DEV_INLINE uint32_t ROL16(const uint32_t x)
{
    return __byte_perm(x, x, 0x1032);
}
DEV_INLINE uint32_t ROL24(const uint32_t x)
{
    return __byte_perm(x, x, 0x0321);
}

DEV_INLINE uint2 ROR8(const uint2 a)
{
    uint2 result;
    result.x = __byte_perm(a.y, a.x, 0x0765);
    result.y = __byte_perm(a.y, a.x, 0x4321);

    return result;
}

DEV_INLINE uint2 ROR16(const uint2 a)
{
    uint2 result;
    result.x = __byte_perm(a.y, a.x, 0x1076);
    result.y = __byte_perm(a.y, a.x, 0x5432);

    return result;
}

DEV_INLINE uint2 ROR24(const uint2 a)
{
    uint2 result;
    result.x = __byte_perm(a.y, a.x, 0x2107);
    result.y = __byte_perm(a.y, a.x, 0x6543);

    return result;
}

DEV_INLINE uint2 ROL8(const uint2 a)
{
    uint2 result;
    result.x = __byte_perm(a.y, a.x, 0x6543);
    result.y = __byte_perm(a.y, a.x, 0x2107);

    return result;
}

DEV_INLINE uint2 ROL16(const uint2 a)
{
    uint2 result;
    result.x = __byte_perm(a.y, a.x, 0x5432);
    result.y = __byte_perm(a.y, a.x, 0x1076);

    return result;
}

DEV_INLINE uint2 ROL24(const uint2 a)
{
    uint2 result;
    result.x = __byte_perm(a.y, a.x, 0x4321);
    result.y = __byte_perm(a.y, a.x, 0x0765);

    return result;
}


__inline__ __device__ uint2 ROL2(const uint2 a, const int offset)
{
    uint2 result;
    if (offset >= 32)
    {
        result.x = (a.x << (offset - 32)) | (a.y >> (64 - offset));
        result.y = (a.y << (offset - 32)) | (a.x >> (64 - offset));
    }
    else
    {
        result.x = (a.y << (offset)) | (a.x >> (32 - offset));
        result.y = (a.x << (offset)) | (a.y >> (32 - offset));
    }
    return result;
}

DEV_INLINE uint64_t ROTR16(uint64_t x)
{
    return ROTR64(x, 16);
}
DEV_INLINE uint64_t ROTL16(uint64_t x)
{
    return ROTL64(x, 16);
}

static __forceinline__ __device__ uint2 SHL2(uint2 a, int offset)
{
    if (offset <= 32)
    {
        a.y = (a.y << offset) | (a.x >> (32 - offset));
        a.x = (a.x << offset);
    }
    else
    {
        a.y = (a.x << (offset - 32));
        a.x = 0;
    }
    return a;
}
static __forceinline__ __device__ uint2 SHR2(uint2 a, int offset)
{
    if (offset <= 32)
    {
        a.x = (a.x >> offset) | (a.y << (32 - offset));
        a.y = (a.y >> offset);
    }
    else
    {
        a.x = (a.y >> (offset - 32));
        a.y = 0;
    }
    return a;
}

static DEV_INLINE uint64_t devectorizeswap(uint2 v)
{
    return MAKE_ULONGLONG(cuda_swab32(v.y), cuda_swab32(v.x));
}
static DEV_INLINE uint2 vectorizeswap(uint64_t v)
{
    uint2 result;
    LOHI(result.y, result.x, v);
    result.x = cuda_swab32(result.x);
    result.y = cuda_swab32(result.y);
    return result;
}


DEV_INLINE uint32_t devectorize16(ushort2 x)
{
    return ((uint32_t)x.y << 16) | (uint32_t)x.x;
}


DEV_INLINE ushort2 vectorize16(uint32_t x)
{
    ushort2 result;
    result.x = (unsigned short)(x);
    result.y = (unsigned short)(x >> 16);
    return result;
}


static DEV_INLINE uint4 mul4(uint4 a)
{
    uint4 result;
    uint64_t r0 = (uint64_t)a.x * (uint64_t)a.y;
    uint64_t r1 = (uint64_t)a.z * (uint64_t)a.w;
    result.x = (uint32_t)(r0);
    result.y = (uint32_t)(r0 >> 32);
    result.z = (uint32_t)(r1);
    result.w = (uint32_t)(r1 >> 32);
    return result;
}
static DEV_INLINE uint4 add4(uint4 a, uint4 b)
{
    uint4 result;
    uint64_t r0 = ((uint64_t)a.y << 32 | (uint64_t)a.x) + ((uint64_t)b.y << 32 | (uint64_t)b.x);
    uint64_t r1 = ((uint64_t)a.w << 32 | (uint64_t)a.z) + ((uint64_t)b.w << 32 | (uint64_t)b.z);
    result.x = (uint32_t)(r0);
    result.y = (uint32_t)(r0 >> 32);
    result.z = (uint32_t)(r1);
    result.w = (uint32_t)(r1 >> 32);
    return result;
}

static DEV_INLINE uint4 madd4(uint4 a, uint4 b)
{
    uint4 result;
    uint64_t r0 = (uint64_t)a.x * (uint64_t)a.y + ((uint64_t)b.y << 32 | (uint64_t)b.x);
    uint64_t r1 = (uint64_t)a.z * (uint64_t)a.w + ((uint64_t)b.w << 32 | (uint64_t)b.z);
    result.x = (uint32_t)(r0);
    result.y = (uint32_t)(r0 >> 32);
    result.z = (uint32_t)(r1);
    result.w = (uint32_t)(r1 >> 32);
    return result;
}

DEV_INLINE uint32_t xor3b(uint32_t a, uint32_t b, uint32_t c)
{
    return a ^ b ^ c;
}

DEV_INLINE uint32_t shr_t32(uint32_t x, uint32_t n)
{
    return x >> n;
}

DEV_INLINE uint32_t shl_t32(uint32_t x, uint32_t n)
{
    return x << n;
}

// device functions for pluck - portable C++
DEV_INLINE uint32_t andor32(uint32_t a, uint32_t b, uint32_t c)
{
    return (a & b) | ((a | b) & c);
}

DEV_INLINE uint32_t bfe(uint32_t x, uint32_t bit, uint32_t numBits)
{
    return (x >> bit) & ((1u << numBits) - 1u);
}

DEV_INLINE uint32_t bfi(uint32_t x, uint32_t a, uint32_t bit, uint32_t numBits)
{
    uint32_t mask = ((1u << numBits) - 1u) << bit;
    return (a & ~mask) | ((x << bit) & mask);
}
