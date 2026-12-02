/*			Lab 2 - shhh shell			*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/wait.h>
#include <fcntl.h>

main()
{

char *path, *argv[20], buf[80], n, *p;
int m, status, inword, continu;

/* --- added declarations for our part --- */
int i, pid;
int pipes;          /* number of pipe symbols found        */
int k[20];           /* k[i] = start index in argv[] of the
                        i-th process' argument list          */
char *infile, *outfile;
int left_fd[2], right_fd[2];

while(1) {

inword = 0;
p = buf;
m = 0;
continu=0;

printf( "\nshhh> ");

while ( ( n = getchar() ) != '\n'  || continu ) {
	if ( n ==  ' ' ) { 
	    if ( inword ) {
		inword = 0;
		*p++ = 0;
	    } 
	}
	else if ( n == '\n' ) continu = 0;
	else if ( n == '\\' && !inword ) continu = 1;
	else {
	    if ( !inword ) {
		 inword = 1;
		 argv[m++] = p;
		 *p++ = n;
	     }
	     else 
		 *p++ = n;
	}
}	
*p++ = 0;
argv[m] = 0;

// No need to change anything above. Your program will continue //from here

if ( strcmp(argv[0],"exit") == 0 ) exit (0);

if (m == 0) continue;   /* empty line, just reprompt */

/* ---------------------------------------------------------
   PREPROCESSING
   Walk argv[] once, looking for "<", ">" and "|".  Each time
   we find one we NULL it out so it acts as a terminator for
   whichever process' argument list it ends, and we remember
   any filename or process-start index that goes with it.
   --------------------------------------------------------- */

pipes = 0;
infile = NULL;
outfile = NULL;
k[0] = 0;

for (i = 0; i < m; i++) {

    if ( strcmp(argv[i], "<") == 0 ) {
	infile = argv[i+1];
	argv[i] = NULL;                 /* ends process 0's argv */
    }
    else if ( strcmp(argv[i], ">") == 0 ) {
	outfile = argv[i+1];
	argv[i] = NULL;                 /* ends the last process' argv */
    }
    else if ( strcmp(argv[i], "|") == 0 ) {
	argv[i] = NULL;                 /* ends the current process' argv */
	pipes++;
	k[pipes] = i + 1;               /* next process starts right after */
    }
}

/* ---------------------------------------------------------
   FORK / PIPE / EXEC LOOP
   One child per process, linear pipe topology:
   child0 | child1 | child2 | ... | child(pipes)
   --------------------------------------------------------- */

for (i = 0; i <= pipes; i++) {

    if ( i < pipes )                 /* not the last process -> need a
					 pipe to feed the next one     */
	pipe(right_fd);

    pid = fork();

    if ( pid < 0 ) {
	perror("shhh: fork failed");
	exit(1);
    }
    else if ( pid > 0 ) {
	/* ---------------- parent ---------------- */
	if ( i > 0 ) {
	    close(left_fd[0]);
	    close(left_fd[1]);
	}
	if ( i < pipes ) {
	    left_fd[0] = right_fd[0];
	    left_fd[1] = right_fd[1];
	}
    }
    else {
	/* ---------------- child ---------------- */

	if ( i == 0 && infile != NULL ) {
	    int fdin = open(infile, O_RDONLY);
	    if (fdin < 0) { perror("shhh: open infile"); exit(1); }
	    dup2(fdin, 0);
	    close(fdin);
	}

	if ( pipes > 0 ) {
	    if ( i == 0 ) {                    /* 1st process */
		dup2(right_fd[1], 1);
		close(right_fd[0]);
		close(right_fd[1]);
	    }
	    else if ( i == pipes ) {           /* last process */
		dup2(left_fd[0], 0);
		close(left_fd[0]);
		close(left_fd[1]);
	    }
	    else {                             /* middle process */
		dup2(left_fd[0], 0);
		dup2(right_fd[1], 1);
		close(left_fd[0]);
		close(left_fd[1]);
		close(right_fd[0]);
		close(right_fd[1]);
	    }
	}

	if ( i == pipes && outfile != NULL ) {
	    int fdout = open(outfile, O_WRONLY | O_CREAT | O_TRUNC, 0644);
	    if (fdout < 0) { perror("shhh: open outfile"); exit(1); }
	    dup2(fdout, 1);
	    close(fdout);
	}

	execvp( argv[k[i]], &argv[k[i]] );
	printf(" didn't exec \n ");
	exit(1);
    }
} /* end of fork loop */

/* shell waits for ALL children to finish before re-prompting */
while ( wait(&status) > 0 ) ;

}
}
