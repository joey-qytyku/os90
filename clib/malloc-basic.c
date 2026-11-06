/*****************************************************************************
 * Copyright (C) 2026 Joey Qytyku
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions are met:
 *
 * 1. Redistributions of source code must retain the above copyright notice,
 *    this list of conditions and the following disclaimer.
 *
 * 2. Redistributions in binary form must reproduce the above copyright notice,
 *    this list of conditions and the following disclaimer in the documentation
 *    and/or other materials provided with the distribution.
 *
 * 3. Neither the name of the copyright holder nor the names of its
 *    contributors may be used to endorse or promote products derived from this
 *    software without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS”
 * AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
 * ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE
 * LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
 * CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
 * SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
 * INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
 * CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
 * ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
 * POSSIBILITY OF SUCH DAMAGE.
 ******************************************************************************/

#include <stddef.h>
#include <stdlib.h>

/*	OS/90 uses splitting, coalescing, and first fit doubly-linked list-based
	allocation to implement malloc. The implementation is portable except for
	the resize functionality.

	Heaps in OS/90 work similar to the Java Runtime where they have a minimum
	and maximum size. Enough address space is reserved for future use but not
	all of it maps to memory pages. When no more space exists, a resize occurs
	by a factor of about 1.5.

	Each heap header follows this layout:
	o Pointer to previous header
	o Current allocation in AU (includes header fields)
	o Half an AU of sentinel bytes

	The allocation unit size is defined as the size of the first two fields
	of the header times 2. Pointers returned are always aligned by the AU size.

	The terminating sentinel bytes are 4 bytes long and are implicitly counted
	as part of the allocated region.

	Sizes are always rounded to the AU size.
*/

/*	The previous one is always stored by pointer, but the next is stored by
	size, which is is allocation units and includes the header itself.
	So `(char*)hdr + `  */
typedef struct Heap_hdr_t {
	struct Heap_hdr_t* hh_prev;
	struct Heap_hdr_t* hh_next;
	size_t hh_n_au;
}Heap_hdr_t;

#define AUSIZE (sizeof(Heap_hdr_t)*2U)

void InitHeap(void* start_of_heap, unsigned size_of_heap)
{
	Heap_hdr_t hdr = { 0, size_of_heap / AUSIZE };
	memcpy(start_of_heap, &hdr, sizeof(hdr));
}

/*
	n_au: Number of alloc units in the data, sentinel bytes not included
	because remember, they can always be optional!
*/
void* Malloc(Heap_hdr_t* first, unsigned n_au)
{

	if (first.hh_n_au >= n_au + 1)
	{
		first->hh_n_au = n_au + 1;
	}
}

void Free(void* addr)
{}

/*
	Does storing only the size actually handle the free spaces?
	Like can I have blocks which are entirely free?

	There are other considerations as well. For example, realloc, which can
	create new blocks that may need to merge with the next (fairly simple).

	That isn't the issue.

	I do have to memorize the size actually requested or the real size so that
	sentinel bytes can be validated correctly.


*/
