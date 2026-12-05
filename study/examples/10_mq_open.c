/* In-class example: create a POSIX message queue /mq. */
#include <stdio.h>
#include <fcntl.h>           /* For O_* constants */
#include <sys/stat.h>        /* For mode constants */
#include <mqueue.h>

int main(void) {
    char *mq_name = "/mq";
    mq_unlink(mq_name);

    struct mq_attr attr = {0};   // zero the struct; only 2 fields are used
    attr.mq_maxmsg = 3;
    attr.mq_msgsize = 1024;
    mqd_t mqd = mq_open(mq_name, O_RDWR | O_CREAT,
                        S_IRUSR | S_IWUSR, &attr);
    if (mqd == (mqd_t) -1) { perror("mq_open"); return -1; }
    return 0;
}
