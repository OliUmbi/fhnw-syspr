/* In-class example: send a raw HTTP/1.1 request over TCP and print the reply.
 * The IP is tmb.gr's address at the time; re-resolve it if it fails. */
#include <sys/socket.h>
#include <unistd.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <string.h>

int main(void) {
    struct sockaddr_in addr;
    addr.sin_family = AF_INET;
    addr.sin_port = htons(80);
    inet_pton(AF_INET, "52.92.19.76", &addr.sin_addr);
    socklen_t addr_len = sizeof(struct sockaddr_in);

    int fd = socket(AF_INET, SOCK_STREAM, 0);
    connect(fd, (struct sockaddr *) &addr, addr_len);

    //write(fd, "hello", 5);
    char *http_req =
        "GET /syspr HTTP/1.1\r\n"
        "Host: tmb.gr\r\n"
        "\r\n";
    size_t http_req_len = strlen(http_req);
    write(fd, http_req, http_req_len);

    int len = 1024;
    char buf[len];
    int r = read(fd, buf, len);
    while (r > 0) {
        write(STDOUT_FILENO, buf, r);
        r = read(fd, buf, len);
    }
    close(fd);
}
