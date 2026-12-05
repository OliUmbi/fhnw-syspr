/* In-class example: synchronize 10 children with a pipe.
 * Every child closes its write end after "part 1"; the parent's read()
 * returns 0 (EOF) only when the last child has closed. Then wait() for
 * "part 2". */
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/wait.h>

int main(void) {
    int fds[2];
    pipe(fds);
    for (int i = 0; i < 10; i++) {
        int res = fork();
        if (res == 0) { // child i
            close(fds[0]);
            sleep(1); // part 1
            close(fds[1]);
            sleep(1); // part 2
            exit(0);
        }
    }
    // parent
    close(fds[1]);
    int len = 1;
    char buf[len];
    int r = read(fds[0], buf, len); // blocking, until EOF
    printf("all done with part 1, r = %d\n", r);
    while (wait(NULL) > 0) {}
    printf("all done with part 2\n");
    return 0;
}
