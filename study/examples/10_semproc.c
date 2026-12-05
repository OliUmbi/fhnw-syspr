/* In-class example: car park with forked processes and a named semaphore.
 * usage: ./10_semproc n_cars n_slots */
#define _DEFAULT_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <semaphore.h>

int main(int argc, char *argv[]) {
    if (argc != 3) { fprintf(stderr, "usage: %s cars slots\n", argv[0]); return -1; }
    sem_unlink("/sem");
    int n_cars = atoi(argv[1]);
    int n_slots = atoi(argv[2]);
    sem_t *sem = sem_open("/sem", O_RDWR | O_CREAT | O_EXCL,
                          S_IRUSR | S_IWUSR, n_slots);
    if (sem == SEM_FAILED) { perror("sem_open"); return -1; }
    for (int i = 0; i < n_cars; i++) {
        int res = fork();
        if (res == 0) { // children
            while (1) {
                sem_wait(sem); // enter, blocking
                sleep(random() % 10); // parking
                sem_post(sem); // exit
                sleep(random() % 10); // driving
            }
        }
    }
    while (1) {
        int val;
        sem_getvalue(sem, &val);
        printf("%d\n", val);
        sleep(1);
    }
}
