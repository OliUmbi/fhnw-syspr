/* In-class example: create the named semaphore /sem and print its value.
 * usage: ./10_parking n_slots */
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <semaphore.h>

int main(int argc, char *argv[]) {
    if (argc != 2) { fprintf(stderr, "usage: %s slots\n", argv[0]); return -1; }
    sem_unlink("/sem");
    int n_slots = atoi(argv[1]);
    sem_t *sem = sem_open("/sem", O_RDWR | O_CREAT | O_EXCL,
                          S_IRUSR | S_IWUSR, n_slots);
    if (sem == SEM_FAILED) { perror("sem_open"); return -1; }
    while (1) {
        int val;
        sem_getvalue(sem, &val);
        printf("%d\n", val);
        sleep(1);
    }
}
