/* In-class example: an external car attaches to the named semaphore /sem. */
#define _DEFAULT_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <semaphore.h>

int main(void) {
    sem_t *sem = sem_open("/sem", O_RDWR);
    if (sem == SEM_FAILED) { perror("sem_open"); return -1; }
    while (1) {
        sem_wait(sem); // enter, blocking
        sleep(random() % 10); // parking
        sem_post(sem); // exit
        sleep(random() % 10); // driving
    }
}
