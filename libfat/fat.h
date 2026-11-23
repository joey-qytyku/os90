#ifndef LIBVFAT_H
#define LIBVFAT_H

#ifdef LIBVFAT_WANT_STATIC_DEFS
   #define FAT_STATIC static
#else
   #define FAT_STATIC
#endif

struct biopb {
/*  Starts with EB, some systems check it. */
    char jmp[3];
    unsigned char oemname[8];
/*  Almost always 512 bytes, DOS only understands 512 */
    unsigned short bytes_per_sector;

/*  Power of 2 as a count, for example 4 if cluster-size =   */
    unsigned char sectors_per_cluster;

/*  Number of reserved sectors. Not allowed to be zero and includes
    all sectors starting with the first. Often used to align partitions. */
    unsigned short n_reserved_sectors;

/*  Number of file allocation tables. <TODO DOCUMENT> */
    unsigned char n_fats;

/*  Number of root directory entries or 0 for FAT32 */
    unsigned short root_dents;

/*  A 16-bit count of sectors on the drive. Valid for FAT12 and FAT16
    but they can use the 32-bit count and set this to zero if needed.*/
    unsigned short sectors_on_vol;

/*  F0 for removable media, F8 for fixed. This can be used by the OS to
    determine cache policy. */
    unsigned char media_byte;

/*  Size of the FAT in sectors, always zero for FAT32. */
    unsigned short sectors_in_fat_16;

/*  Sectors per track for CHS. */
    unsigned short spt;

/*  Number of heads for CHS addressing. */
    unsigned short heads;

/*  Number of hidden sectors preceding this one. This seems useless because
    it is already known. Zero on unpartitioned media (floppy disks) */
    unsigned hidden_sectors;

/*  Total sectors on the volume. Is this for the entire drive? */
    unsigned total_sectors;

    char padding[4];
    char reserved;

/*  What follows after is different between FAT32 or FAT1[26]
    This is called the extended BPB but it is required. Offset is 36
    which is 4-byte aligned. */
   union {
      struct {
      /* Don't use, it means nothing. */
         unsigned char drive, reserved2;
      /* Extended boot signature. Set to 0x29 iff the next two are valid */
         unsigned char boot_sig;
      /* Serial number. Allows detecting disk in the wrong drive problems
         but OS/90 cannot do that. */
         unsigned char serial[4];
      /* Fully captialized name, space padded. */
         unsigned char label[11];
      /* Filesystem type but we aren't supposed to use it at all. */
         char fstype[8];
      }fat1x;

      struct {
      /* Sectors in one file allocation table for FAT32 only. */
         unsigned sectors_in_fat_32;
      /* Bits    0-3: index to FAT currently in use if not mirroring
                 4-6: reserved
                 7  : 0 if mirrored at runtime, 1 if not mirrored
         The FAT copies are sometimes mirrored. The idea is that an
         unrecoverable drive fault (permanent bad block, etc.) can be done
         on a mirror FAT while keeping at least one other FAT completely
         intact. OS/90 respects this flag for FAT32 volumes. */
         unsigned short ext_flags;

      /*  Filesystem version, don't use */
         unsigned short fsver;
      /*  Cluster of the root directory. */
         unsigned root_cluster;
      /* Sector of the FSINFO structure in the reserved region.
         Usually it follows directly after the boot sector. It is not
         used since the spec seems to be unclear on whether it usually is
         at sector 1 or always is. Additionally, the information is called
         advisory and still has to be validated, so it is basically useless.

         OS/90 always caches the count of free sectors and never updates
         this field. */
         unsigned short fsinfo_sector;
      /*  Sector of the backup sector */
         unsigned short backup_boot_rec_sector;
         char reserved[12];
         char drive_num_dontuse, reserved;

         /* Rest is the same, but the offsets are not. */
         unsigned char boot_sig;
         unsigned char serial[4];
      /*  Fully captialized name, space padded. */
         unsigned char label[11];
      }fat32;
   }fs;
}__attribute__(__packed__);

/* A valid directory can be no longer than 65536 entries, which can include
    .. and . */

struct dent {
/* If name[0] == 0: then it is a free entry and all subsequent ones also are.
   OS/90 keeps dents contiguous but any free ones in slack space must be
   initialized in this way.

   "." and ".." are self-reference and parent respectively, and come exactly
   in that order.

   name[0] == 0xE5: free but not necessarily followed by more free entries.

   Names cannot start or end with space, short or long.

   The following bytes are not allowed:
   0x22, 0x2A, 0x2B, 0x2C, 0x2E, 0x2F, 0x3A, 0x3B,
   0x3C, 0x3D, 0x3E, 0x3F, 0x5B, 0x5C, 0x5D, 0x7C
   + anything less than 0x20 except 0x5 which is an alternative single free
   entry flag but for Kanji encodings that already use 0xE5.

   Why would I support Kanji? I doubt 8 chars is even enough to do anything.
   These computers were usually not even PC compatible. */
   unsigned char name[11];

   #define ATR_RDONLY 1U /* Read only */
   #define ATR_HIDDEN 2U /* Similar to system */
   #define ATR_SYSTEM 4U /* Some interfaces hide unless requested */
   #define ATR_VOL_ID 8U /* Only legal in root */
   #define ATR_ARCHIVE 0x20U /* Set any time a change happens to file */
   unsigned char attr;

   unsigned char reserved; /* Set to zero */

   unsigned char  create_tenth;
   unsigned short create_time;
   unsigned short create_date;

   unsigned short access_data;

   unsigned short hi_first_cluster; /* Only for fat32 */
   unsigned short last_write_time;
   unsigned short last_write_date;

   unsigned short first_cluster_lo;
   unsigned file_size;
}__attribute__((packed));

struct fat_context {
   int fs_error; /* needed? */
   char fat_type;

   unsigned fscache_sectors;
   unsigned dscache_sectors;
   unsigned pcache_entries;
};

/* This function checks if a character is allowed in a short name. This is
   only for the operating system interface. Things like .. and . are
   prohibited because they would collide with the reserved entries.
   Dots in general are prohibited, this is only for characters that make up
   the name excluding the dot in the extension.

   This will allow lower-cased letters, because they are casemapped.

   Returns the capitalized character if allowed, otherwise returns zero.
*/
static char permit_sfn_char(char c)
{
   char r;
   switch (c)
   default:
      if (c < 0x20)
      case 0x22:
      case 0x2A:
      case 0x2B;
      case 0x2C:
      case 0x2E:
      case 0x2F:
      case 0x3A:
      case 0x3B:
      case 0x3C:
      case 0x3D:
      case 0x3E;
      case 0x3F:
      case 0x5B:
      case 0x5C:
      case 0x5D:
      case 0x7C:
         r = 0;
      else if (c >= 'a' && c <= 'z')
         r = c | (1U<<6);
      else
         r = 1;
   return r;
}

/* LFN follows the same rules as short names, but the following are allowed:
      +,;=[]
*/
FAT_STATIC char permit_lfn_char(char c)
{
   switch (c)
   default:
      if (permit_sfn_char(c))
      case '+':
      case ',':
      case ';':
      case '=':
      case '[':
      case ']':
         return c;
      else
         return 0;
}

/* Converts ucs2 to codepage 437 or the other way.
   It iterates through a table. Extremely slow.

   FLAG: I can add very simple optimizations.
   */
FAT_STATIC int transcode_ucs2(unsigned short* ucs2, char cp437, int encode)
{
   /* https://columbia.edu/kermit/ucs2.html */
   struct {
      unsigned char dos;
      unsigned short ucs[2];
   } codes[] = {
      {0x7F, 0x2302},
      {0x80, 0x00C7},
      {0x81, 0x00FC},
      {0x82, 0x00E9},
      {0x83, 0x00E2},
      {0x84, 0x00E4},
      {0x85, 0x00E0},
      {0x86, 0x00E5},
      {0x87, 0x00E7},
      {0x88, 0x00EA},
      {0x89, 0x00EB},
      {0x8A, 0x00E8},
      {0x8B, 0x00EF},
      {0x8C, 0x00EE},
      {0x8D, 0x00EC},
      {0x8E, 0x00C4},
      {0x8F, 0x00C5},
      {0x90, 0x00C9},
      {0x91, 0x00E6},
      {0x92, 0x00C6},
      {0x93, 0x00F4},
      {0x94, 0x00F6},
      {0x95, 0x00F2},
      {0x96, 0x00FB},
      {0x97, 0x00F9},
      {0x98, 0x00FF},
      {0x99, 0x00D6},
      {0x9A, 0x00DC},
      {0x9B, 0x00A2},
      {0x9C, 0x00A3},
      {0x9D, 0x00A5},
      {0x9E, 0x20A7},
      {0x9F, 0x0192},
      {0xA0, 0x00E1},
      {0xA1, 0x00ED},
      {0xA2, 0x00F3},
      {0xA3, 0x00FA},
      {0xA4, 0x00F1},
      {0xA5, 0x00D1},
      {0xA6, 0x00AA},
      {0xA7, 0x00BA},
      {0xA8, 0x00BF},
      {0xA9, 0x2310},
      {0xAA, 0x00AC},
      {0xAB, 0x00BD},
      {0xAC, 0x00BC},
      {0xAD, 0x00A1},
      {0xAE, 0x00AB},
      {0xAF, 0x00BB},
      {0xB0, 0x2591},
      {0xB1, 0x2592},
      {0xB2, 0x2593},
      {0xB3, 0x2502},
      {0xB4, 0x2524},
      {0xB5, 0x2561},
      {0xB6, 0x2562},
      {0xB7, 0x2556},
      {0xB8, 0x2555},
      {0xB9, 0x2563},
      {0xBA, 0x2551},
      {0xBB, 0x2557},
      {0xBC, 0x255D},
      {0xBD, 0x255C},
      {0xBE, 0x255B},
      {0xBF, 0x2510},
      {0xC0, 0x2514},
      {0xC1, 0x2534},
      {0xC2, 0x252C},
      {0xC3, 0x251C},
      {0xC4, 0x2500},
      {0xC5, 0x253C},
      {0xC6, 0x255E},
      {0xC7, 0x255F},
      {0xC8, 0x255A},
      {0xC9, 0x2554},
      {0xCA, 0x2569},
      {0xCB, 0x2566},
      {0xCC, 0x2560},
      {0xCD, 0x2550},
      {0xCE, 0x256C},
      {0xCF, 0x2567},
      {0xD0, 0x2568},
      {0xD1, 0x2564},
      {0xD2, 0x2565},
      {0xD3, 0x2559},
      {0xD4, 0x2558},
      {0xD5, 0x2552},
      {0xD6, 0x2553},
      {0xD7, 0x256B},
      {0xD8, 0x256A},
      {0xD9, 0x2518},
      {0xDA, 0x250C},
      {0xDB, 0x2588},
      {0xDC, 0x2584},
      {0xDD, 0x258C},
      {0xDE, 0x2590},
      {0xDF, 0x2567},
      {0xE0, 0x03B1},
      {0xE1, 0x00DF},
      {0xE2, 0x0393},
      {0xE3, 0x03C0},
      {0xE4, 0x03A3},
      {0xE5, 0x03C3},
      {0xE6, 0x00B5},
      {0xE7, 0x03C4},
      {0xE8, 0x03A6},
      {0xE9, 0x0398},
      {0xEA, 0x03A9},
      {0xEB, 0x03B4},
      {0xEC, 0x221E},
      {0xED, 0x03C6},
      {0xEE, 0x03B5},
      {0xEF, 0x2229},
      {0xF0, 0x2261},
      {0xF1, 0x00B1},
      {0xF2, 0x2265},
      {0xF3, 0x2264},
      {0xF4, 0x2320},
      {0xF5, 0x2321},
      {0xF6, 0x00F7},
      {0xF7, 0x2248},
      {0xF8, 0x00B0},
      {0xF9, 0x2219},
      {0xFA, 0x00B7},
      {0xFB, 0x221A},
      {0xFC, 0x207F},
      {0xFD, 0x00B2},
      {0xFE, 0x25A0},
      /* 0xFF is sometimes used as a non-breaking space in text editors.
         Technically, it is allowed in FAT names. */
      {0xFF, 0x00A0}
   };
   int i;
   if (encode) {
      for (i = 0; i < 256; i++)
         if (*cp437 == codes[i].dos)
            *ucs2 = codes[i].ucs2;
   }
   else {
      for (i = 0; i < 256; i++)
         if (*ucs2 == codes[i].ucs2)
            *cp437 = codes[i].dos;
   }
}

/* Generates the short name without the numeric tail.
   The rules are:
   - Remove all dots but the last dot.
   - Lower case become upper case (above 127 doesn't matter)
   - Spaces are trimmed
   - Extension is truncated and treated as any other character.
   - Unrecognized characters are replaced with _
   */
FAT_STATIC int normlfn(char* sn, const char* ln)
{
   /* Can be null */
   const char* last_dot = strrchr(ln, '.');

   /* We can use a goto and handle the extension the same way, but remember
      to keep in mind truncation.*/

}
/* FLAG: I wonder how a file like ".example" would be normalized.
   My guess is it may be ~1.exa. Then it has to increment the ordinal
   number for every collision. Not hard. */




#endif /*LIBVFAT_H*/
