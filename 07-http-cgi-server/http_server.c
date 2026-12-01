#define _POSIX_C_SOURCE 200809L

#include <arpa/inet.h>
#include <ctype.h>
#include <errno.h>
#include <netinet/in.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/socket.h>
#include <sys/wait.h>
#include <unistd.h>

#define REQUEST_LIMIT 8192
#define BODY_LIMIT 4096
#define CGI_LIMIT 16384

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

static void reply(int fd, int status, const char *reason, const char *type,
                  const char *body)
{
    char headers[256];
    int length = snprintf(headers, sizeof(headers),
                          "HTTP/1.1 %d %s\r\nContent-Type: %s\r\n"
                          "Content-Length: %zu\r\nConnection: close\r\n\r\n",
                          status, reason, type, strlen(body));
    if (length > 0 && (size_t)length < sizeof(headers)) {
        send_all(fd, headers, (size_t)length);
        send_all(fd, body, strlen(body));
    }
}

static int run_cgi(const char *path, const char *method, const char *query,
                   const char *body, size_t body_length,
                   char *output, size_t output_size)
{
    int input_pipe[2];
    int output_pipe[2];
    if (pipe(input_pipe) < 0)
        return -1;
    if (pipe(output_pipe) < 0) {
        close(input_pipe[0]);
        close(input_pipe[1]);
        return -1;
    }

    pid_t child = fork();
    if (child < 0) {
        close(input_pipe[0]);
        close(input_pipe[1]);
        close(output_pipe[0]);
        close(output_pipe[1]);
        return -1;
    }
    if (child == 0) {
        char length_text[32];
        snprintf(length_text, sizeof(length_text), "%zu", body_length);
        dup2(input_pipe[0], STDIN_FILENO);
        dup2(output_pipe[1], STDOUT_FILENO);
        close(input_pipe[0]);
        close(input_pipe[1]);
        close(output_pipe[0]);
        close(output_pipe[1]);
        setenv("REQUEST_METHOD", method, 1);
        setenv("QUERY_STRING", query, 1);
        setenv("CONTENT_LENGTH", length_text, 1);
        execl(path, path, (char *)NULL);
        _exit(127);
    }

    close(input_pipe[0]);
    close(output_pipe[1]);
    size_t remaining = body_length;
    const char *cursor = body;
    int write_failed = 0;
    while (remaining > 0) {
        ssize_t written = write(input_pipe[1], cursor, remaining);
        if (written < 0 && errno == EINTR)
            continue;
        if (written <= 0) {
            write_failed = 1;
            break;
        }
        cursor += written;
        remaining -= (size_t)written;
    }
    close(input_pipe[1]);

    size_t used = 0;
    int overflow = 0;
    while (used < output_size - 1) {
        ssize_t received = read(output_pipe[0], output + used,
                                output_size - 1 - used);
        if (received < 0 && errno == EINTR)
            continue;
        if (received < 0) {
            overflow = 1;
            break;
        }
        if (received == 0)
            break;
        used += (size_t)received;
    }
    if (used == output_size - 1) {
        char extra;
        if (read(output_pipe[0], &extra, 1) > 0)
            overflow = 1;
    }
    close(output_pipe[0]);

    int status;
    while (waitpid(child, &status, 0) < 0) {
        if (errno != EINTR)
            return -1;
    }
    output[used] = '\0';
    if (write_failed || overflow || !WIFEXITED(status) || WEXITSTATUS(status) != 0 ||
        strstr(output, "\r\n\r\n") == NULL)
        return -1;
    return (int)used;
}

static void handle_client(int fd, const char *cgi_path)
{
    char request[REQUEST_LIMIT + 1] = {0};
    size_t used = 0;
    char *header_end;
    while ((header_end = strstr(request, "\r\n\r\n")) == NULL &&
           used < REQUEST_LIMIT) {
        ssize_t received = recv(fd, request + used, REQUEST_LIMIT - used, 0);
        if (received < 0 && errno == EINTR)
            continue;
        if (received <= 0) {
            reply(fd, 400, "Bad Request", "text/plain", "incomplete request\n");
            return;
        }
        used += (size_t)received;
        request[used] = '\0';
    }
    if (header_end == NULL) {
        reply(fd, 413, "Content Too Large", "text/plain", "headers too large\n");
        return;
    }

    char *body_start = header_end + 4;
    size_t prefetched = used - (size_t)(body_start - request);
    *header_end = '\0';
    char *first_end = strstr(request, "\r\n");
    if (first_end == NULL) {
        reply(fd, 400, "Bad Request", "text/plain", "invalid request line\n");
        return;
    }
    *first_end = '\0';
    char method[8], target[1024], version[16], extra;
    if (sscanf(request, "%7s %1023s %15s %c", method, target, version, &extra) != 3 ||
        (strcmp(version, "HTTP/1.1") != 0 && strcmp(version, "HTTP/1.0") != 0)) {
        reply(fd, 400, "Bad Request", "text/plain", "invalid request line\n");
        return;
    }

    size_t body_length = 0;
    int has_length = 0;
    char *line = first_end + 2;
    while (*line) {
        char *next = strstr(line, "\r\n");
        if (next != NULL)
            *next = '\0';
        if (strncasecmp(line, "Content-Length:", 15) == 0) {
            char *value = line + 15;
            while (isspace((unsigned char)*value))
                ++value;
            char *end;
            errno = 0;
            unsigned long parsed = strtoul(value, &end, 10);
            while (isspace((unsigned char)*end))
                ++end;
            if (errno != 0 || value == end || *end != '\0' || parsed > BODY_LIMIT) {
                reply(fd, 413, "Content Too Large", "text/plain", "invalid body length\n");
                return;
            }
            body_length = (size_t)parsed;
            has_length = 1;
        }
        if (next == NULL)
            break;
        line = next + 2;
    }

    if (strcmp(method, "GET") != 0 && strcmp(method, "POST") != 0) {
        reply(fd, 405, "Method Not Allowed", "text/plain", "GET and POST only\n");
        return;
    }
    if (strcmp(method, "POST") == 0 && !has_length) {
        reply(fd, 411, "Length Required", "text/plain", "Content-Length required\n");
        return;
    }

    char *query = strchr(target, '?');
    if (query != NULL) {
        *query++ = '\0';
    } else {
        query = "";
    }
    if (strcmp(method, "GET") == 0 && strcmp(target, "/") == 0) {
        const char *page = "<!doctype html><html><body><h1>lab3 HTTP server</h1>"
                           "<form action='/cgi/echo' method='get'>"
                           "<input name='name'><button>GET</button></form>"
                           "<form action='/cgi/echo' method='post'>"
                           "<input name='name'><button>POST</button></form>"
                           "</body></html>\n";
        reply(fd, 200, "OK", "text/html; charset=utf-8", page);
        return;
    }
    if (strcmp(target, "/cgi/echo") != 0) {
        reply(fd, 404, "Not Found", "text/plain", "not found\n");
        return;
    }

    char body[BODY_LIMIT + 1];
    size_t copied = prefetched < body_length ? prefetched : body_length;
    memcpy(body, body_start, copied);
    while (copied < body_length) {
        ssize_t received = recv(fd, body + copied, body_length - copied, 0);
        if (received < 0 && errno == EINTR)
            continue;
        if (received <= 0) {
            reply(fd, 400, "Bad Request", "text/plain", "incomplete body\n");
            return;
        }
        copied += (size_t)received;
    }
    body[body_length] = '\0';

    char output[CGI_LIMIT];
    int output_length = run_cgi(cgi_path, method, query, body,
                                body_length, output, sizeof(output));
    if (output_length < 0) {
        reply(fd, 500, "Internal Server Error", "text/plain", "CGI failed\n");
        return;
    }
    const char *headers = "HTTP/1.1 200 OK\r\nConnection: close\r\n";
    send_all(fd, headers, strlen(headers));
    send_all(fd, output, (size_t)output_length);
}

int main(int argc, char **argv)
{
    if (argc < 2 || argc > 3) {
        fprintf(stderr, "usage: %s <port> [cgi_program]\n", argv[0]);
        return 1;
    }
    char *end;
    long port = strtol(argv[1], &end, 10);
    if (*argv[1] == '\0' || *end != '\0' || port < 1 || port > 65535) {
        fprintf(stderr, "invalid port\n");
        return 1;
    }
    const char *cgi_path = argc == 3 ? argv[2] : "./cgi_echo";
    signal(SIGPIPE, SIG_IGN);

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
        listen(listener, 10) < 0) {
        perror("bind/listen");
        close(listener);
        return 1;
    }

    printf("HTTP server on http://127.0.0.1:%ld/\n", port);
    fflush(stdout);
    for (;;) {
        int fd = accept(listener, NULL, NULL);
        if (fd < 0) {
            if (errno == EINTR)
                continue;
            perror("accept");
            break;
        }
        handle_client(fd, cgi_path);
        close(fd);
    }
    close(listener);
    return 1;
}
