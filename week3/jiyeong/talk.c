#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <signal.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <sys/wait.h>

#define PORT 5000

void on_child_exit(int sig) {
    (void)sig;
    wait(NULL);
    _exit(0);
}

// central
int wait_for_client(void) {
    int opt = 1;
    struct sockaddr_in addr = {0};
    int listen_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (listen_fd < 0) { perror("socket"); exit(1); }
    setsockopt(listen_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_ANY);
    addr.sin_port = htons(PORT);
    if (bind(listen_fd, (struct sockaddr *)&addr, sizeof(addr)) < 0) { perror("bind"); exit(1); }
    if (listen(listen_fd, 1) < 0) { perror("listen"); exit(1); }

    printf("접속을 기다리는 중...\n");
    int fd = accept(listen_fd, NULL, NULL);
    if (fd < 0) { perror("accept"); exit(1); }
    close(listen_fd);
    return fd;
}

// client
int connect_to_server(const char *ip) {
    struct sockaddr_in addr = {0};
    int fd = socket(AF_INET, SOCK_STREAM, 0);
    if (fd < 0) { perror("socket"); exit(1); }

    addr.sin_family = AF_INET;
    addr.sin_port = htons(PORT);
    if (inet_pton(AF_INET, ip, &addr.sin_addr) != 1) {
        fprintf(stderr, "잘못된 IP: %s\n", ip);
        exit(1);
    }
    if (connect(fd, (struct sockaddr *)&addr, sizeof(addr)) < 0) { perror("connect"); exit(1); }
    return fd;
}

int main(int argc, char *argv[]) {
    char buf[1024];
    int fd = (argc > 1) ? connect_to_server(argv[1]) : wait_for_client();
    printf("연결되었습니다. 종료하려면 /quit\n");
    fflush(stdout);

    signal(SIGCHLD, on_child_exit);
    pid_t pid = fork();
    if (pid < 0) { perror("fork"); exit(1); }

    if (pid == 0) {
        // 자식: 받기
        FILE *in = fdopen(fd, "r");
        while (fgets(buf, sizeof(buf), in)) {
            printf("[상대] %s", buf);
            fflush(stdout);
        }
        printf("상대방이 나갔습니다.\n");
        exit(0);
    }

    // 부모: 보내기
    while (fgets(buf, sizeof(buf), stdin)) {
        if (strcmp(buf, "/quit\n") == 0) break;
        if (write(fd, buf, strlen(buf)) < 0) { perror("write"); break; }
    }

    signal(SIGCHLD, SIG_DFL);
    kill(pid, SIGTERM);
    waitpid(pid, NULL, 0);
    close(fd);
    return 0;
}
