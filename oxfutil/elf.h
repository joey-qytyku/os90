#ifndef _ELF_H
#define _ELF_H

struct elf_hdr {
    /* These are all indices to e_ident */
    #define EI_MAG0 0
    #define EI_MAG1 1
    #define EI_MAG2 2
    #define EI_MAG3 3
    #define EI_CLASS 4
    #define EI_DATA 5
    #define EI_VERSION 6
    #define EI_PAD 7
    #define EI_NIDENT 16
    unsigned char   e_ident[EI_NIDENT];

    #define ET_NONE 0U
    #define ET_REL  1U /* Relocatable */
    #define ET_EXEC 2U /* Executable */
    #define ET_DYN  3U /* Dynamic library */
    #define ET_CORE 4U /* Core dump */
    #define	ET_NUM  5U /* Total supported */
    unsigned short  e_type;

    #define EM_386  3U
    unsigned short  e_machine;

    /* There is just one version, they never used this for anything */
    #define EV_CURRENT 1U
    unsigned e_version;

    /* Virtual address where execution starts */
    unsigned e_entry;

    /* Zero or the program header table. DLL and EXE must have one. */
    unsigned e_phoff;

    /*  Section header offset or zero if there are none (invalid)
        The section headers are always contiguous in the file. */
    unsigned e_shoff;

    /* Only m68k ever uses this, probably for 24/32-bit addressing */
    unsigned e_flags;

    /* Size of the header. Should be used instead of this structure's size */
    unsigned short e_ehsize;

    /* Program header entry size, each entry is this size */
    unsigned short e_phentsize;

    /* Number of program header entries */
    unsigned short e_phnum;

    /* Size of one section header */
    unsigned short e_shentsize;

    /* Number of sections in the file */
    unsigned short e_shnum;

    /*  Section index of the table of section name strings.
        All section names go there. */
    unsigned short e_shstrndx;
};

#define SHN_UNDEF 0U
#define SHN_LORESERVE 0xFF00U
#define SHN_LOPROC 0xFF00U
#define SHN_HIPROC 0xFF1FU
#define SHN_ABS 0xFFF1U
#define SHN_COMMON 0xFFF2U
#define SHN_HIRESERVE 0xFFFFU

/*  The null entry has the type zero. It is always the first SH. */
#define SHT_NULL 0

/*  The section has data stored in the file. Doesn't mean it is allocated
    and part of the executing image. Note that other sections may end up
    being allocated if they are referenced by an allocated section
    even if they are not progbits. */
#define SHT_PROGBITS 1


#define SECTION_0 { 0, SHT_NULL, 0, 0, 0, 0, SHN_UNDEF, 0, 0, 0 }

struct elf_sh {
/*  Byte index to the section header string table, C string */
    unsigned sh_name;

    /*
        In ELF, strtab and symtabs match with the section.
    */

    #define SHT_SYMTAB 2U /* Symbol table */
    #define SHT_STRTAB 3U /* String table */
    #define SHT_RELA 4U /* Relocation with 32-bit addend */
    #define SHT_NOTE 7U /* The .note section */
    #define SHT_NOBITS 8U /* Does not have data in-file; for example: .bss */
    #define SHT_REL 9U /* Relocations with no addend */
    /* SysV definitions are not used/ */

    unsigned sh_type;

    #define SHF_WRITE 0x1U      /* The section data is writeable */
    #define SHF_ALLOC 0x2U      /* Allocated,  */
    #define SHF_EXECINSTR 0x4U  /* Executable */
    unsigned sh_flags;

/*  The spec implies that this field being zero means it is not in the image,
    but ELF absolutely allows sections to be at address zero.
    OS/90 has a single address space and cannot guarantee virtual addresses.
    In fact, it does not even guarantee where sections are in virtual memory
    with respect to each other. */
    unsigned sh_addr;

/*  File offset of the raw section data. */
    unsigned sh_offset;

/*  Size of section */
    unsigned sh_size;

/*  The meaning of sh_link is dependent on the section header type.
    We won't be using the SysV conventions. Only relevant

    Here is an excerpt from the standard:
    ------------|------------------------------|--------------------------------
     sh_type    | sh_link                      | sh_info
    ------------|------------------------------|--------------------------------
    SHT_DYNAMIC | The section header index     |
                | of the string table used by  | 0
                | entries in the section.      |
    ------------|------------------------------|--------------------------------
    SHT_HASH    | The section header index     |
                | of the symbol table to       | 0
                | which the hash table         |
                | applies.                     |
    ------------|------------------------------|--------------------------------
    SHT_REL     | The section header index of  | The section header index
    SHT_RELA    | the associated symbol table. | of the section to which the
                |                              | relocation applies.
    ------------|------------------------------|--------------------------------
    SHT_SYMTAB  | The section header index of  | One greater than the symbol
    SHT_DYNSYM  | the associated string table. | table index of the last local
                |                              | symbol (binding STB_LOCAL).
    ------------'------------------------------'--------------------------------
*/

    unsigned sh_link;
    unsigned sh_info;

/*  0 or 1: No alignment constraints
    x^2   : Power of two aligned
    OS/90 only supports alignments no more than 4096. */
    unsigned sh_addralign;

/*  Sections that have data members of a fixed size use this to
    express that size. For example, relocation tables or the
    symbol table. This must be used instead of the sizeof operator. */
    unsigned sh_entsize;
};

/******************************************************************************
    OS/90 Dynamic linking
 ******************************************************************************
    All modules, whether executables or libraries, are object files that are
    allowed to export symbols and have undefined references that are resolved
    at load time. They are of the type ET_REL.

    Any symbol that is "imported" is resolved by looking at the libraries
    an object file depends on and applying the relocation.
*/

#endif /*_ELF_H*/
