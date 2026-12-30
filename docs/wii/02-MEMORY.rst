Memory
======

The Wii has two memory pools: MEM1 (the smaller, faster pool shared with the
GPU) and MEM2 (the larger pool). The port lets the C allocator grow through
both and sizes the world against that budget.

Allocator
---------

``src/wii/system/WiiEarlyMemory.cpp`` sets ``MALLOC_MEM2 = 1`` so libogc's
``sbrk`` consumes MEM1 first and continues into MEM2. It also captures the
initial state once:

- ``mallinfo().arena`` - bytes already committed by malloc,
- ``SYS_GetArena1Size()`` / ``SYS_GetArena2Size()`` - what is left in MEM1 and
  MEM2,
- ``wiiGetHeapCeiling()`` - the sum, used as the ceiling for heap accounting.

The tuning header quotes the budget the port is sized against: MEM1 is 24 MB,
of which the DOL (~14.5 MB), two 640x480 framebuffers (~1.2 MB) and the GX
FIFO (~256 KB) leave roughly 8 MB; MEM2 is 64 MB, of which about 52 MB is
Arena2.

Heap diagnostics
----------------

``WiiHeap`` (``WiiHeap.h``/``WiiHeap.cpp``) exists to tell apart the three
cases an "Out of memory" message cannot:

- in use high, free low - the heap is genuinely exhausted;
- in use low, free high - fragmentation: the request cannot be placed;
- total small - the arena is not the one expected.

``wiiHeapReport(tag)`` prints one tagged line: ``free`` (total free bytes in
the malloc arena), ``blocks`` (number of free pieces), ``top`` (top chunk),
``arena1``/``arena2`` (bytes still claimable from MEM1/MEM2), plus the native
GX display-list memory. A large free total split across many small blocks
with a small top chunk is fragmentation, and cutting allocations will not fix
it.

``wiiHeapCaptureBadAlloc()`` snapshots the heap at the point a C++ allocation
fails (before the OOM handler releases the world), and
``wiiHeapLastBadAllocLine(index)`` returns the five short lines rendered by
``GuiErrorScreen`` through ``platformCaptureBadAlloc``.

Budget
------

The bounded-world profile (``PLATFORM_BOUNDED_WORLD``) sizes the resident
world against this heap: a loaded chunk column is about 80 KB (32 KB blocks +
nibble arrays + heightmap), and a compiled GX section display list is about 29
bytes per vertex (20-200 KB per section). Those are the numbers that drive the
render distance, chunk cache radius and preload radius in
``04-WORLD-AND-STREAMING.rst``. ``WiiWorldTuning.h`` records the measured
hardware samples behind the current render-distance default (the memory log
showed sbrk taking 10.5 MB in 14 seconds and ending near 53 MB live / 4 MB
free at one point).
