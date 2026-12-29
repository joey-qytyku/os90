# OS/90 Filesystem and Block Devices

A naive method of implementing 32-bit filesystem access for DOS would be to hook INT 21H calls for open/read/write/seek/close operations and implement them directly. This can work, but it cannot be the only way and is not comprehensive enough. DOS can still access the FS internally. It has variables designed around clusters and code that could use this information in dangerous ways, such as accessing the FS without the PM driver knowing about it.

However, DOS has an obscure way of adding new filesystems by repurposing the internal network redirector functions and modifying the DOS data segment. This method was probably used in the Windows filesystem by `IFSHLP.VXD`. OS/90 uses a VFS in the kernel for this purpose.

## Current Directory Structure

The SDA contains a pointer to the current CDS, but it doesn't contains the CDS itself. There is a CDS structure for each drive and the count is defined by the `LASTDRIVE` directive in CONFIG.SYS.

The DOS data segment uses MCB-like structures to manage configuration-dependent data and the ID 'L' represents the CDS array. Each entry is 88 bytes long.

The CDS array is instanced even though it isn't reported through the regular instancing method.

The CDS flags are set to 0xC080 for all physical block devices that are not affected by join/subst. 0x80 is to make it a "remote drive" and is set by MSCDEX according to RBIL. 0xC000 is to make the block device a network drive and physical, which makes it an IFS-supported drive.

DOS processes all requests with the CDS first, before it uses the DPB which assumes FAT. It never recognizes drives that do not have a CDS structure.

> There is also a CDS copy in the SDA for the current drive that should reflect the boot drive's modified CDS.

## The redirector interface


