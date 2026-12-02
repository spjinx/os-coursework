#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>

int main() {

    pid_t pid;

    pid = fork();   // create child process

    if (pid < 0) {
        // fork failed
        perror("fork failed");
        exit(1);
    }
    else if (pid == 0) {
        // Child process
        printf("Child Process ID: %d\n", getpid());
        exit(0);
    }
    else {
        // Parent process waits for child
        wait(NULL);
        printf("Parent Process ID: %d\n", getpid());
        exit(0);
    }

    return 0;
}
