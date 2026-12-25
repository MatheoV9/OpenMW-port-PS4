// Adapted from alechurri/Shipwright ps4; see THIRD_PARTY.md.
// PS4: give the C heap its own big block of memory.
//
// The C library (musl) gets all of its heap from anonymous mmap() calls. On PS4 those are served
// from the application's "flexible memory", a pool of only ~255 MiB that Piglet also keeps its
// textures in. mmap()/munmap() are therefore replaced here: anonymous read/write mappings are
// carved out of one arena, everything else is forwarded to the kernel.
//
// The arena comes from, in order of preference:
//  1. system flexible memory (a separate pool this kind of application may map, the same thing
//     the Super Mario 64 port does), which leaves all of the direct memory to Piglet;
//  2. direct memory, of which the application only has 768 MiB in total.

#ifdef __PS4__

#include <errno.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/types.h>

#include <orbis/libkernel.h>

#define PS4_PAGE_SIZE 0x4000ULL
#define PS4_ARENA_ALIGN 0x200000ULL
#define PS4_SYSTEM_ARENA_SIZE (1024ULL * 1024 * 1024)
#define PS4_MAP_FIXED 0x10

// Not (properly) declared by the OpenOrbis headers.
int32_t Ps4Heap_MapNamedSystemFlexibleMemory(void** address, size_t length, int32_t protection, int32_t flags,
                                             const char* name) __asm__("sceKernelMapNamedSystemFlexibleMemory");
int32_t Ps4Heap_AvailableDirect(off_t start, off_t end, size_t align, off_t* at, size_t* size) __asm__("sceKernelAvailableDirectMemorySize");
// Leaves the rest of the direct memory to Piglet (video memory) and the system libraries.
#define PS4_ARENA_MAX_SIZE (1024ULL * 1024 * 1024)
#define PS4_ARENA_MIN_SIZE (256ULL * 1024 * 1024)
// Allocations of at least this many pages (1 MiB) are placed top-down.
#define PS4_LARGE_PAGES 64

static uint8_t* sArenaBase = NULL;
static size_t sArenaPages = 0;
// One byte per page: 0 = free, 1 = in use. Lives in the first pages of the arena itself.
static uint8_t* sPageMap = NULL;
static size_t sHeapEnd, sTopHint;
static size_t sPagesInUse = 0;
static size_t sPagesInUsePeak = 0;
static int sInitDone = 0;
// 0 = none, 1 = system flexible memory, 2 = direct memory
static int sArenaKind = 0;
static volatile int sLock = 0;

static void Ps4Heap_Lock(void) {
    while (__sync_lock_test_and_set(&sLock, 1)) {
        while (sLock) {
            __builtin_ia32_pause();
        }
    }
}

static void Ps4Heap_Unlock(void) {
    __sync_lock_release(&sLock);
}

static void Ps4Heap_Init(void) {
    sInitDone = 1;

    const size_t directMemorySize = sceKernelGetDirectMemorySize();
    size_t size = PS4_SYSTEM_ARENA_SIZE;

    {
        void* address = NULL;
        if (sceKernelReserveVirtualRange(&address, size, 0, PS4_PAGE_SIZE) == 0 && address != NULL) {
            if (Ps4Heap_MapNamedSystemFlexibleMemory(&address, size, ORBIS_KERNEL_PROT_CPU_RW, PS4_MAP_FIXED,
                                                     "MXV9 heap") == 0) {
                sArenaBase = (uint8_t*)address;
                sArenaKind = 1;
            } else {
                sceKernelMunmap(address, size);
            }
        }
    }

    if (sArenaBase == NULL) {
        size = PS4_ARENA_MAX_SIZE;
    }

    while (sArenaBase == NULL && size >= PS4_ARENA_MIN_SIZE) {
        off_t physicalAddress = 0;
        // Prefer the top of the physical range: Piglet and the system libraries allocate from the
        // bottom and some of them are picky about where their memory sits.
        int32_t allocated = -1;
        if (directMemorySize > size) {
            allocated = sceKernelAllocateDirectMemory((off_t)(directMemorySize - size), (off_t)directMemorySize, size,
                                                      PS4_ARENA_ALIGN, ORBIS_KERNEL_WB_ONION, &physicalAddress);
        }
        if (allocated != 0) {
            allocated = sceKernelAllocateDirectMemory(0, (off_t)directMemorySize, size, PS4_ARENA_ALIGN,
                                                      ORBIS_KERNEL_WB_ONION, &physicalAddress);
        }
        if (allocated == 0) {
            void* address = NULL;
            if (sceKernelMapDirectMemory(&address, size, ORBIS_KERNEL_PROT_CPU_RW, 0, physicalAddress,
                                         PS4_ARENA_ALIGN) == 0) {
                sArenaBase = (uint8_t*)address;
                sArenaKind = 2;
                break;
            }
            sceKernelReleaseDirectMemory(physicalAddress, size);
        }
        size /= 2;
    }

    if (sArenaBase == NULL) {
        return;
    }

    sArenaPages = size / PS4_PAGE_SIZE;
    const size_t mapPages = (sArenaPages + PS4_PAGE_SIZE - 1) / PS4_PAGE_SIZE;
    sPageMap = sArenaBase;
    memset(sPageMap, 0, mapPages * PS4_PAGE_SIZE);
    memset(sPageMap, 1, mapPages);
    sHeapEnd = mapPages;
    sTopHint = sArenaPages;
    sPagesInUse = mapPages;
    sPagesInUsePeak = mapPages;
}

// Extra arenas (MXV9): big mods can need more than the first gigabyte. They are only created when it is full, so
// nothing changes for a normal game. Each one is a simple first-fit map.
#define PS4_EXTRA_ARENAS 6
#define PS4_EXTRA_SIZE (256ULL * 1024 * 1024)
static struct {
    uint8_t* base;
    uint8_t* map;
    size_t pages, hint;
} sExtra[PS4_EXTRA_ARENAS];
static int sExtraCount = 0, sExtraFailed = 0;
static size_t sExtraPages = 0;

static void* Ps4Heap_ExtraIn(int a, size_t pages) {
    size_t run = 0;
    for (int pass = 0; pass < 2; pass++) {
        run = 0;
        for (size_t i = pass ? 0 : sExtra[a].hint; i < sExtra[a].pages; i++) {
            if (sExtra[a].map[i]) {
                run = 0;
            } else if (++run == pages) {
                const size_t first = i + 1 - pages;
                memset(sExtra[a].map + first, 1, pages);
                sExtra[a].hint = i + 1;
                sPagesInUse += pages;
                if (sPagesInUse > sPagesInUsePeak) {
                    sPagesInUsePeak = sPagesInUse;
                }
                return sExtra[a].base + first * PS4_PAGE_SIZE;
            }
        }
    }
    return NULL;
}

// Called with the lock held.
static void* Ps4Heap_Extra(size_t pages) {
    for (int a = 0; a < sExtraCount; a++) {
        void* p = Ps4Heap_ExtraIn(a, pages);
        if (p != NULL) {
            return p;
        }
    }
    if (sExtraCount == PS4_EXTRA_ARENAS || sExtraFailed || sArenaKind == 0) {
        return NULL;
    }
    size_t size = PS4_EXTRA_SIZE;
    while (size < (pages + 1) * PS4_PAGE_SIZE) {
        size *= 2;
    }
    void* address = NULL;
    int ok = 0;
    if (sceKernelReserveVirtualRange(&address, size, 0, PS4_PAGE_SIZE) == 0 && address != NULL) {
        ok = Ps4Heap_MapNamedSystemFlexibleMemory(&address, size, ORBIS_KERNEL_PROT_CPU_RW, PS4_MAP_FIXED, "MXV9 heap 2") == 0;
        if (!ok) {
            sceKernelMunmap(address, size);
        }
    }
    if (!ok) {
        // Direct memory, but only if plenty is left for the video memory.
        off_t physical = 0, start = 0;
        size_t left = 0;
        const off_t end = (off_t)sceKernelGetDirectMemorySize();
        if (Ps4Heap_AvailableDirect(0, end, PS4_ARENA_ALIGN, &start, &left) == 0 && left > size + (384ULL << 20) &&
            sceKernelAllocateDirectMemory(0, end, size, PS4_ARENA_ALIGN, ORBIS_KERNEL_WB_ONION, &physical) == 0) {
            address = NULL;
            ok = sceKernelMapDirectMemory(&address, size, ORBIS_KERNEL_PROT_CPU_RW, 0, physical, PS4_ARENA_ALIGN) == 0;
            if (!ok) {
                sceKernelReleaseDirectMemory(physical, size);
            }
        }
    }
    if (!ok) {
        sExtraFailed = 1;
        return NULL;
    }
    const int a = sExtraCount;
    sExtra[a].base = (uint8_t*)address;
    sExtra[a].map = (uint8_t*)address;
    sExtra[a].pages = size / PS4_PAGE_SIZE;
    const size_t mapPages = (sExtra[a].pages + PS4_PAGE_SIZE - 1) / PS4_PAGE_SIZE;
    memset(address, 0, mapPages * PS4_PAGE_SIZE);
    memset(address, 1, mapPages);
    sExtra[a].hint = mapPages;
    sExtraPages += sExtra[a].pages;
    sExtraCount++;
    return Ps4Heap_ExtraIn(a, pages);
}

static int Ps4Heap_ExtraFind(const void* address) {
    for (int a = 0; a < sExtraCount; a++) {
        if ((const uint8_t*)address >= sExtra[a].base && (const uint8_t*)address < sExtra[a].base + sExtra[a].pages * PS4_PAGE_SIZE) {
            return a;
        }
    }
    return -1;
}

static void* Ps4Heap_Alloc(size_t length, int forHeap) {
    const size_t pages = (length + PS4_PAGE_SIZE - 1) / PS4_PAGE_SIZE;
    void* result = NULL;

    Ps4Heap_Lock();

    if (!sInitDone) {
        Ps4Heap_Init();
    }

    if (sArenaBase != NULL && pages != 0 && pages <= sArenaPages) {
        size_t first = (size_t)-1;

        if (forHeap) {
            // The malloc heap grows from the bottom, if possible right after its last piece: musl then joins both and
            // the free space inside it never gets chopped up.
            size_t run = 0;
            for (size_t i = sHeapEnd; i < sArenaPages && i < sHeapEnd + pages; i++) {
                run += sPageMap[i] == 0;
            }
            if (run == pages) {
                first = sHeapEnd;
            } else {
                run = 0;
                for (size_t i = 0; i < sArenaPages; i++) {
                    if (sPageMap[i] != 0) {
                        run = 0;
                    } else if (++run == pages) {
                        first = i + 1 - pages;
                        break;
                    }
                }
            }
            if (first != (size_t)-1) {
                sHeapEnd = first + pages;
            }
        } else {
            // Everything else (textures, archives, big arrays) comes from the top, away from the heap.
            size_t run = 0;
            while (sTopHint > 0 && sPageMap[sTopHint - 1] != 0) {
                sTopHint--;
            }
            for (size_t i = sTopHint; i-- > 0;) {
                if (sPageMap[i] != 0) {
                    run = 0;
                    while (i >= 8 && *(const uint64_t*)(const void*)(sPageMap + i - 8) == 0x0101010101010101ULL) {
                        i -= 8;
                    }
                    continue;
                }
                if (++run == pages) {
                    first = i;
                    break;
                }
            }
        }

        if (first != (size_t)-1) {
            memset(sPageMap + first, 1, pages);
            sPagesInUse += pages;
            if (sPagesInUse > sPagesInUsePeak) {
                sPagesInUsePeak = sPagesInUse;
            }
            result = sArenaBase + first * PS4_PAGE_SIZE;
        }
    }
    if (result == NULL && pages != 0) {
        result = Ps4Heap_Extra(pages);
    }

    Ps4Heap_Unlock();

    if (result != NULL) {
        // Anonymous mappings are guaranteed to read back as zero (calloc relies on it).
        memset(result, 0, pages * PS4_PAGE_SIZE);
    }

    return result;
}

static int Ps4Heap_Contains(const void* address) {
    return sArenaBase != NULL && (const uint8_t*)address >= sArenaBase &&
           (const uint8_t*)address < sArenaBase + sArenaPages * PS4_PAGE_SIZE;
}

static void Ps4Heap_Free(void* address, size_t length) {
    const size_t first = (size_t)((uint8_t*)address - sArenaBase) / PS4_PAGE_SIZE;
    size_t pages = (length + PS4_PAGE_SIZE - 1) / PS4_PAGE_SIZE;

    Ps4Heap_Lock();
    if (first + pages > sArenaPages) {
        pages = sArenaPages - first;
    }
    for (size_t i = first; i < first + pages; i++) {
        if (sPageMap[i] != 0) {
            sPageMap[i] = 0;
            sPagesInUse--;
        }
    }
    if (first + pages > sTopHint) {
        sTopHint = first + pages;
    }
    Ps4Heap_Unlock();
}

void* mmap(void* address, size_t length, int protection, int flags, int fd, off_t offset) {
    if (address == NULL && fd == -1 && (flags & MAP_ANON) != 0 && (flags & MAP_FIXED) == 0 &&
        protection == (PROT_READ | PROT_WRITE)) {
        void* result = Ps4Heap_Alloc(length, 0);
        if (result != NULL) {
            return result;
        }
    }

    void* mapped = NULL;
    const int32_t result = sceKernelMmap(address, length, protection, flags, fd, offset, &mapped);
    if (result < 0) {
        errno = ENOMEM;
        return MAP_FAILED;
    }
    return mapped;
}

int munmap(void* address, size_t length) {
    if (Ps4Heap_Contains(address)) {
        Ps4Heap_Free(address, length);
        return 0;
    }
    if (sExtraCount > 0) {
        Ps4Heap_Lock();
        const int a = Ps4Heap_ExtraFind(address);
        if (a >= 0) {
            const size_t first = (size_t)((uint8_t*)address - sExtra[a].base) / PS4_PAGE_SIZE;
            const size_t pages = (length + PS4_PAGE_SIZE - 1) / PS4_PAGE_SIZE;
            for (size_t i = first; i < first + pages && i < sExtra[a].pages; i++) {
                if (sExtra[a].map[i]) {
                    sExtra[a].map[i] = 0;
                    sPagesInUse--;
                }
            }
            if (first < sExtra[a].hint) {
                sExtra[a].hint = first;
            }
        }
        Ps4Heap_Unlock();
        if (a >= 0) {
            return 0;
        }
    }

    if (sceKernelMunmap(address, length) < 0) {
        errno = EINVAL;
        return -1;
    }
    return 0;
}

// malloc asks for its memory here (this replaces the musl version, MXV9). The original doubles the request every other
// call: after a while each step wants 128 MiB or more in one piece, of which most stays unused, and malloc fails with
// hundreds of megabytes still free. Steady steps of 8 MiB waste little and never cause a pause.
void* __expand_heap(size_t* pn) {
    static unsigned step = 0;
    size_t n = (*pn + 0x3FFF) & ~(size_t)0x3FFF;
    size_t want = (size_t)0x40000 << (step / 2);
    if (want > (8U << 20)) {
        want = 8U << 20;
    } else {
        step++;
    }
    for (;;) {
        const size_t size = n > want ? n : want;
        void* area = Ps4Heap_Alloc(size, 1);
        if (area == NULL) {
            area = mmap(NULL, size, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANON, -1, 0);
        }
        if (area != MAP_FAILED) {
            *pn = size;
            return area;
        }
        if (n >= want) {
            errno = ENOMEM;
            return NULL;
        }
        want /= 2;
    }
}

// 0 = no arena (plain mmap), 1 = system flexible memory, 2 = direct memory
int Ps4Heap_GetKind(void) {
    return sArenaKind;
}

// For the log: how much of the arena is (and was at most) in use, in bytes.
void Ps4Heap_GetStats(size_t* arenaSize, size_t* inUse, size_t* peak) {
    *arenaSize = (sArenaPages + sExtraPages) * PS4_PAGE_SIZE;
    *inUse = sPagesInUse * PS4_PAGE_SIZE;
    *peak = sPagesInUsePeak * PS4_PAGE_SIZE;
}

#endif // __PS4__
