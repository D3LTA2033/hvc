#ifndef HV_COMMON_H
#define HV_COMMON_H

#if defined(__cplusplus)
extern "C" {
#endif

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>
#include <stdalign.h>
#include <assert.h>
#include <stddef.h>

#define HV_VERSION_MAJOR 0
#define HV_VERSION_MINOR 1
#define HV_VERSION_PATCH 0

#if defined(__clang__)
    #define HV_COMPILER_CLANG 1
#else
    #define HV_COMPILER_CLANG 0
#endif

#if defined(__GNUC__) && !defined(__clang__)
    #define HV_COMPILER_GCC 1
#else
    #define HV_COMPILER_GCC 0
#endif

#if defined(_MSC_VER)
    #define HV_COMPILER_MSVC 1
#else
    #define HV_COMPILER_MSVC 0
#endif

#if defined(_WIN32) || defined(_WIN64)
    #define HV_PLATFORM_WINDOWS 1
#else
    #define HV_PLATFORM_WINDOWS 0
#endif

#if defined(__linux__)
    #define HV_PLATFORM_LINUX 1
#else
    #define HV_PLATFORM_LINUX 0
#endif

#if defined(__APPLE__) && defined(__MACH__)
    #define HV_PLATFORM_MACOS 1
#else
    #define HV_PLATFORM_MACOS 0
#endif

#if defined(__x86_64__) || defined(_M_X64)
    #define HV_ARCH_X86_64 1
#else
    #define HV_ARCH_X86_64 0
#endif

#if defined(__i386__) || defined(_M_IX86)
    #define HV_ARCH_X86 1
#else
    #define HV_ARCH_X86 0
#endif

#if defined(__aarch64__) || defined(_M_ARM64)
    #define HV_ARCH_ARM64 1
#else
    #define HV_ARCH_ARM64 0
#endif

#if defined(__riscv) && (__riscv_xlen == 64)
    #define HV_ARCH_RISCV64 1
#else
    #define HV_ARCH_RISCV64 0
#endif

typedef int8_t      hv_i8;
typedef int16_t     hv_i16;
typedef int32_t     hv_i32;
typedef int64_t     hv_i64;
typedef uint8_t     hv_u8;
typedef uint16_t    hv_u16;
typedef uint32_t    hv_u32;
typedef uint64_t    hv_u64;
typedef size_t      hv_usize;
typedef ptrdiff_t   hv_isize;

typedef bool        hv_bool;

#ifndef HV_NULL
    #define HV_NULL ((void*)0)
#endif

#define HV_UNUSED(x) ((void)(x))
#define HV_ARRAY_SIZE(x) (sizeof(x) / sizeof((x)[0]))
#define HV_MIN(a, b) (((a) < (b)) ? (a) : (b))
#define HV_MAX(a, b) (((a) > (b)) ? (a) : (b))
#define HV_ALIGN(x) alignas(x)

#if HV_COMPILER_GCC || HV_COMPILER_CLANG
    #define HV_LIKELY(x)   __builtin_expect(!!(x), 1)
    #define HV_UNLIKELY(x) __builtin_expect(!!(x), 0)
#else
    #define HV_LIKELY(x)   (x)
    #define HV_UNLIKELY(x) (x)
#endif

#if HV_COMPILER_MSVC
    #define HV_API __declspec(dllexport)
#elif HV_COMPILER_GCC || HV_COMPILER_CLANG
    #define HV_API __attribute__((visibility("default")))
#else
    #define HV_API
#endif

#if HV_COMPILER_MSVC
    #define HV_INTERNAL static
#elif HV_COMPILER_GCC || HV_COMPILER_CLANG
    #define HV_INTERNAL __attribute__((visibility("hidden"))) static
#else
    #define HV_INTERNAL static
#endif

#define HV_ASSERT(expr) assert(expr)

typedef enum hv_log_level {
    HV_LOG_NONE = 0,
    HV_LOG_ERROR,
    HV_LOG_WARN,
    HV_LOG_INFO,
    HV_LOG_DEBUG,
    HV_LOG_TRACE,
} hv_log_level_t;

typedef enum hv_error_code {
    HV_OK = 0,
    HV_ERR_UNKNOWN,
    HV_ERR_NO_MEMORY,
    HV_ERR_INVALID_ARG,
    HV_ERR_NOT_IMPLEMENTED,
    HV_ERR_IO,
    HV_ERR_OVERFLOW,
    HV_ERR_UNDERFLOW,
    HV_ERR_BOUNDS,
    HV_ERR_CORRUPT,
    HV_ERR_PERM,
    HV_ERR_TIMEOUT,
    HV_ERR_NOT_FOUND,
    HV_ERR_EXISTS,
} hv_error_code_t;

#if defined(__cplusplus)
}
#endif

#endif