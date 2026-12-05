/* In-class example: receive one message from /mq and print it. */
#include <stdio.h>
#include <stdlib.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <mqueue.h>
#include <unistd.h>

int main(void) {
    mqd_t mqd = mq_open("/mq", O_RDONLY);
    if (mqd == (mqd_t) -1) { perror("mq_open"); return -1; }
    struct mq_attr attr;
    mq_getattr(mqd, &attr);
    size_t len = attr.mq_msgsize;
    char buf[len];
    unsigned int prio;                 // mq_receive wants unsigned int *
    ssize_t r = mq_receive(mqd, buf, len, &prio);
    if (r < 0) { perror("mq_receive"); return -1; }
    write(STDOUT_FILENO, buf, r);
    return 0;
}
