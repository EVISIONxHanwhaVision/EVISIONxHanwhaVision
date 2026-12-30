/* Chat client. Usage: ./client HOST PORT NICKNAME */
#include <netdb.h>
#include <poll.h>
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

int main(int argc, char *argv[])
{
    if (argc != 4) { fprintf(stderr, "Usage: %s HOST PORT NICKNAME\n", argv[0]); return 1; }

    struct addrinfo hints = { .ai_family = AF_INET, .ai_socktype = SOCK_STREAM }, *res;
    int err = getaddrinfo(argv[1], argv[2], &hints, &res);
    if (err) { fprintf(stderr, "Address error: %s\n", gai_strerror(err)); return 1; }
    int fd = socket(res->ai_family, res->ai_socktype, res->ai_protocol);
    if (fd < 0 || connect(fd, res->ai_addr, res->ai_addrlen) < 0) { perror("connect"); return 1; }
    freeaddrinfo(res);

    dprintf(fd, "%s\n", argv[3]);
    printf("Connected as %s. Type a message and press Enter. Ctrl+D to quit.\n", argv[3]);
    fflush(stdout);

    struct pollfd fds[2] = {
        { .fd = STDIN_FILENO, .events = POLLIN },
        { .fd = fd, .events = POLLIN },
    };
    char buf[1024];
    while (poll(fds, 2, -1) > 0) {
        if (fds[1].revents) {                       /* from the server */
            ssize_t n = read(fd, buf, sizeof buf);
            if (n <= 0) { printf("Server closed the connection\n"); return 0; }
            fwrite(buf, 1, (size_t)n, stdout);
            fflush(stdout);
        }
        if (fds[0].revents) {                       /* from the keyboard */
            ssize_t n = read(STDIN_FILENO, buf, sizeof buf);
            if (n <= 0) return 0;
            if (send(fd, buf, (size_t)n, MSG_NOSIGNAL) != n) { perror("send"); return 1; }
        }
    }
    return 0;
}
