/* In-class example: format UTC as ISO 8601 with strftime(). */
#include <stdio.h>
#include <time.h>
#include <unistd.h>
#include <string.h>
#include <assert.h>

int main(void) {
    time_t t = time(NULL);
    struct tm *tm_utc = gmtime(&t);
    printf("%s", asctime(tm_utc));
    char *format = "%Y-%m-%dT%H:%M:%SZ";
    int len = strlen("2023-05-23T11:14:00Z") + 1;
    char s[len];
    size_t w = strftime(s, len, format, tm_utc);
    assert(s[w] == '\0');
    printf("%s\n", s);
    return 0;
}
