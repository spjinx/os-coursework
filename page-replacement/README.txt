================================================================
 Page Replacement Simulator -- OPTIMAL vs LRU
================================================================

FILES INCLUDED
--------------
  pagerep.c    Source code (C99, single file)
  Makefile     Build script
  README.txt   This file


HOW TO COMPILE
--------------
Option 1 (recommended) -- use the Makefile:

    make

Option 2 -- compile by hand:

    gcc -Wall -Wextra -std=c99 -o pagerep pagerep.c

Either command produces an executable named "pagerep".
To remove the executable afterwards:

    make clean


HOW TO RUN
----------
    ./pagerep

The program prompts for one input:

    Enter the number of frames (1-5):

Type an integer between 1 and 5 and press Enter. Anything outside
that range (or a non-integer) is rejected and the prompt repeats.

The reference string is generated automatically -- it is 20
references long and uses pages 1 through 5. It is seeded with
time(NULL), so a new string is produced on every run.

Example session:

    $ make
    $ ./pagerep
    Enter the number of frames (1-5): 3


WHAT THE PROGRAM PRINTS
-----------------------
1. The randomly generated reference string and the frame count.

2. A step-by-step trace table for OPTIMAL, then one for LRU.
   The columns are:

     Step    the position in the reference string (1..20)
     Page    the page being referenced at this step
     F0..Fn  the contents of each frame AFTER the reference is
             handled; a dash (-) means the frame is still empty
     Result  "hit" if the page was already resident, or "FAULT"
             followed by which page was evicted (or a note that
             a free frame was used)

3. A summary comparing the total page faults and fault rates of
   the two algorithms, and by how much LRU trails OPTIMAL.


HOW THE ALGORITHMS ARE IMPLEMENTED
----------------------------------
OPTIMAL (Belady's algorithm)
    On a fault with all frames full, the program scans forward
    through the remainder of the reference string for each
    resident page and evicts the one whose next use is furthest
    away. A page that never appears again is chosen immediately,
    since it is the ideal victim.

LRU (Least Recently Used)
    Each frame keeps a timestamp holding the step index of its
    most recent reference. Hits refresh the timestamp. On a fault
    with all frames full, the frame with the smallest timestamp
    is evicted.


WHAT TO OBSERVE
---------------
OPTIMAL uses knowledge of future references, so it never produces
more faults than LRU -- it is the theoretical lower bound. LRU
only looks backward, so it will sometimes evict a page that is
about to be referenced again. The traces make this visible: the
two algorithms usually agree during the early references (while
frames are still filling) and diverge once the eviction decisions
start, after which their frame contents differ for the rest of
the run.

Because the reference string is random, some runs happen to make
LRU tie with OPTIMAL -- this is expected. Run the program a few
times, especially with a small frame count (2 or 3), to see the
gap appear. With 5 frames the two are always identical, since
all 5 pages fit in memory and no eviction is ever needed.
