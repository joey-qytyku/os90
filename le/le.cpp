/* Copyright 2022-2026 Joey Qytyku

   Permission to use, copy, modify, and distribute this software for any
   purpose with or without fee is hereby granted, provided that the above
   copyright notice and this permission notice appear in all copies.

   THE SOFTWARE IS PROVIDED "AS IS" AND THE AUTHOR DISCLAIMS ALL WARRANTIES
   WITH REGARD TO THIS SOFTWARE INCLUDING ALL IMPLIED WARRANTIES OF
   MERCHANTABILITY AND FITNESS. IN NO EVENT SHALL THE AUTHOR BE LIABLE FOR
   ANY SPECIAL, DIRECT, INDIRECT, OR CONSEQUENTIAL DAMAGES OR ANY DAMAGES
   WHATSOEVER RESULTING FROM LOSS OF USE, DATA OR PROFITS, WHETHER IN AN
   ACTION OF CONTRACT, NEGLIGENCE OR OTHER TORTIOUS ACTION, ARISING OUT OF
   OR IN CONNECTION WITH THE USE OR PERFORMANCE OF THIS SOFTWARE. */

/*----------------------------------------------------------------------------*
    The i386-linux emulator of OS/90
   ==================================

   As of writing, I use a Mac as my development machine, and it lacks the
   ability to run 32-bit programs of any kind. I could not find a single
   userspace emulator capable of running 32-bit Linux programs, or any
   IA-32 emulator that could be used for this purpose.

   So as a result, I maintain this emulator. It will not be of use to anyone
   with an x86 Linux or Windows PC.

   The code is C++

   The emulator allocates 4G of memory for the entire address space, but most
   modern operating systems do not immediately allocate it.

 *----------------------------------------------------------------------------*/

#include <iostream>
#include <string.h>
#include <assert.h>

using U32 = unsigned;
using U16 = unsigned short;
using U8  = unsigned char

using I32 = int;
using I16 = short;
using I8  = char


constexpr U32
   EAX = 0,
   ECX = 1,
   EDX = 2,
   EBX = 3,
   ESP = 4,
   EBP = 5,
   ESI = 6,
   EDI = 7,
   E0  = 8; // Implicit zero register, used internally
constexpr U32
   AL = 0,
   CL = 1,
   DL = 2,
   BL = 3,
   AH = 4,
   CH = 5,
   DH = 6,
   BH = 7;

/*
   A pointer that is:
   - Maybe unaligned
   - Is used to type prune
   - Is not null

   IA-32 supports unaligned memory access but C++ considers it UB when done
   through a pointer. This can be used to safely type prune, which otherwise is
   UB if done through pointers to memory defined by an incompatible type.
*/

template <typename T>
class Mu {
   T* ptr;

public:
   Mu(T* p)
   {
      assert(p);
      ptr = p;
   }

   // Create a new one instead
   auto operator=() = delete;

   // Changing this to allow arbitrary type pruning.
   template <typename U = T>
   U ldm()
   {
      assert(ptr)
      U v;
      memcpy(&v, ptr, sizeof(U));
      return v;
   }

   template <typename U = T>
   void stm(U v)
   {
      assert(ptr);
      memcpy(ptr, &v, sizeof(U));
   }

   template <typename U = T>
   U ldm_i(unsigned long i)
   {
      U v;
      assert(ptr)
      memcpy(&v, ptr + i, sizeof(U));
      return v;
   }

   template <typename U = T>
   void stm_i(U v)
   {
      assert(ptr != nullptr);

      memcpy(ptr + i, &v, sizeof(U));
   }
};

struct CPU {
   U32   regs[9] {0,0,0,0,0,0,0,0,0};

   // Mu is required for safe type pruning, since 8-bit access will use the
   // pointers to access the registers.

   U32   eip;
   U32   eflags;
   U8*   mem;  // Pointer to memory, 4G but does not need commit
   bool  opsz; // Operand size prefix

   U8 size_of_ins;

   template <typename T>
   void poke(U32 addr, T value)
   {
      memcpy(addr, &value, sizeof(T));
   }

   template <typename T>
   T peek(U32 addr)
   {
      T value;
      memcpy((void*)&value, (void*)((U8*)mem + addr), 4);
   }

   // template<typename T>
   // Mu<T> get_modrm();

   // Run one instruction
   void step();
};

// The operand size is generally encoded in the opcode using the "size"
// bit which is 8-bit if zero and 32-bit if one. This function gets the
// modrm as a pointer, which can go to a register, or memory addressed by
// a register.
//
// The modrm byte looks like this:
// [MMrrrRRR]
//
// r: optional opcode extension or register operand, not technically part of
//    the modrm byte but position is reserved.
//
// RRR:  The register to use for the addressing mode.
//
// MM:   0 -- Indirect, no displacement
//       1 -- Indirect, 8-bit signed displacement
//       2 -- Indirect, 32-bit signed displacement
//       3 -- Direct use of register
//
//       Modes 0,1,2 use the RRR field value of 5 to indicate the need for
//       an SIB byte which is mandatory. Displacements follow directly after
//       the modrm and/or SIB byte(s).
//
// The SIB byte is as follows:
// [SSiiiBBB]
//
// SS:   Effectively a shift count to apply to the index
// iii:  Index
// BBB:  Base address
//
// ESP cannot be used as an index. This represents an index of zero.
// This encoding occurs in addresses like [esp+8] where the index is unused
// but ESP needs to be the base since modrm can't encode it.
//
// This doesn't only calculate effective adresses because it supports mod=11
// which is actually illegal for LEA (we may want to detect, though)
//
// instruc_width is based on whether the operand size is 8-bit or 32-bit
// if there were no operand size prefix.
//
static char* CPU::get_ea(bool instruc_width, Mu<U8> ins)
{
   const U8 mod = ins.ldm() >> 6, rm = ins.ldm() & 7;

   // DO NOT be confused, this pointers are not simulated memory addresses,
   // but pointers to either registers or memory, as ModR/M implies
   char* base  = nullptr;
   char* index = nullptr;

   // To avoid signed overflow UB, the displacement is read as unsigned.
   U32 disp;
   unsigned scale = 0;

   if (opsz)
   {
      // Offsets are basically all hardcoded in this mode.
      // In 32-bit, they are a bit different due to SIB, but that is just
      // an exception to the rule.
      // Things can be done in a "flat" way with variables.

      // It isn't that simple, because mod=00 uses disp16 instead of BP
      switch (mod)
      {
      case 0: // No displacement
         disp = (I32)ins.ldm_i<I8>(1);
      case 1:
         disp = disp = (I32)ins.ldm_i<I8>(1);
      case 2: // disp16
         disp = disp = (I32)ins.ldm_i<I16>(1);
         break;
      case 3: // reg, it isn't a displacement
         // We return a direct pointer to the register. The rest does not
         // happen.
         disp = 0;
         if (instruc_width)
         {
            // Assumes little endian, so xL comes before xH.
            return (char*)(regs + (rm & 3)) + 2 + (rm >> 2);
         }
         else
         {
            // 32-bit and 16-bit registers are accessed the same way due to
            // endianness assumptions, regardless of the opsize prefix.
            // FLAG: It does actually matter, because we have to access the
            // data for the address calculation!
            // Therefore, it is a better idea to tell it the opsize
            // and the adrsize 
            assert(0);
            return (char*)(regs + rm);
         }
      }
      switch (rm)
      {
      case 0b000:
         break
      }
   }
   else
   {
      switch ()
      {
      case 0:
      case 1:
      case 2:
      case 3:;
      }
   }
}

void CPU::step()
{
   const U8 op {peek<U8>(eip)};
   size_of_ins = 1;

   switch (op)
   {
   case 0x00:
      break;

   case 0x66:
      opsz = true;
      break;

   case 0x90:
      break;
   }
}

int main()
{}