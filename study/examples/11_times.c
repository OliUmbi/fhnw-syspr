/* In-class example: measure real/user/sys time of a busy loop.
 * usage: ./11_times n */
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/times.h>

int main(int argc, char *argv[]) {
    if (argc != 2) { fprintf(stderr, "usage: %s n\n", argv[0]); return -1; }
    struct tms t0, t1;
    clock_t c0 = times(&t0);

    // do some work
    int n = atoi(argv[1]);
    while (n > 0) {
        n--;
    }

    clock_t c1 = times(&t1);
    long tps = sysconf(_SC_CLK_TCK);
    printf("real: %lf\nuser: %lf\nsys: %lf\n",
        1.0 * (c1 - c0) / tps,
        1.0 * (t1.tms_utime - t0.tms_utime) / tps,
        1.0 * (t1.tms_stime - t0.tms_stime) / tps);
    return 0;
}
