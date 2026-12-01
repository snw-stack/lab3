#include <arpa/inet.h>
#include <errno.h>
#include <netinet/in.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <unistd.h>

static int send_all(int fd, const char *data, size_t length)
{
    while (length > 0) {
        ssize_t sent = send(fd, data, length, MSG_NOSIGNAL);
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
    long port = argc == 2 ? strtol(argv[1], &end, 10) : 18081;
    if (argc > 2 || (argc == 2 && (*argv[1] == '\0' || *end != '\0')) ||
        port < 1 || port > 65535) {
        fprintf(stderr, "usage: %s [port]\n", argv[0]);
        return 1;
    }

    int fd = socket(AF_INET, SOCK_STREAM, 0);
    if (fd < 0) {
        perror("socket");
        return 1;
    }
    struct sockaddr_in address = {
        .sin_family = AF_INET,
        .sin_port = htons((unsigned short)port),
        .sin_addr.s_addr = htonl(INADDR_LOOPBACK)
    };
    if (connect(fd, (struct sockaddr *)&address, sizeof(address)) < 0) {
        perror("connect");
        close(fd);
        return 1;
    }

    int input_open = 1;
    char buffer[1024];
    for (;;) {
        fd_set ready;
        FD_ZERO(&ready);
        FD_SET(fd, &ready);
        if (input_open)
            FD_SET(STDIN_FILENO, &ready);
        int maximum = fd > STDIN_FILENO ? fd : STDIN_FILENO;
        if (select(maximum + 1, &ready, NULL, NULL, NULL) < 0) {
            if (errno == EINTR)
                continue;
            perror("select");
            break;
        }

        if (FD_ISSET(fd, &ready)) {
            ssize_t count = recv(fd, buffer, sizeof(buffer), 0);
            if (count <= 0)
                break;
            ssize_t written = 0;
            while (written < count) {
                ssize_t result = write(STDOUT_FILENO, buffer + written,
                                       (size_t)(count - written));
                if (result < 0 && errno == EINTR)
                    continue;
                if (result <= 0)
                    break;
                written += result;
            }
        }
        if (input_open && FD_ISSET(STDIN_FILENO, &ready)) {
            ssize_t count = read(STDIN_FILENO, buffer, sizeof(buffer));
            if (count > 0) {
                if (send_all(fd, buffer, (size_t)count) < 0)
                    break;
            } else {
                input_open = 0;
                shutdown(fd, SHUT_WR);
            }
        }
    }
    close(fd);
    return 0;
}
