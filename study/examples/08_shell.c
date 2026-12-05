/* In-class example: a pipeline  ls | wc -l  with pipe(), dup2(), fork(), exec.
 * (The closing brace was missing in the pasted version.) */
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/wait.h>

int main(void) {
    int fds[2];
    pipe(fds);
    int res = fork();
    if (res == 0) { // child
        close(fds[0]);
        dup2(fds[1], STDOUT_FILENO);
        char *args[] = { "/usr/bin/ls", NULL };
        execv("/usr/bin/ls", args); // no return
    }
    int res2 = fork();
    if (res2 == 0) { // child 2
        close(fds[1]);
        dup2(fds[0], STDIN_FILENO);
        char *args2[] = { "/usr/bin/wc", "-l", NULL };
        execv("/usr/bin/wc", args2); // no return
    }
    // parent
    close(fds[1]);
    close(fds[0]);
    wait(NULL);
    wait(NULL);
    printf("> \n");
    return 0;
}
