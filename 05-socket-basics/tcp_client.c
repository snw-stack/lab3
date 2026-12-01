#include <arpa/inet.h>
#include <errno.h>
#include <netinet/in.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

int main(int argc, char **argv)
{
    if (argc != 3) {
        fprintf(stderr, "usage: %s <port> <message>\n", argv[0]);
        return 1;
    }
    char *end;
    long port = strtol(argv[1], &end, 10);
    if (*argv[1] == '\0' || *end != '\0' || port < 1 || port > 65535) {
        fprintf(stderr, "invalid port\n");
        return 1;
    }

    int socket_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (socket_fd < 0) {
        perror("socket");
        return 1;
    }
    struct sockaddr_in address = {
        .sin_family = AF_INET,
        .sin_port = htons((unsigned short)port),
        .sin_addr.s_addr = htonl(INADDR_LOOPBACK)
    };
    if (connect(socket_fd, (struct sockaddr *)&address, sizeof(address)) < 0) {
        perror("connect");
        close(socket_fd);
        return 1;
    }

    const char *message = argv[2];
    size_t remaining = strlen(message);
    while (remaining > 0) {
        ssize_t sent = send(socket_fd, message, remaining, 0);
        if (sent < 0 && errno == EINTR)
            continue;
        if (sent <= 0) {
            perror("send");
            close(socket_fd);
            return 1;
        }
        message += sent;
        remaining -= (size_t)sent;
    }
    shutdown(socket_fd, SHUT_WR);

    fputs("echo: ", stdout);
    char buffer[1024];
    ssize_t received;
    while ((received = recv(socket_fd, buffer, sizeof(buffer), 0)) > 0)
        fwrite(buffer, 1, (size_t)received, stdout);
    putchar('\n');
    if (received < 0)
        perror("recv");
    close(socket_fd);
    return received < 0 ? 1 : 0;
}
