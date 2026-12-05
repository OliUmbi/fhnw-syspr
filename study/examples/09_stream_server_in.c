/* In-class example: Internet-domain (IPv4/TCP) echo server on port 8080. */
#include <stdio.h>
#include <sys/socket.h>
#include <unistd.h>
#include <netinet/in.h>
#include <arpa/inet.h>

int main(void) {
    struct sockaddr_in addr;
    addr.sin_family = AF_INET;
    addr.sin_port = htons(8080);
    inet_pton(AF_INET, "127.0.0.1", &addr.sin_addr);
    socklen_t addr_len = sizeof(struct sockaddr_in);

    int sfd = socket(AF_INET, SOCK_STREAM, 0);
    int res = bind(sfd, (struct sockaddr *) &addr, addr_len);
    if (res == -1) { perror("bind"); return -1; }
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
