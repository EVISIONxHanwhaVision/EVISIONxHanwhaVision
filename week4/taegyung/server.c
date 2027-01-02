/* Multi-process chat server. Usage: ./server 9000
 *
 *   client A --socket-- child A --+
 *   client B --socket-- child B --+--pipes-- parent (owns the member list)
 *   client C --socket-- child C --+
 *
 * One child serves one client. Children cannot see each other's memory,
 * so every message goes child -> parent -> all other children.
 *
 * TODO 1~4를 번호 순서대로 채우세요. 하나 채울 때마다 검사가 한 단계씩 더 통과합니다.
 */
#include <ctype.h>
#include <errno.h>
#include <fcntl.h>
#include <netinet/in.h>
#include <poll.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/wait.h>
#include <unistd.h>

#define MAX_CLIENTS 10
#define NICK_MAX 16
#define LINE_MAX_LEN 512            /* one message, newline included */

enum { MSG_JOIN, MSG_TEXT };

/* What travels through the pipes. It is smaller than PIPE_BUF (4096),
 * so one write() is never mixed with another. */
struct packet {
    int type;
    char nick[NICK_MAX + 1];
    char text[LINE_MAX_LEN + NICK_MAX + 16];
};

struct client {
    int used;
    pid_t pid;
    int from_child;                 /* parent reads what the child sends */
    int to_child;                   /* parent writes, the child reads */
    char nick[NICK_MAX + 1];        /* empty until the client has joined */
};

static struct client clients[MAX_CLIENTS];
static volatile sig_atomic_t stop;

static void die(const char* msg) { perror(msg); exit(1); }
static void on_stop(int sig) { (void)sig; stop = 1; }

static void on_child_exit(int sig)
{
    (void)sig;
    /* TODO 4: 끝난 자식을 정리해 좀비 프로세스를 없애세요.
     * 여러 자식이 한꺼번에 끝날 수 있으니, waitpid(-1, NULL, WNOHANG)이
     * 0보다 큰 값을 돌려주는 동안 계속 반복합니다. */

    while (waitpid(-1, NULL, WNOHANG) > 0)
        ;
}

static void set_signal(int sig, void (*handler)(int))
{
    struct sigaction sa;
    memset(&sa, 0, sizeof sa);
    sa.sa_handler = handler;
    sigemptyset(&sa.sa_mask);
    sigaction(sig, &sa, NULL);
}

static int write_all(int fd, const char* buf, size_t len)
{
    while (len > 0) {
        ssize_t n = write(fd, buf, len);
        if (n < 0 && errno == EINTR) continue;
        if (n <= 0) return -1;
        buf += n;
        len -= (size_t)n;
    }
    return 0;
}

/* ---------------------------------------------------------------- child */

static int valid_nick(const char* s)
{
    size_t len = strlen(s);
    if (len == 0 || len > NICK_MAX) return 0;
    for (; *s; s++)
        if (!isalnum((unsigned char)*s)) return 0;
    return 1;
}

/* Handle one line from the client. Returns -1 to end the connection. */
static int handle_line(int sock, int to_parent, char* nick, const char* line)
{
    struct packet p;
    memset(&p, 0, sizeof p);
    if (nick[0] == '\0') {          /* the first line is the nickname */
        if (!valid_nick(line)) {
            const char* msg = "invalid nickname\n";
            write_all(sock, msg, strlen(msg));
            return -1;
        }
        snprintf(nick, NICK_MAX + 1, "%s", line);
        p.type = MSG_JOIN;
    }
    else {
        p.type = MSG_TEXT;
        snprintf(p.text, sizeof p.text, "%s", line);
    }
    snprintf(p.nick, sizeof p.nick, "%s", nick);
    return write_all(to_parent, (const char*)&p, sizeof p);
}

static void child_main(int sock, int from_parent, int to_parent)
{
    char nick[NICK_MAX + 1] = "";
    char buf[LINE_MAX_LEN];
    size_t used = 0;
    struct pollfd fds[2] = {
        {.fd = sock, .events = POLLIN },
        {.fd = from_parent, .events = POLLIN },
    };

    for (;;) {
        if (poll(fds, 2, -1) < 0) {
            if (errno == EINTR) continue;
            return;
        }
        if (fds[1].revents) {       /* the parent has something to show */
            struct packet p;
            if (read(from_parent, &p, sizeof p) != (ssize_t)sizeof p) return;
            if (write_all(sock, p.text, strlen(p.text)) < 0) return;
        }
        if (fds[0].revents) {       /* the client typed something, or left */
            ssize_t n = read(sock, buf + used, sizeof buf - used);
            if (n <= 0) return;
            used += (size_t)n;
            /* TCP has no message boundaries: cut the bytes at each newline */
            char* start = buf, * nl;
            while ((nl = memchr(start, '\n', used - (size_t)(start - buf)))) {
                *nl = '\0';
                if (nl > start && nl[-1] == '\r') nl[-1] = '\0';
                if (handle_line(sock, to_parent, nick, start) < 0) return;
                start = nl + 1;
            }
            used -= (size_t)(start - buf);
            memmove(buf, start, used);
            if (used == sizeof buf) return;     /* line is too long */
        }
    }
}

/* --------------------------------------------------------------- parent */

static void remove_client(int i);

/* Send text to every joined client except number `skip` */
static void broadcast(int skip, const char* text)
{
    struct packet p;
    memset(&p, 0, sizeof p);
    p.type = MSG_TEXT;
    snprintf(p.text, sizeof p.text, "%s", text);
    for (int i = 0; i < MAX_CLIENTS; i++) {
        ssize_t sent = sizeof p;
        /* TODO 2: 받을 사람이 아니면 continue로 건너뛰세요. 건너뛸 경우는 세 가지입니다.
         * 보낸 사람 본인일 때 (i가 skip과 같을 때)
         * 빈 자리일 때 (clients[i].used가 0일 때)
         * 아직 닉네임을 정하지 않았을 때 (clients[i].nick[0]이 '\0'일 때)
         * 그런 다음 write()로 clients[i].to_child에 p를 보내세요. (예: write(fd, &p, sizeof p))
         * write()가 돌려준 값을 sent에 저장합니다. */
         /* This pipe is non-blocking: a client that stopped reading fills it up,
          * and is dropped instead of freezing everyone else. */

        if (i == skip || clients[i].used == 0 || clients[i].nick[0] == '\0') continue;
        sent = write(clients[i].to_child, &p, sizeof p);
        
        if (sent != (ssize_t)sizeof p) kill(clients[i].pid, SIGKILL);
    }
}

static void remove_client(int i)
{
    char text[NICK_MAX + 16];
    int joined = clients[i].nick[0] != '\0';
    snprintf(text, sizeof text, "* %s left\n", clients[i].nick);
    close(clients[i].from_child);
    close(clients[i].to_child);
    clients[i].used = 0;
    if (joined) {
        printf("%s", text);
        broadcast(-1, text);
    }
}

static void handle_packet(int i)
{
    struct packet p;
    ssize_t n = read(clients[i].from_child, &p, sizeof p);
    if (n < 0 && errno == EINTR) return;
    if (n != (ssize_t)sizeof p) {   /* the child is gone */
        remove_client(i);
        return;
    }
    char text[sizeof p.text];
    if (p.type == MSG_JOIN) {
        memcpy(clients[i].nick, p.nick, sizeof p.nick);
        snprintf(text, sizeof text, "* %s joined\n", p.nick);
    }
    else {
        snprintf(text, sizeof text, "%s: %.*s\n", p.nick, LINE_MAX_LEN, p.text);
    }
    printf("%s", text);
    broadcast(i, text);
}

static void accept_client(int listen_fd)
{
    int sock = accept(listen_fd, NULL, NULL);
    if (sock < 0) return;

    pid_t pid = -1;
    int slot = 0;
    while (slot < MAX_CLIENTS && clients[slot].used) slot++;
    int up[2], down[2];             /* up: child -> parent, down: parent -> child */
    if (slot == MAX_CLIENTS) {
        const char* msg = "server is full\n";
        write_all(sock, msg, strlen(msg));
        close(sock);
        return;
    }
    if (pipe(up) < 0) { close(sock); return; }
    if (pipe(down) < 0) { close(up[0]); close(up[1]); close(sock); return; }

    // TODO 1: 접속자를 맡을 자식 프로세스를 만드세요.
    pid = fork();

    if (pid < 0) {
        close(up[0]); close(up[1]); close(down[0]); close(down[1]); close(sock);
        return;
    }
    if (pid == 0) {                 /* child: serve this one client */
        set_signal(SIGINT, SIG_DFL);
        set_signal(SIGTERM, SIG_DFL);
        close(listen_fd);
        for (int i = 0; i < MAX_CLIENTS; i++)       /* pipes of the other clients */
            if (clients[i].used) {
                close(clients[i].from_child);
                close(clients[i].to_child);
            }
        /* TODO 3: 자식이 쓰지 않는 파이프 끝을 닫으세요. (부모 쪽에도 TODO 3이 하나 더 있습니다)
         * 자식은 down[0]에서 읽고 up[1]에 씁니다. 그럼 나머지 둘은? */
        close(down[1]);   // 부모가 쓰는 끝
        close(up[0]);     // 부모가 읽는 끝

        child_main(sock, down[0], up[1]);
        exit(0);
    }
    /* TODO 3: 부모가 쓰지 않는 것 세 개를 닫으세요.
     * 부모는 up[0]에서 읽고 down[1]에 씁니다. client와의 대화(sock)도 자식이 맡습니다.
     * 닫지 않으면 client가 나가도 서버가 알아차리지 못합니다. */
    close(up[1]);     // 자식이 쓰는 끝
    close(down[0]);   // 자식이 읽는 끝
    close(sock);      // 클라이언트와의 대화는 자식 담당

    fcntl(down[1], F_SETFL, O_NONBLOCK);
    clients[slot].used = 1;
    clients[slot].pid = pid;
    clients[slot].from_child = up[0];
    clients[slot].to_child = down[1];
    clients[slot].nick[0] = '\0';
}

static int open_server(int port)
{
    int fd = socket(AF_INET, SOCK_STREAM, 0);
    if (fd < 0) die("socket");
    int on = 1;
    setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &on, sizeof on);
    struct sockaddr_in addr = {
        .sin_family = AF_INET,
        .sin_port = htons((unsigned short)port),
        .sin_addr.s_addr = htonl(INADDR_ANY),
    };
    if (bind(fd, (struct sockaddr*)&addr, sizeof addr) < 0) die("bind");
    if (listen(fd, 16) < 0) die("listen");
    return fd;
}

int main(int argc, char* argv[])
{
    int port = argc == 2 ? atoi(argv[1]) : 0;
    if (port <= 0 || port > 65535) {
        fprintf(stderr, "Usage: %s PORT\n", argv[0]);
        return 1;
    }
    setvbuf(stdout, NULL, _IOLBF, 0);
    set_signal(SIGPIPE, SIG_IGN);   /* a lost client must not kill the server */
    set_signal(SIGCHLD, on_child_exit);
    set_signal(SIGINT, on_stop);
    set_signal(SIGTERM, on_stop);

    int listen_fd = open_server(port);
    printf("Listening on port %d (pid %d)\n", port, (int)getpid());

    while (!stop) {
        /* fds[0] is the listening socket, fds[1..] are pipes from the children */
        struct pollfd fds[MAX_CLIENTS + 1];
        int owner[MAX_CLIENTS + 1];
        int count = 1;
        fds[0] = (struct pollfd){ .fd = listen_fd, .events = POLLIN };
        for (int i = 0; i < MAX_CLIENTS; i++)
            if (clients[i].used) {
                fds[count] = (struct pollfd){ .fd = clients[i].from_child, .events = POLLIN };
                owner[count++] = i;
            }
        if (poll(fds, (nfds_t)count, -1) < 0) continue;     /* a signal arrived */
        for (int k = 1; k < count; k++)
            if (fds[k].revents) handle_packet(owner[k]);
        if (fds[0].revents) accept_client(listen_fd);
    }
    printf("Server stopped\n");
    return 0;                       /* pipes close, so the children exit too */
}