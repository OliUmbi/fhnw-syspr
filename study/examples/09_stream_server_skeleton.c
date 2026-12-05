/* In-class skeleton: only the call order. addr/addr_len are NOT initialized,
 * so bind() would fail. See 09_stream_server_un.c for the working version. */
#include <sys/socket.h>
#include <unistd.h>

int main(void) {
    struct sockaddr *addr;
    socklen_t addr_len;

    int sfd = socket(AF_UNIX, SOCK_STREAM, 0);
    bind(sfd, addr, addr_len);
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
