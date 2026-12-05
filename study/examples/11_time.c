/* In-class example: two timestamps, one second apart.
 * Note: ctime() returns a static buffer; s and s2 may alias. */
#include <stdio.h>
#include <time.h>
#include <unistd.h>

int main(void) {
    time_t t = time(NULL);
    char *s = ctime(&t);
//    printf("%ld, %s", t, s);

    sleep(1);

    time_t t2 = time(NULL);
    char *s2 = ctime(&t2);

    printf("%ld, %s", t, s);
    printf("%ld, %s", t2, s2);

    return 0;
}
