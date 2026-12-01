#include <arpa/inet.h>
#include <errno.h>
#include <netinet/in.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

#define MAX_CLIENTS 32
#define MAX_LINE 1024

struct client {
    int fd;
    int number;
};

static int clients[MAX_CLIENTS];
static int next_number = 1;
static pthread_mutex_t clients_mutex = PTHREAD_MUTEX_INITIALIZER;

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

static void broadcast(int sender, int number, const char *line)
{
    char message[MAX_LINE + 40];
    int length = snprintf(message, sizeof(message), "client %d: %s\n", number, line);
    if (length < 0 || (size_t)length >= sizeof(message))
        return;

    pthread_mutex_lock(&clients_mutex);
    for (int i = 0; i < MAX_CLIENTS; ++i) {
        if (clients[i] != 0 && clients[i] != sender)
            send_all(clients[i], message, (size_t)length);
    }
    pthread_mutex_unlock(&clients_mutex);
}

static void *serve_client(void *argument)
{
    struct client *client = argument;
    char line[MAX_LINE];
    size_t length = 0;
    int discarding = 0;
    char character;
    ssize_t received;

    while ((received = recv(client->fd, &character, 1, 0)) > 0) {
        if (character == '\n') {
            if (!discarding) {
                if (length > 0 && line[length - 1] == '\r')
                    --length;
                line[length] = '\0';
                broadcast(client->fd, client->number, line);
            }
            length = 0;
            discarding = 0;
        } else if (!discarding && length < sizeof(line) - 1) {
            line[length++] = character;
        } else {
            discarding = 1;
        }
    }

    pthread_mutex_lock(&clients_mutex);
    for (int i = 0; i < MAX_CLIENTS; ++i) {
        if (clients[i] == client->fd) {
            clients[i] = 0;
            break;
        }
    }
    pthread_mutex_unlock(&clients_mutex);
    close(client->fd);
    free(client);
    return NULL;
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
        listen(listener, MAX_CLIENTS) < 0) {
        perror("bind/listen");
        close(listener);
        return 1;
    }

    printf("chat server on 127.0.0.1:%ld\n", port);
    fflush(stdout);
    for (;;) {
        int fd = accept(listener, NULL, NULL);
        if (fd < 0) {
            if (errno == EINTR)
                continue;
            perror("accept");
            break;
        }

        struct client *client = malloc(sizeof(*client));
        if (client == NULL) {
            close(fd);
            continue;
        }
        pthread_mutex_lock(&clients_mutex);
        int slot = 0;
        while (slot < MAX_CLIENTS && clients[slot] != 0)
            ++slot;
        if (slot < MAX_CLIENTS) {
            clients[slot] = fd;
            client->fd = fd;
            client->number = next_number++;
        }
        pthread_mutex_unlock(&clients_mutex);
        if (slot == MAX_CLIENTS) {
            free(client);
            close(fd);
            continue;
        }

        pthread_t thread;
        int error = pthread_create(&thread, NULL, serve_client, client);
        if (error != 0) {
            fprintf(stderr, "pthread_create: %s\n", strerror(error));
            pthread_mutex_lock(&clients_mutex);
            clients[slot] = 0;
            pthread_mutex_unlock(&clients_mutex);
            close(fd);
            free(client);
        } else {
            pthread_detach(thread);
        }
    }
    close(listener);
    return 1;
}
