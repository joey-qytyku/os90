/* Copyright 2026 Joey Qytyku */

/*
	Read Aug 8 entry, it has valuable information.
	Also Aug 21.
*/
#error see above

#ifndef MM_H
#define MM_H

#ifndef __TYPE_H_INCLUDED
#include "type.h"
#endif

#define MMU_Pnp 1U  /* Page was not present */
#define MMU_Wri 2U  /* Fault caused by write */
#define MMU_Usr 4U  /* Caused by ring 3 */
#define MMU_Rea 8U  /* Caused by read */
#define MMU_Ins 16U /* Instruction fetch */

#define Mb(x) ((unsigned)(x) * 1048576U)
#define Kb(x) ((unsigned)(x) * 1024U)

#define Alignup(V, A) ( ((V)+((A)-1U)) & (-(A)) )

#define Page_Map_Mask 0xFFFFF000U
#define Page_Size 4096U
#define PDE_Shift 22U
#define PTE_Shift 12U

/* TODO: Add the special ones */

#define Pg_PAT 0x40000U /* Use PAT */
#define Pg_G   0x100U   /* Page is global, CPU avoids TLB flush */
#define Pg_D   0x040U   /* Page is dirty, was accessed */
#define Pg_A   0x020U   /* The page table/dir was used */
#define Pg_RW  0x002U   /* Read/write */
#define Pg_U   0x004U   /* User */
#define Pg_PCD 0x010U   /* Page cache disable */
#define Pg_PWT 0x008U   /* Page write though cache */
#define Pg_P   1U       /* Present */

/* Page operations (or pageops) are a 32-bit pair with an and/or mask. */
#define _pset(PG) ((PG)<<16U | (PG))
/* #define _pclr(PG) ((PG)<<16U | ) */

typedef struct __memhandle *MEMHND;

MEMHND PhysAlloc(udwrd_t _Count, uword_t _Page_bits);

void* VasRangeOp(udwrd_t pages_alloc, void* ptr_free);

void MapMem(void*, MEMHND);

/*  Get a 64-bit map of every free page in [0xA0000,0xE7FFF]
	FLAG: It isn't technically enough. It is better to expose an array instead.
*/
qwrd_t GetUMAMap(void);

int PokeHole(void*, udwrd_t);

/*	Arg is negative or positive.

	NOTE: DO NOT REMOVE. There are many uses for it.
*/
void MmCriticalSection(int);

#endif /* MM_H */
