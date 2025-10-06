#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <errno.h>

void error(const char *msg) {
    perror(msg);
    exit(1);
}

void handleServer(int sockfd) {
    char readBuf[1024], writeBuf[1024];
    int readBytes, writeBytes;

    while(1) {
        bzero(readBuf, sizeof(readBuf));

        // Read message from server
        readBytes = read(sockfd, readBuf, sizeof(readBuf));
        if(readBytes == -1) {
            error("Error reading from server");
        } else if(readBytes == 0) {
            printf("\nServer closed the connection.\n");
            break;
        }

        // '$' means: final message, close connection
        if(strchr(readBuf, '$') != NULL) {
            readBuf[strcspn(readBuf, "$")] = '\0';
            printf("\n%s\n", readBuf);
            break;
        }

        // '^' means: skip user input, just acknowledge
        if(strchr(readBuf, '^') != NULL) {
            readBuf[strcspn(readBuf, "^")] = '\0';
            printf("\n%s", readBuf);
            writeBytes = write(sockfd, "^", 1);
            if(writeBytes == -1) error("Error writing to server");
            continue;
        }

        // Normal case: server expects input
        printf("\n%s", readBuf);
        bzero(writeBuf, sizeof(writeBuf));

        // === FIX: use fgets instead of scanf ===
        if(fgets(writeBuf, sizeof(writeBuf), stdin) != NULL){
            writeBuf[strcspn(writeBuf, "\n")] = 0; // remove newline
        }

        writeBytes = write(sockfd, writeBuf, strlen(writeBuf));
        if(writeBytes == -1) {
            error("Error writing to server");
            break;
        }
    }
}

int main() {
    int sockfd, portno = 8081;
    struct sockaddr_in serv_addr;

    sockfd = socket(AF_INET, SOCK_STREAM, 0);
    if(sockfd < 0)
        error("Error opening socket");

    serv_addr.sin_family = AF_INET;
    serv_addr.sin_port = htons(portno);
    serv_addr.sin_addr.s_addr = inet_addr("127.0.0.1");  // localhost

    if(connect(sockfd, (struct sockaddr*)&serv_addr, sizeof(serv_addr)) < 0)
        error("Connection failed");

    printf("Connected to Banking Management Server on port %d\n", portno);

    handleServer(sockfd);

    close(sockfd);
    printf("\nDisconnected from server.\n");
    return 0;
}
