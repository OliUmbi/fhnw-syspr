/* Matching UNIX-domain stream client (not posted, added for testing). */
#include <sys/socket.h>
#include <unistd.h>
#include <sys/un.h>
#include <string.h>

int main(void) {
    struct sockaddr_un addr;
    memset(&addr, 0, sizeof addr);
    addr.sun_family = AF_UNIX;
    strcpy(addr.sun_path, "mysock");
    socklen_t addr_len = sizeof(struct sockaddr_un);

    int fd = socket(AF_UNIX, SOCK_STREAM, 0);
    connect(fd, (struct sockaddr *) &addr, addr_len);

    write(fd, "hello", 5);

    int len = 32;
    char buf[len];
    int r = read(fd, buf, len);
    write(STDOUT_FILENO, buf, r);

    close(fd);
}
