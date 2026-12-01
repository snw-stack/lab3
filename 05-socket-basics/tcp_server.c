#include <arpa/inet.h>
#include <errno.h>
#include <netinet/in.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

static int send_all(int socket_fd, const char *data, size_t length)
{
    while (length > 0) {
        ssize_t sent = send(socket_fd, data, length, 0);
        if (sent < 0 && errno == EINTR)
            continue;
        if (sent <= 0)
            return -1;
        data += sent;
        length -= (size_t)sent;
    }
    return 0;
}

int main(int argc, char **argv)
{
    char *end;
    long port = argc == 2 ? strtol(argv[1], &end, 10) : 18080;
    if (argc > 2 || (argc == 2 && (*argv[1] == '\0' || *end != '\0')) ||
        port < 1 || port > 65535) {
        fprintf(stderr, "usage: %s [port]\n", argv[0]);
        return 1;
    }

    int listener = socket(AF_INET, SOCK_STREAM, 0);
    if (listener < 0) {
        perror("socket");
        return 1;
    }
    int reuse = 1;
    setsockopt(listener, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof(reuse));

    struct sockaddr_in address = {
        .sin_family = AF_INET,
        .sin_port = htons((unsigned short)port),
        .sin_addr.s_addr = htonl(INADDR_LOOPBACK)
    };
    if (bind(listener, (struct sockaddr *)&address, sizeof(address)) < 0 ||
        listen(listener, 1) < 0) {
        perror("bind/listen");
        close(listener);
        return 1;
    }

    printf("listening on 127.0.0.1:%ld\n", port);
    fflush(stdout);
    int client = accept(listener, NULL, NULL);
    if (client < 0) {
        perror("accept");
        close(listener);
        return 1;
    }

    char buffer[1024];
    ssize_t received;
    while ((received = recv(client, buffer, sizeof(buffer), 0)) > 0) {
        if (send_all(client, buffer, (size_t)received) < 0) {
            perror("send");
            close(client);
            close(listener);
            return 1;
        }
    }
    if (received < 0)
        perror("recv");
    close(client);
    close(listener);
    return received < 0 ? 1 : 0;
}
