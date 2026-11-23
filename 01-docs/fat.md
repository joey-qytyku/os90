# FAT Library

OS/90 uses libvfat which is a self-contained library that implement access to FAT volumes and caching of all types.

libvfat supports FAT12, FAT16, and FAT32, and LFN extensions with standard name normalization rules.

> 8192 byte bitmap can be allocated in theory to handle very large numbers of collisions. Or, I can find the maximum? Yes, and then I would have to rerun?

## Volume Access

Direct access without cache is provided to volumes by a driver or the host filesystem if running in userspace.

Volumes are assigned an ID that in OS/90 starts from 1.

## Cache

> Developers of modern operating systems should not immitate these methods, since they used fixed allocation and are optimized for very resource-constrained systems.

OS/90 uses separate caches for each part of the filesystem. If they store sectors, they are essentially the same and can even be used in place of each other, but the driver will prefer one over the other for certain FS contents.

- Path cache
    - Maps full paths to directory clusters
    - Many entries long
    - Uses a high-quality hash function
- Directory sector cache (as raw sectors)
- File sector cache
    - 8 way set-associative, LFU replacement
    - Must be at least 8 sectors long, or 4K

The size of each cache is decided at startup and does not change. Changing their size can be done but requires flushing.

> Will I actually have a path cache? I should know the path to every open file.
> The purpose is to speed up changing between directories. But the directory entries are themselves cached.
> Perhaps, but I have to iterate to find things. The path cache is meant to be a sort of table of directory names. Only directories though.

Entries are added to the path cache every time we find a subdirectory and return its cluster. The entire path is constructed, hashed, and the cluster of the subdirectory is stored there.

The directories accessed at higher levels to do this operation are also cached.

> Consider the utility of mapping the cluster to the directory. Parallel hash tables may be useful

> That way I can immediately process a change dir.

## Disk scheduling

OS/90 does not reorder disk requests. LBA does not correlate with the CHS geometry of a drive, so methods like geometric optimization or the escalator method are not useful.

Instead, seeks are avoided by caching separate components in ways that don't interfere. Seeking is slower than reading on old hardware (takes about 30-100 ms) and is still very slow today, so avoiding seeks entirely is more important than the seeks themselves.

## Fast LFN

I can partition the directory like this:

- `.`
- `..`
- LFN entries
- Short entries

I have to validate the correctness of the directory anyway, so it is totally feasible to organize the directories this way.

If I want to add a new LFN entry, I can easily swap-top several short entries, and place the LFN entries where they once were. This is perfectly fine to do, since I have to check the validity of the directory before relying on it.

The only cost is having to reorganize the entire directory, and using out fixed disk cache to avoid memory.

The result is being able to add directory entries at O(1) and not wasting any space whatsoever.
