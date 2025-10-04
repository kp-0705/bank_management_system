#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <arpa/inet.h>
#include <sys/select.h>

#define PORT 8080

int main() {
    int sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock < 0) {
        perror("Socket creation failed");
        return 1;
    }

    struct sockaddr_in servaddr;
    servaddr.sin_family = AF_INET;
    servaddr.sin_port = htons(PORT);
    inet_pton(AF_INET, "127.0.0.1", &servaddr.sin_addr);

    if (connect(sock, (struct sockaddr*)&servaddr, sizeof(servaddr)) < 0) {
        perror("Connection failed");
        close(sock);
        return 1;
    }

    char buffer[1024];
    fd_set readfds;
    int n;

   while (1) {
    FD_ZERO(&readfds);
    FD_SET(sock, &readfds);
    FD_SET(STDIN_FILENO, &readfds);
    int maxfd = sock > STDIN_FILENO ? sock : STDIN_FILENO;

    if (select(maxfd + 1, &readfds, NULL, NULL, NULL) < 0) {
        perror("select error");
        break;
    }

    // Server output
    if (FD_ISSET(sock, &readfds)) {
        n = read(sock, buffer, sizeof(buffer)-1);
        if (n <= 0) {
            printf("\nServer closed connection.\n");
            break;
        }
        buffer[n] = '\0';
        printf("%s", buffer);
        fflush(stdout); // important
    }

    // User input
    if (FD_ISSET(STDIN_FILENO, &readfds)) {
        if (fgets(buffer, sizeof(buffer), stdin) != NULL) {
            buffer[strcspn(buffer, "\n")] = '\0';
            write(sock, buffer, strlen(buffer));
        }
    }
}


    close(sock);
    return 0;
}
