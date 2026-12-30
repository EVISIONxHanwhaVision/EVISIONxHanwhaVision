/* TCP echo client. Usage: ./client central */
#include <netdb.h>
#include <stdio.h>
#include <sys/socket.h>
#include <unistd.h>

int main(int argc, char *argv[])
{
    if (argc != 2) { fprintf(stderr, "Usage: %s SERVER_NAME\n", argv[0]); return 1; }

    struct addrinfo hints = { .ai_family = AF_INET, .ai_socktype = SOCK_STREAM }, *res;
    int err = getaddrinfo(argv[1], "9000", &hints, &res);
    if (err) { fprintf(stderr, "Address error: %s\n", gai_strerror(err)); return 1; }

    int fd = socket(res->ai_family, res->ai_socktype, res->ai_protocol);
    if (fd < 0 || connect(fd, res->ai_addr, res->ai_addrlen) < 0) { perror("connect"); return 1; }
    freeaddrinfo(res);

    /* TCP has no message boundaries, so we read up to a newline (\n) ourselves */
    FILE *in = fdopen(dup(fd), "r"), *out = fdopen(fd, "w");
    if (!in || !out) { perror("fdopen"); return 1; }
    char line[1024];
    while (fgets(line, sizeof line, stdin)) {
        if (fputs(line, out) == EOF || fflush(out) == EOF) break;
        if (!fgets(line, sizeof line, in)) { fprintf(stderr, "Server closed the connection\n"); return 1; }
        printf("server: %s", line);
    }
    fclose(out);
    fclose(in);
    return 0;
}
