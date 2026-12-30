#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <signal.h>
#include <sys/socket.h>
#include <sys/wait.h>
#include <arpa/inet.h>

#define PORT 9000
#define SERVER_IP "10.77.0.10"
#define BUF_SIZE 1024

// 오류 처리 함수
void error_exit(const char *msg)
{
    perror(msg);
    exit(1);
}

// 메시지 전체 전송
int send_all(int sock, const char *msg)
{
    size_t len = strlen(msg);

    while (len > 0) {
        ssize_t n = send(sock, msg, len, MSG_NOSIGNAL);

        if (n <= 0)
            return -1;

        msg += n;
        len -= n;
    }

    return 0;
}

int main(int argc, char *argv[])
{
    int sock, conn;
    struct sockaddr_in addr;
    char buffer[BUF_SIZE];

    // 실행 방식 확인
    if (argc != 2 ||
        (strcmp(argv[1], "server") != 0 &&
         strcmp(argv[1], "client") != 0)) {

        printf("Usage: %s server | client\n", argv[0]);
        return 1;
    }

    // TCP 소켓 생성
    sock = socket(AF_INET, SOCK_STREAM, 0);

    if (sock < 0)
        error_exit("socket");

    // 주소 초기화
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_port = htons(PORT);

    // 서버 모드
    if (strcmp(argv[1], "server") == 0) {

        int opt = 1;
        setsockopt(sock, SOL_SOCKET, SO_REUSEADDR,
                   &opt, sizeof(opt));

        addr.sin_addr.s_addr = htonl(INADDR_ANY);

        if (bind(sock, (struct sockaddr *)&addr,
                 sizeof(addr)) < 0)
            error_exit("bind");

        if (listen(sock, 1) < 0)
            error_exit("listen");

        printf("[SERVER] Waiting for client...\n");

        conn = accept(sock, NULL, NULL);

        if (conn < 0)
            error_exit("accept");

        printf("[SERVER] Client connected!\n");

        close(sock);
    }

    // 클라이언트 모드
    else {
        inet_pton(AF_INET, SERVER_IP, &addr.sin_addr);

        if (connect(sock, (struct sockaddr *)&addr,
                    sizeof(addr)) < 0)
            error_exit("connect");

        conn = sock;

        printf("[CLIENT] Connected to server!\n");
    }

    printf("Chat started. Type /quit to exit.\n");
    fflush(stdout);

    // 부모와 자식 프로세스 생성
    pid_t pid = fork();

    if (pid < 0)
        error_exit("fork");

    // 자식 프로세스 : 메시지 전송
    if (pid == 0) {

        while (fgets(buffer, sizeof(buffer), stdin)) {

            if (strcmp(buffer, "/quit\n") == 0)
                break;

            if (send_all(conn, buffer) < 0)
                break;
        }

        shutdown(conn, SHUT_RDWR);
        close(conn);
        return 0;
    }

    // 부모 프로세스 : 메시지 수신
    else {
        ssize_t n;

        while ((n = recv(conn, buffer,
                         sizeof(buffer) - 1, 0)) > 0) {

            buffer[n] = '\0';

            printf("[Peer] %s", buffer);
            fflush(stdout);
        }

        printf("\nChat ended.\n");

        kill(pid, SIGTERM);
        waitpid(pid, NULL, 0);
        close(conn);
    }

    return 0;
}
