/* Two-way chat between two servers, using fork().
 * On central: ./talk            (waits for one client)
 * On client:  ./talk central    (connects)
 *
 * parent: keyboard -> socket
 * child:  socket   -> screen
 */
#include <netdb.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>

#define PORT "9000"

static void die(const char *msg) { perror(msg); exit(1); }

/* The child exits when the other side leaves, so the parent leaves too */
static void on_child_exit(int sig) { (void)sig; _exit(0); }

static int open_socket(const char *host)
{
    struct addrinfo hints = { .ai_family = AF_INET, .ai_socktype = SOCK_STREAM,
                              .ai_flags = host ? 0 : AI_PASSIVE }, *res;
    int err = getaddrinfo(host, PORT, &hints, &res);
    if (err) { fprintf(stderr, "Address error: %s\n", gai_strerror(err)); exit(1); }
    int fd = socket(res->ai_family, res->ai_socktype, res->ai_protocol);
    if (fd < 0) die("socket");

    if (host) {                                     /* client */
        if (connect(fd, res->ai_addr, res->ai_addrlen) < 0) die("connect");
        freeaddrinfo(res);
        return fd;
    }
    int on = 1;                                     /* server */
    setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &on, sizeof on);
    if (bind(fd, res->ai_addr, res->ai_addrlen) < 0) die("bind");
    freeaddrinfo(res);
    if (listen(fd, 1) < 0) die("listen");
    printf("Waiting on port %s...\n", PORT);
    int conn = accept(fd, NULL, NULL);
    if (conn < 0) die("accept");
    close(fd);
    return conn;
}

/* Copy everything from one fd to another until end of input */
static void copy(int from, int to, const char *label)
{
    char buf[1024];
    ssize_t n;
    while ((n = read(from, buf, sizeof buf)) > 0) {
        if (label) { printf("%s", label); fflush(stdout); }
        for (ssize_t sent = 0; sent < n; ) {
            ssize_t w = write(to, buf + sent, (size_t)(n - sent));
            if (w <= 0) return;
            sent += w;
        }
    }
}

int main(int argc, char *argv[])
{
    const char *host = argc > 1 ? argv[1] : NULL;
    signal(SIGPIPE, SIG_IGN);
    int fd = open_socket(host);
    printf("Connected. Type a message and press Enter. Ctrl+D to quit.\n");
    fflush(stdout);                     /* or the child would print it again */

    signal(SIGCHLD, on_child_exit);
    pid_t pid = fork();
    if (pid < 0) die("fork");
    if (pid == 0) {                     /* child: show what the other side sends */
        copy(fd, STDOUT_FILENO, host ? "[central] " : "[client] ");
        printf("The other side left.\n");
        return 0;
    }
    copy(STDIN_FILENO, fd, NULL);       /* parent: send what we type */
    shutdown(fd, SHUT_WR);              /* tell the other side we are done */
    pause();                            /* wait until the child exits */
    return 0;
}
