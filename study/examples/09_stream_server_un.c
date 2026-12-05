/* In-class example: UNIX-domain stream echo server. */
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

    unlink("mysock"); // allow a second run

    int sfd = socket(AF_UNIX, SOCK_STREAM, 0);
    bind(sfd, (struct sockaddr *) &addr, addr_len);
    listen(sfd, 5);
    while (1) {
        int cfd = accept(sfd, NULL, NULL);
        int len = 32;
        char buf[len];
        int r = read(cfd, buf, len);
        write(STDOUT_FILENO, buf, r);
        write(cfd, buf, r); // echo
        close(cfd);
    }
}
