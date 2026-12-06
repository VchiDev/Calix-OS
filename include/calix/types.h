#ifndef CALIX_TYPES_H
#define CALIX_TYPES_H

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>

typedef uint8_t  calix_u8;
typedef uint16_t calix_u16;
typedef uint32_t calix_u32;
typedef uint64_t calix_u64;
typedef int8_t   calix_i8;
typedef int16_t  calix_i16;
typedef int32_t  calix_i32;
typedef int64_t  calix_i64;
typedef uintptr_t calix_uptr;
typedef size_t calix_size;

#define CALIX_PAGE_SIZE 4096ULL
#define CALIX_ARRAY_COUNT(a) (sizeof(a) / sizeof((a)[0]))
#define CALIX_ALIGN_UP(v, a) (((v) + ((a) - 1)) & ~((a) - 1))
#define CALIX_ALIGN_DOWN(v, a) ((v) & ~((a) - 1))

#endif
