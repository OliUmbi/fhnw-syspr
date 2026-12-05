/* In-class example: mktime() normalizes out-of-range fields (+180 minutes). */
#include <stdio.h>
#include <time.h>
#include <unistd.h>

int main(void) {
    time_t t = time(NULL);
    char *s = ctime(&t);
    printf("%ld, %s", t, s);

    struct tm *tm_utc = gmtime(&t);
    printf("%s", asctime(tm_utc));

    struct tm *tm_loc = localtime(&t);
    printf("%s", asctime(tm_loc));

    tm_loc->tm_min += 180;
    mktime(tm_loc);

    printf("%d:%d:%d\n",
        tm_loc->tm_hour,
        tm_loc->tm_min,
        tm_loc->tm_sec);

    return 0;
}
