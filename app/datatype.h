#ifndef DATATYPE_H_
#define DATATYPE_H_

#include <limits.h>
#include <stdint.h>

typedef volatile unsigned int REG;
typedef volatile unsigned short SREG;
typedef volatile unsigned char CREG;

typedef REG *pREG;

typedef unsigned char BOOL;

typedef int8_t INT8S;
typedef int16_t INT16S;
typedef int32_t INT32S;
typedef signed long long INT64S;

typedef uint8_t INT8U;
typedef uint16_t INT16U;
typedef uint32_t INT32U;

typedef int8_t INT8, *PINT8;
typedef int16_t INT16, *PINT16;
typedef int32_t INT32, *PINT32;
typedef int64_t INT64, *PINT64;

typedef uint8_t UINT8, *PUINT8;
typedef uint16_t UINT16, *PUINT16;
typedef uint32_t UINT32, *PUINT32;
typedef uint64_t UINT64, *PUINT64;

typedef float Float32;
typedef double Float64;

typedef uint32_t CPU_Type;

#define __O volatile  /*!< defines 'write only' permissions     */
#define __IO volatile /*!< defines 'read / write' permissions   */

#define CONST const

#define STATIC static

#define IN
#define OUT
#define INOUT

#define SIZEOF_BYTE 1
#define SIZEOF_CHAR 1

#define SIZEOF_INT 2
#define SIZEOF_SINT 2
#define SIZEOF_WORD 2

#define SIZEOF_DWORD 4
#define SIZEOF_LONG 4
#define SIZEOF_DOUBLE 8

#define SIZEOF_DATASEGHDR 8

#define SIZEOF_SETDATA 64

#ifndef NULL
#define NULL ((void *)0)
#endif

#ifndef CNULL
#define CNULL (0)
#endif

#ifndef ENULL
#define ENULL ((void *)0xFFFFFFFF)
#endif

#ifndef TRUE
#define TRUE (0xFF)
#endif

#ifndef FALSE
#define FALSE (0x00)
#endif

#ifndef SUCCESS
#define SUCCESS 0
#endif

#ifndef FAILURE
#define FAILURE -1
#endif

#define TIMEOUT 0x1000

#define STATUS_ERR 1
#define STATUS_OK 0

#define BYTE_MAX (UINT8)255
#define SINT_MAX (INT16)32767
#define SINT_MIN (INT16) - 32768
#define WORD_MAX (UINT16)65535
#define DWORD_MAX (UINT32)4294967295UL

/* LD-specific */
#define AWL_INT signed short int
#define AWL_INT_MAX SINT_MAX
#define AWL_INT_MIN SINT_MIN
#define AWL_UINT unsigned short int
#define AWL_UINT_MAX WORD_MAX

#endif /* DATATYPE_H_ */
