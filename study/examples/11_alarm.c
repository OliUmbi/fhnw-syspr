/* In-class example: alarm(1) + pause() -> SIGALRM handler -> continue. */
#include <stdio.h>
#include <signal.h>
#include <unistd.h>

void handle(int sig) { (void) sig; }

int main(void) {
    signal(SIGALRM, handle);
    alarm(1);
    pause();
    printf("alarm!\n");
    return 0;
}
