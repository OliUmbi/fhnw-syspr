/* In-class example: send argv[1] with priority argv[2] to /mq. */
#include <stdio.h>
#include <stdlib.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <mqueue.h>
#include <string.h>

int main(int argc, char *argv[]) {
    if (argc != 3) { fprintf(stderr, "usage: %s msg prio\n", argv[0]); return -1; }
    mqd_t mqd = mq_open("/mq", O_WRONLY);
    if (mqd == (mqd_t) -1) { perror("mq_open"); return -1; }
    char *msg = argv[1];
    int prio = atoi(argv[2]);
    mq_send(mqd, msg, strlen(msg), prio);
    return 0;
}
