/*
 * Layer 1 基础层：沿用原 ROE 平台 SDK 命名风格的基础类型别名与返回码约定，
 * 让 IPC 协议结构体与既有业务代码风格保持一致。全工程各层均可引用，
 * 本文件不依赖任何上层模块。
 * 注意：Wire 结构体（ui/ipc/protocol）一律使用定宽类型（ROE_U8/U16/U32 等）。
 */
#ifndef UI_BASE_ROE_TYPES_H
#define UI_BASE_ROE_TYPES_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef unsigned char      ROE_U8;
typedef unsigned short     ROE_U16;
typedef unsigned int       ROE_U32;
typedef signed char        ROE_S8;
typedef short              ROE_S16;
typedef int                ROE_S32;
/* ROE_UL/ROE_SL 宽度随平台变化（Windows LLP64 为 32 位、Linux LP64 为 64 位），
 * 禁止用于协议帧等跨平台二进制布局，只能做本地计数/返回值。 */
typedef unsigned long      ROE_UL;
typedef signed long        ROE_SL;
typedef float              ROE_FLOAT;
typedef double             ROE_DOUBLE;
typedef unsigned long long ROE_U64;
typedef long long          ROE_S64;
typedef char               ROE_CH8;
typedef char               ROE_CHAR;
typedef size_t             ROE_SIZE;

#define ROE_VOID void

#ifndef NULL
#define NULL 0L
#endif

#define ROE_NULL    0L
/* 全工程统一返回码约定：0=成功，-1=失败（非 0 即失败）。 */
#define ROE_SUCCESS 0
#define ROE_FAILURE (-1)

#ifdef __cplusplus
}
#endif

#endif /* UI_BASE_ROE_TYPES_H */
