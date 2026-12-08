/* Copyright 2025-2026 Joey Qytyku
/* SPDX-License-Identifier: ISC */

#ifndef PC_H
#define PC_H

/* WARNING: do not change the port to unsigned short. */

/* FLAG: why not group the macros by size instead of repeating? */

#define MAKE_OPS(ASM_TYPE_SFX, TYPE) \
static __inline__ TYPE inport##ASM_TYPE_SFX(unsigned _port)\
{                                               \
   TYPE _ret;                                   \
   __asm__ volatile (                           \
      "in" #ASM_TYPE_SFX " %1, %0"              \
      :"=a"(_ret)                               \
      :"Nd"(_port)                              \
      :"memory"                                 \
   );                                           \
   return _ret;                                 \
}                                               \
static __inline__ void outport##ASM_TYPE_SFX(   \
   unsigned short _port,                        \
   TYPE           _val)                         \
{                                               \
   __asm__ volatile (                           \
      "out" #ASM_TYPE_SFX " %0, %1"             \
      :                                         \
      :"a"(_val), "Nd"(_port)                   \
      :"memory"                                 \
   );                                           \
}                                               \
static __inline__ void outports##ASM_TYPE_SFX(  \
   void*          _mem,                         \
   unsigned       _count,                       \
   unsigned short _port   )                     \
{                                               \
   __asm__ volatile (                           \
      "rep outs" #ASM_TYPE_SFX                  \
      :                                         \
      :"S"(_mem),"c"(_count),"d"(_port)         \
      :"esi","edi","ecx","memory"               \
    );                                          \
}                                               \
static __inline__ void inports##ASM_TYPE_SFX(   \
   void*          _mem,                         \
   unsigned       _count,                       \
   unsigned short _port   )                     \
{                                               \
   __asm__ volatile (                           \
      "rep ins" #ASM_TYPE_SFX                   \
      :                                         \
      :"S"(_mem),"c"(_count),"d"(_port)         \
      :"esi","ecx","edi","memory"               \
   );                                           \
}

MAKE_OPS(b, unsigned char);
MAKE_OPS(w, unsigned short);
MAKE_OPS(l, unsigned int);


#undef MAKE_OPS

#endif /* PC_H */
