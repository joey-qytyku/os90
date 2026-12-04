/* Copyright 2026 Joey Qytyku */
/* SPDX-License-Identifier: ISC */

/* Development of this tool stalled after I made changes.
   I still have to make some decisions. */

/*
    Seeing that there was no support for section alignment in the executable
    in old versions of binutils, I decided to design my own executable format.
    See the document oxf.md for more details.
*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

/* While technically code with no source shown, it is too trivial to even
   be copyrightable (7 asm instructions or so) and can be easily diassembled.
   The e_lfanew field should be patched to include the OXF header. */
static const unsigned char dos_stub[] = {
    0x4d, 0x5a, 0x3c, 0x00, 0x01, 0x00, 0x00, 0x00,
    0x02, 0x00, 0x02, 0x00, 0xff, 0xff, 0x02, 0x00,
    0x10, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x1e, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x0e, 0x1f, 0xba, 0x0d, 0x00, 0xb4, 0x09, 0xcd,
    0x21, 0xb4, 0x4c, 0xcd, 0x21, 0x57, 0x69, 0x6e,
    0x64, 0x6f, 0x77, 0x73, 0x20, 0x70, 0x72, 0x67,
    0x21, 0x0d, 0x0a, 0x24
};

static const unsigned char magic[] = {0x7F, 'E', 'L', 'F'};

#include "elf.h"

static void emit_section_headers(
    unsigned        shnum,
    unsigned        shstrndx,
    unsigned        shentsize,
    struct elf_sh*  section_headers,
    unsigned*       OUT_buff_real_size
    )
{
    /* Relocation sections must always be converted first.
       The linker script is unable to emit them directly and support for other
       input formats would not work. */

    /*  Why not use retained state? The alternative is to have section headers
        at the end. By that I mean to return a buffer.

        Also, I don't have to emit the locations, just the sizes.
        */

    unsigned i;
    struct elf_sh* sh = section_headers;
    const char* section_names =
        (struct elf_sh)((void*)sh + (shstrndx * shentsize))->sh_off;

    void* oxf_outsb = malloc(256);

    /* First pass, emit the relocations first */
    for (i = 1; i < shnum; i++)
    {
        const size_t name_len = section_names + ;
        /* Throw error if section name is too long */
        if (name_len > 247)
            return NULL;

        /* FLAG: Section name and some other tables must be ignored */

        if (sh->flags & SHT_REL)
        {
        }

        sh = (char*)sh + shentsize;
    }

    /*  */
}



static void convert(void* ef, FILE* outf)
{
    struct elf_hdr elf_hdr = (struct elf_hdr*)ef;

    {
        const char* err_msg =
            memcmp(magic,eh->e_ident,4) ? "Input file is not ELF" :
            elf_hdr.e_type != ET_REL    ? "Input file is not relocatable." :
            elf_hdr.e_shoff == 0        ? "No sections found in file!" : NULL;

        if (err_msg)
        {
            fprintf(stderr, "%s\n", err_msg);
            exit(1);
        }
    }

    /**/
}

int main()
{}
