#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <signal.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <sys/wait.h>

#define PORT 5000

static void die(const char *msg) {
    perror(msg);
    exit(1);
}

int main(int argc, char *argv[]) {
    int sock;
    struct sockaddr_in addr = {0};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(PORT);

    if (argc == 1) {                      // server: ./talk
        int opt = 1;
        int listener = socket(AF_INET, SOCK_STREAM, 0);
        if (listener < 0) die("socket");
        setsockopt(listener, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
        addr.sin_addr.s_addr = htonl(INADDR_ANY);
        if (bind(listener, (struct sockaddr *)&addr, sizeof(addr)) < 0) die("bind");
        if (listen(listener, 1) < 0) die("listen");
        printf("waiting on port %d...\n", PORT);
        sock = accept(listener, NULL, NULL);
        if (sock < 0) die("accept");
        close(listener);
    } else {                              // client: ./talk SERVER_IP
        sock = socket(AF_INET, SOCK_STREAM, 0);
        if (sock < 0) die("socket");
        if (inet_pton(AF_INET, argv[1], &addr.sin_addr) != 1) {
            fprintf(stderr, "invalid IP: %s\n", argv[1]);
            return 1;
        }
        if (connect(sock, (struct sockaddr *)&addr, sizeof(addr)) < 0) die("connect");
    }
    printf("connected! (type /quit to exit)\n");
    fflush(stdout);

    char buf[1024];
    pid_t pid = fork();
    if (pid < 0) die("fork");

    if (pid == 0) {                       // child: socket -> screen
        ssize_t n;
        while ((n = recv(sock, buf, sizeof(buf) - 1, 0)) > 0) {
            buf[n] = '\0';
            printf("[peer] %s", buf);
            fflush(stdout);
        }
        printf("peer left the chat\n");
        fflush(stdout);
        kill(getppid(), SIGTERM);         // stop the parent waiting on the keyboard
        exit(0);
    }

    // parent: keyboard -> socket
    while (fgets(buf, sizeof(buf), stdin) != NULL) {
        if (strcmp(buf, "/quit\n") == 0) break;
        if (send(sock, buf, strlen(buf), MSG_NOSIGNAL) < 0) break;
    }
    kill(pid, SIGTERM);                   // stop the child
    waitpid(pid, NULL, 0);                // reap it so no zombie remains
    close(sock);
    return 0;
}
