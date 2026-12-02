==================================================================
 Lab 1 - README
==================================================================

Files in this submission
------------------------
    pre.c    Part 1a - prints student names with GPA > 3.0
    sort.c   Part 1b - prints student names in alphabetical order
    pipe.c   Part 2  - parent execs pre, child execs sort, joined by a pipe
    prog.c   Part 3  - forks a child to exec a UNIX command from argv

Environment
-----------
    Any standard Linux/UNIX environment with gcc (tested with gcc + glibc
    on Linux). No external libraries required.


How to build
------------
Build all four programs from this directory:

    gcc -Wall -o pre   pre.c
    gcc -Wall -o sort  sort.c
    gcc -Wall -o pipe  pipe.c
    gcc -Wall -o prog  prog.c


How to run
----------

1a) pre
    $ ./pre
    Susan 3.1
    John 2.0
    David 3.5
    Jessica 3.4
    <Ctrl-D>
    Susan
    David
    Jessica

1b) sort
    $ ./sort
    Susan
    David
    Jessica
    <Ctrl-D>
    David
    Jessica
    Susan

2)  pipe
    NOTE: pipe must be run from the directory that contains the compiled
          ./pre and ./sort executables, since pipe.c execs them as
          "./pre" and "./sort".

    $ ./pipe
    Susan 3.1
    John 2.0
    David 3.5
    Jessica 3.4
    <Ctrl-D>
    David
    Jessica
    Susan

    (Equivalent to the shell pipeline   ./pre | ./sort   .)

3)  prog - takes the command to run on the command line
    $ ./prog ls
    $ ./prog ps
    $ ./prog ls -t -l

    Each run prints the parent PID and the child PID, then runs the
    requested command in the child, and finally reports the child's
    exit status.


Notes
-----
* All programs read input until EOF (Ctrl-D on an empty line in a terminal).
* pre.c uses scanf("%63s %f", ...) so it accepts any whitespace - spaces,
  tabs, or newlines - between the name and the GPA.
* sort.c stores up to 1024 names of up to 63 characters each and sorts
  them with the standard library qsort.
* prog.c uses execvp(), so the command is looked up via $PATH and
  arguments after argv[1] are forwarded to the child.
