/* Copyright 2026 Joey Qytyku
   SPDX-License-Identifier: ISC */

#ifndef _INTTYPES_H
#define _INTTYPES_H

/* Must not use quotes, because users can override the search dir! */
#include <_port.h>

#include <stdint.h>

typedef struct { intmax_t quot; intmax_t rem; } imaxdiv_t;

/* strto?max functions are not supported in freestanding mode */

#if defined(__STDC_HOSTED__)
	intmax_t  strtoimax(const char* __restrict__, char** __restrict__, int);
	uintmax_t strtoumax(const char* __restrict__, char** __restrict__, int);
#endif

imaxdiv_t imaxdiv(intmax_t, intmax_t);
intmax_t imaxabs(intmax_t);

#define PRIo8		"hho"
#define PRIoLEAST8	"hho"
#define PRIoFAST8	"hho"

#define PRIo16		"ho"
#define PRIoLEAST16	"ho"
#define PRIoFAST16	"ho"

#define PRIo32		"o"
#define PRIoLEAST32	"o"
#define PRIoFAST32	"o"

#define PRIo64		 "llo"
#define PRIoLEAST364 "llo"
#define PRIoFAST364	 "llo"


#define PRIoMAX 	"llo"
#define PRIoPTR		"lo"

#define PRIu8		"hhu"
#define PRIuLEAST8	"hhu"
#define PRIuFAST8	"hhu"

#define PRIu16		"hu"
#define PRIuLEAST16	"hu"
#define PRIuFAST16	"hu"

#define PRIu32		""
#define PRIuLEAST32	""
#define PRIuFAST32	""

#define PRIu64		""
#define PRIuLEAST64	""
#define PRIuFAST64	""

/*
PRIuMAX
PRIuPTR
PRIxN
PRIxLEASTN
PRIxFASTN
PRIxMAX
PRIxPTR
PRIXN
PRIXLEASTN
PRIXFASTN
PRIXMAX
PRIXPTR
4 The fscanf macros for signed integers are:
SCNdN SCNdLEASTN SCNdFASTN SCNdMAX SCNdPTR
SCNiN SCNiLEASTN SCNiFASTN SCNiMAX SCNiPTR */

#endif /*_INTTYPES_H*/
