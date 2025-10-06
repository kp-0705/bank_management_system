#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <errno.h>
#include "./functions/constant.h"
#include "./functions/admin.h"
#include "./functions/employee.h"
#include "./functions/manager.h"
#include "./functions/customer.h"

void error(const char *msg) {
    perror(msg);
    exit(1);
}

void handleClient(int sockfd) {
    char readBuf[1024], writeBuf[1024];
    int readBytes, writeBytes, choice;

    // Send login menu
    writeBytes = write(sockfd, LOGIN_MENU, strlen(LOGIN_MENU));
    if(writeBytes == -1) error("Error sending login menu");

    // Read user role
    bzero(readBuf, sizeof(readBuf));
    readBytes = read(sockfd, readBuf, sizeof(readBuf));
    if(readBytes <= 0) error("Error reading role choice");

    choice = atoi(readBuf);
    switch(choice) {
        case 1:
            adminHandler(sockfd);
             printf("\nADMIN disconnected.\n");
            break;
        case 2:
            employeeHandler(sockfd);
            printf("\nEMPLOYEE disconnected.\n");
            break;
        case 3:
            managerHandler(sockfd);
            printf("\nMANAGER disconnected.\n");
            break;
        case 4:
            customerHandler(sockfd);
            printf("\nCUSTOMER disconnected.\n");
            break;
        default:
            write(sockfd, "Invalid choice. Closing connection.$", 37);
            break;
    }
    
}

int main() {
    int sockfd, newsockfd, portno = 8081;
    struct sockaddr_in serv_addr, cli_addr;
    socklen_t clilen = sizeof(cli_addr);

    sockfd = socket(AF_INET, SOCK_STREAM, 0);
    if(sockfd < 0) error("Socket creation failed");

    bzero((char*)&serv_addr, sizeof(serv_addr));
    serv_addr.sin_family = AF_INET;
    serv_addr.sin_addr.s_addr = INADDR_ANY;
    serv_addr.sin_port = htons(portno);

    if(bind(sockfd, (struct sockaddr*)&serv_addr, sizeof(serv_addr)) < 0)
        error("Bind failed");

    printf("Server running at port %d\n", portno);
    listen(sockfd, 5);

    while(1) {
        newsockfd = accept(sockfd, (struct sockaddr*)&cli_addr, &clilen);
        if(newsockfd < 0) error("Accept failed");

        if(!fork()) {
            close(sockfd);
            handleClient(newsockfd);
            close(newsockfd);
            exit(0);
        }
        close(newsockfd);
    }
    close(sockfd);
    return 0;
}
