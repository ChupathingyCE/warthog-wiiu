/*
WIIU_MEMORY.C

The Xbox's memory window and the memory mapping the platform layer asks for
(include/posix/sys/mman.h), on the Wii U.

The game's data is linked for the Xbox's window at 0x80000000, which an
application cannot have on the Wii U (Cafe OS and Aroma's own mappings are
there). The window is moved (HALO_WINDOW_REBASE, source/cseries/
xbox_address.h): it is taken from the application's heap (MEM2) before
the C library takes the rest of it, at a multiple of its size as the
platform layer asks (port/linux/src/platform.h), and the platform layer is
told where it is (platform_contiguous_base and platform_contiguous_size)
before any constructor runs. 256 MB if the heap has it, else 128 MB, a
development kit's.

Cafe OS gives an application neither page protection nor anonymous
mappings: a mapping asked for inside the window is that part of it (the
platform layer reserves the whole window at start-up, xbox_memory.c), any
other is heap memory; protection always succeeds and changes nothing.
*/

#include <errno.h>
#include <malloc.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include <coreinit/memexpheap.h>
#include <coreinit/memheap.h>
#include <coreinit/memdefaultheap.h>

#include "wiiu_port.h"
#include "sys/mman.h"

/* the platform layer's (port/linux/src/xbox_memory.c) */
extern unsigned long platform_contiguous_base;
extern unsigned long platform_contiguous_size;

/* wut's own start-up, which __preinit_user replaces (wut_preinit.c) */
void __init_wut_sbrk_heap(MEMHeapHandle heap);
void __init_wut_thread(void);
void __init_wut_defaultheap(void);

static void *window;
static unsigned long window_size;
static unsigned long heap_free_before, heap_free_after;
static int window_cleared;
/* MEM2's heap and the block of it the C library's heap is (wut_sbrk.c takes
the largest free block whole: from the first break to its size) */
static MEMHeapHandle mem2_heap;
static uintptr_t c_heap_start, c_heap_size;

void *_sbrk_r(struct _reent *reent, ptrdiff_t increment);

/* a block of size on a multiple of size from the heap, or NULL. The heap's
own alignment is not to be relied on for one this large: the room below
the next multiple is taken by a block of its own first, so that the window
is the next block allocated from the bottom, and given back after. */
static void *window_allocate(MEMHeapHandle heap, unsigned long size)
{
	void *probe = MEMAllocFromExpHeapEx(heap, 0x1000, 0x1000);
	uintptr_t start, aligned;
	void *pad = NULL;
	void *block;

	if (!probe)
		return NULL;
	start = (uintptr_t)probe;
	MEMFreeToExpHeap(heap, probe);
	aligned = (start + size - 1) & ~(uintptr_t)(size - 1);
	if (aligned > start)
	{
		pad = MEMAllocFromExpHeapEx(heap, (uint32_t)(aligned - start), 4);
		if (!pad)
			return NULL;
	}
	block = MEMAllocFromExpHeapEx(heap, size, 0x1000);
	if (pad)
		MEMFreeToExpHeap(heap, pad);
	if (block && ((uintptr_t)block & (size - 1)))
	{
		MEMFreeToExpHeap(heap, block);
		block = NULL;
	}
	return block;
}

/* Before the C library's start: the window first, then wut's own steps,
which give the C library's heap the rest of MEM2. */
void __preinit_user(MEMHeapHandle *mem1, MEMHeapHandle *foreground, MEMHeapHandle *mem2)
{
	static const unsigned long sizes[] = { 0x10000000UL, 0x08000000UL };
	unsigned int index;

	(void)mem1;
	(void)foreground;
	heap_free_before = MEMGetAllocatableSizeForExpHeapEx(*mem2, 4);
	for (index = 0; index < sizeof(sizes) / sizeof(sizes[0]) && !window; index++)
	{
		window = window_allocate(*mem2, sizes[index]);
		if (window)
			window_size = sizes[index];
	}
	if (window)
	{
		platform_contiguous_base = (unsigned long)(uintptr_t)window;
		platform_contiguous_size = window_size;
	}
	heap_free_after = MEMGetAllocatableSizeForExpHeapEx(*mem2, 4);
	mem2_heap = *mem2;
	__init_wut_sbrk_heap(*mem2);
	c_heap_start = (uintptr_t)_sbrk_r(NULL, 0);
	c_heap_size = heap_free_after;
	__init_wut_thread();
	__init_wut_defaultheap();
}

void wiiu_memory_report(void)
{
	if (window)
	{
		wiiu_log("memory: window of %lu MB at %08lx; MEM2 heap %lu MB free before it, %lu MB after", window_size >> 20,
			(unsigned long)(uintptr_t)window, heap_free_before >> 20, heap_free_after >> 20);
	}
	else
	{
		wiiu_log("memory: no room for the window in MEM2 (%lu MB free)", heap_free_before >> 20);
	}
}

/* Memory for the GPU layer's large blocks (textures, the stream buffers):
from what MEM2 has outside the C library's heap first, then from that heap.
The window sits on a multiple of its size, so MEM2 is left in two pieces,
and the C library has only the larger: on a console 415 MB of 628 MB, with
213 MB below the window that nothing used. GX2 reads any of MEM2 (SDL's and
libwhb's GPU memory is MEM2's default heap). 32 MB of the largest
block there are always left for the system's own libraries, which take
theirs from MEM2's default heap as they run. */
#define MEM2_OUTSIDE_RESERVE (32ul * 1024 * 1024)

static int in_c_heap(const void *address)
{
	return !mem2_heap || ((uintptr_t)address >= c_heap_start && (uintptr_t)address - c_heap_start < c_heap_size);
}

void *wiiu_memory_gpu_allocate(unsigned long size, unsigned long alignment)
{
	if (alignment < 4)
		alignment = 4;
	if (!size)
		size = 4;
	if (mem2_heap && size >= 4096 &&
		MEMGetAllocatableSizeForExpHeapEx(mem2_heap, (int)alignment) >= size + MEM2_OUTSIDE_RESERVE)
	{
		void *block = MEMAllocFromExpHeapEx(mem2_heap, size, (int)alignment);

		if (block && !in_c_heap(block))
			return block;
		if (block)
			MEMFreeToExpHeap(mem2_heap, block);
	}
	return memalign(alignment, size);
}

/* (also for the C library's own blocks: free) */
void wiiu_memory_gpu_free(void *block)
{
	if (!block)
		return;
	if (in_c_heap(block))
		free(block);
	else
		MEMFreeToExpHeap(mem2_heap, block);
}

/* The C library's heap, a line: wut gives it the largest block MEM2 has
left after the window (wut_sbrk.c takes it whole), so "taken" can only grow
to "of". In use and free are malloc's own counts of what it has taken. */
void wiiu_memory_heap_log(const char *when)
{
	struct mallinfo info = mallinfo();

	wiiu_log("memory: heap %s: %lu MB in use, %lu MB free inside it, %lu MB taken of %lu MB; MEM2 outside it: %lu MB "
		"free (the largest block %lu MB)", when, (unsigned long)info.uordblks >> 20, (unsigned long)info.fordblks >> 20,
		(unsigned long)info.arena >> 20, heap_free_after >> 20,
		mem2_heap ? (unsigned long)MEMGetTotalFreeSizeForExpHeap(mem2_heap) >> 20 : 0ul,
		mem2_heap ? (unsigned long)MEMGetAllocatableSizeForExpHeapEx(mem2_heap, 4) >> 20 : 0ul);
}

static int inside_window(const void *address, size_t length)
{
	uintptr_t start = (uintptr_t)address;

	return window && start >= (uintptr_t)window && length <= window_size &&
		start - (uintptr_t)window <= window_size - length;
}

void *mmap(void *address, size_t length, int protection, int flags, int descriptor, off_t offset)
{
	void *result;

	(void)protection;
	(void)offset;
	if (descriptor != -1 || !(flags & MAP_ANONYMOUS) || !length)
	{
		errno = EINVAL;
		return MAP_FAILED;
	}
	if (address && (flags & (MAP_FIXED | MAP_FIXED_NOREPLACE)))
	{
		if (!inside_window(address, length))
		{
			errno = ENOMEM;
			return MAP_FAILED;
		}
		/* (anonymous memory is zeros: the window the first time it is
		reserved whole, a part of it when it is mapped again) */
		if (!window_cleared || address != window || length != window_size)
			memset(address, 0, length);
		window_cleared = 1;
		return address;
	}
	result = memalign(0x1000, (length + 0xfff) & ~(size_t)0xfff);
	if (!result)
	{
		errno = ENOMEM;
		return MAP_FAILED;
	}
	memset(result, 0, length);
	return result;
}

int munmap(void *address, size_t length)
{
	if (!inside_window(address, length))
		free(address);
	return 0;
}

int mprotect(void *address, size_t length, int protection)
{
	(void)address;
	(void)length;
	(void)protection;
	return 0;
}

int madvise(void *address, size_t length, int advice)
{
	(void)address;
	(void)length;
	(void)advice;
	return 0;
}
