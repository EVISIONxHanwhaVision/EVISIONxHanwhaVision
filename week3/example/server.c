/* TCP echo server: handles one client at a time. */
#include <netinet/in.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/socket.h>
#include <unistd.h>

#define PORT 9000

static void die(const char *msg) { perror(msg); exit(1); }

int main(void)
{
    signal(SIGPIPE, SIG_IGN);   /* do not die when the peer disconnects first */

    int listen_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (listen_fd < 0) die("socket");
    int on = 1;                 /* reuse the port right after a restart */
    setsockopt(listen_fd, SOL_SOCKET, SO_REUSEADDR, &on, sizeof on);

    struct sockaddr_in addr = {
        .sin_family = AF_INET,
        .sin_port = htons(PORT),
        .sin_addr.s_addr = htonl(INADDR_ANY),
    };
    if (bind(listen_fd, (struct sockaddr *)&addr, sizeof addr) < 0) die("bind");
    if (listen(listen_fd, 16) < 0) die("listen");
    printf("Listening on port %d\n", PORT);

    for (;;) {
        int fd = accept(listen_fd, NULL, NULL);
        if (fd < 0) { perror("accept"); continue; }
        printf("[open] fd=%d\n", fd);

        char buf[1024];
        ssize_t n;
        while ((n = read(fd, buf, sizeof buf)) > 0) {
            printf("[recv] %.*s", (int)n, buf);
            fflush(stdout);
            ssize_t sent = 0;
            while (sent < n) {  /* write may send only part of the data */
                ssize_t w = write(fd, buf + sent, (size_t)(n - sent));
                if (w <= 0) break;
                sent += w;
            }
            if (sent < n) break;
        }
        close(fd);
        printf("[close] fd=%d\n", fd);
    }
}
