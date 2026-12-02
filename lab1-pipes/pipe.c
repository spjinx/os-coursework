/*
 * pipe.c
 *
 * Sets up a parent-to-child pipe and then:
 *   - the child  exec's ./sort with its stdin  attached to the pipe's read end
 *   - the parent exec's ./pre  with its stdout attached to the pipe's write end
 *
 * Net effect: equivalent to the shell command   ./pre | ./sort
 *
 * Build:  gcc -Wall -o pipe pipe.c
 * Run:    ./pipe        (then type student name/GPA lines, end with Ctrl-D)
 *
 * NOTE: ./pre and ./sort must already be built and live in the current
 *       working directory, since this program execs them via "./pre"
 *       and "./sort".
 */

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/wait.h>

int main(void) {
    int   fd[2];          /* fd[0] = read end, fd[1] = write end */
    pid_t pid;

    if (pipe(fd) == -1) {
        perror("pipe");
        exit(EXIT_FAILURE);
    }

    pid = fork();
    if (pid < 0) {
        perror("fork");
        exit(EXIT_FAILURE);
    }

    if (pid == 0) {
        /* ---------- Child: becomes ./sort, reading from the pipe ---------- */
        close(fd[1]);                 /* child does not write to the pipe */
        if (dup2(fd[0], STDIN_FILENO) == -1) {
            perror("dup2 (child)");
            exit(EXIT_FAILURE);
        }
        close(fd[0]);                 /* original fd no longer needed */

        execl("./sort", "sort", (char *)NULL);
        perror("execl ./sort");       /* only reached on failure */
        exit(EXIT_FAILURE);
    } else {
        /* ---------- Parent: becomes ./pre, writing to the pipe ----------- */
        close(fd[0]);                 /* parent does not read from the pipe */
        if (dup2(fd[1], STDOUT_FILENO) == -1) {
            perror("dup2 (parent)");
            exit(EXIT_FAILURE);
        }
        close(fd[1]);

        execl("./pre", "pre", (char *)NULL);
        perror("execl ./pre");        /* only reached on failure */
        exit(EXIT_FAILURE);
    }

    /* Unreachable */
    return 0;
}
