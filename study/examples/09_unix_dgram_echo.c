/* Model solution (not in-class): UNIX-domain datagram echo server at /echo.
 * Receives one message with recvfrom and sends it back to the sender with
 * sendto, using the source address returned by recvfrom. */
#include <sys/socket.h>
#include <sys/un.h>
#include <string.h>
#include <unistd.h>

int main(void) {
    struct sockaddr_un addr;
    memset(&addr, 0, sizeof addr);
    addr.sun_family = AF_UNIX;
    strcpy(addr.sun_path, "/echo");
    unlink("/echo");

    int sfd = socket(AF_UNIX, SOCK_DGRAM, 0);
    bind(sfd, (struct sockaddr *) &addr, sizeof addr);

    for (;;) {
        char buf[1024];
        struct sockaddr_un src;
        socklen_t src_len = sizeof src;

        ssize_t r = recvfrom(sfd, buf, sizeof buf, 0,
                             (struct sockaddr *) &src, &src_len);
        if (r < 0) return -1;
        sendto(sfd, buf, r, 0, (struct sockaddr *) &src, src_len);
    }
}
