/* In-class example: pipe from child to parent.
 * Child writes "hello", closes the write end (EOF), parent reads once. */
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

int main(void) {
    int fds[2];
    pipe(fds);
    int res = fork();
    if (res == 0) { // child
        close(fds[0]);
        write(fds[1], "hello", 5);
        close(fds[1]); // sends EOF
        exit(0);
    }
    // parent
    close(fds[1]);
    int len = 32;
    char buf[len];
    int r = read(fds[0], buf, len);
    write(STDOUT_FILENO, buf, r);
    close(fds[0]); // optional
    return 0;
}
