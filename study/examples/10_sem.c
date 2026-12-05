/* In-class example: car park with threads and an unnamed semaphore.
 * usage: ./10_sem n_cars n_slots */
#define _DEFAULT_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <semaphore.h>
#include <unistd.h>

sem_t sem;

void *run_car(void *arg) {
    (void) arg;
    while (1) {
        sem_wait(&sem); // enter, blocking
        sleep(random() % 10); // parking
        sem_post(&sem); // exit
        sleep(random() % 10); // driving
    }
}

int main(int argc, char *argv[]) {
    if (argc != 3) { fprintf(stderr, "usage: %s cars slots\n", argv[0]); return -1; }
    int n_cars = atoi(argv[1]);
    int n_slots = atoi(argv[2]);
    sem_init(&sem, 0, n_slots);
    for (int i = 0; i < n_cars; i++) {
        pthread_t t;
        pthread_create(&t, NULL, run_car, NULL);
        pthread_detach(t);
    }
    while (1) {
        int val;
        sem_getvalue(&sem, &val);
        printf("%d\n", val);
        sleep(1);
    }
}
