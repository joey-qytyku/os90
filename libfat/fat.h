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
        /*  Don't use, it means nothing. */
            unsigned char drive, reserved2;
        /*  Extended boot signature. Set to 0x29 iff the next two are valid */
            unsigned char boot_sig;
        /*  Serial number. Allows detecting disk in the wrong drive problems
            but OS/90 cannot do that. */
            unsigned char serial[4];
        /*  Fully captialized name, space padded. */
            unsigned char label[11];
        /*  Filesystem type but we aren't supposed to use it at all. */
            char fstype[8];
        }fat1x;

        struct {
        /*  Sectors in one file allocation table for FAT32 only. */
            unsigned sectors_in_fat_32;
        /*  Bits    0-3: index to FAT currently in use if not mirroring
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
        /*  Sector of the FSINFO structure in the reserved region.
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
/*  If name[0] == 0: then it is a free entry and all subsequent ones also are.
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
    */
    unsigned char name[11];

    #define ATR_RDONLY 1U /* Read only */
    #define ATR_HIDDEN 2U /* Similar to system */
    #define ATR_SYSTEM 4U /* Some interfaces hide unless requested */
    #define ATR_VOL_ID 8U /* Only legal in root */
    #define ATTR_ARCHIVE 0x20U /* Set any time a change happens to file */
    unsigned char attr;

    unsigned char reserved; /* Set to zero */

    unsigned char create_tenth;
    unsigned short create_time;
    unsigned short create_date;

    unsigned short access_data;

    unsigned short hi_first_cluster; /* Only for fat32 */
    unsigned short last_write_time;
    unsigned short last_write_date;

    unsigned short first_cluster_lo;
    unsigned file_size;
}__attribute__((packed));

/* I will need a call table definition for the volume.
    Remember that it will be based on sector cache.

    Yes, and local partition offsets!

    Operations should be like this:
    char* data = bd_load_wb(0, 10);

    It should have "loading" as an operation, which is like reading but allows
    subsequent writes to cache that may be flushed later (delayed write or
    eviction.)

    Every operation will be on the cache, since it represents all storage
    that can be read or written.
    */
struct fat_context {
    int fs_error;
    char fat_type;
};
xs


