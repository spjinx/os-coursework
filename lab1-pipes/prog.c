/*
 * prog.c
 *
 * Takes a UNIX command (with optional arguments) from the command line,
 * fork()s a child process to exec it, and waits for the child to finish.
 * Both parent and child print their PIDs.
 *
 * Build:  gcc -Wall -o prog prog.c
 *
 * Run examples:
 *     ./prog ls
 *     ./prog ps
 *     ./prog ls -t -l
 */

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/wait.h>

int main(int argc, char *argv[]) {
    if (argc < 2) {
        fprintf(stderr, "Usage: %s <command> [args...]\n", argv[0]);
        return EXIT_FAILURE;
    }

    pid_t pid = fork();
    if (pid < 0) {
        perror("fork");
        return EXIT_FAILURE;
    }

    if (pid == 0) {
        /* -------- Child -------- */
        printf("[child]  my PID = %d, parent PID = %d\n",
               (int)getpid(), (int)getppid());
        fflush(stdout);

        /* execvp searches $PATH and accepts argv[]-style arguments.
         * &argv[1] is a NULL-terminated array because argv[argc] == NULL. */
        execvp(argv[1], &argv[1]);

        /* Only reached on exec failure. */
        perror("execvp");
        exit(EXIT_FAILURE);
    } else {
        /* -------- Parent -------- */
        printf("[parent] my PID = %d, child  PID = %d\n",
               (int)getpid(), (int)pid);
        fflush(stdout);

        int status;
        if (waitpid(pid, &status, 0) == -1) {
            perror("waitpid");
            return EXIT_FAILURE;
        }

        if (WIFEXITED(status)) {
            printf("[parent] child exited with status %d\n",
                   WEXITSTATUS(status));
        } else if (WIFSIGNALED(status)) {
            printf("[parent] child killed by signal %d\n",
                   WTERMSIG(status));
        }
    }

    return 0;
}
