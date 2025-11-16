#include <stdio.h>   //printf,perror
#include <stdlib.h>   //exit,atoi
#include <string.h> 
#include <unistd.h> //read,write,close
#include <fcntl.h> //file control system call
#include <sys/types.h> 
#include <sys/socket.h>//bind(),listen(),accept...
#include <netinet/in.h> //sockaddr_in,htons
#include <errno.h>
#include "./functions/constant.h" // LOGIN menu...
#include "./functions/admin.h"  //function admin
#include "./functions/employee.h" //function  employee
#include "./functions/manager.h" //function  manager
#include "./functions/customer.h"//function customer

void error(const char *msg) 
{
    perror(msg);
    exit(1);
}

void handleClient(int sockfd) 
{
    char readBuf[1024],writeBuf[1024];
    int readBytes,writeBytes,choice;
    // Send login menu
    writeBytes=write(sockfd,LOGIN_MENU,strlen(LOGIN_MENU));
    if(writeBytes==-1) 
    error("Error sending login menu");
    //Clear read buffer and read client's response (role choice)
    bzero(readBuf,sizeof(readBuf));
    readBytes=read(sockfd,readBuf,sizeof(readBuf));
    if(readBytes<=0) 
    error("Error reading role choice");

    choice=atoi(readBuf);// Convert the received string to integer
    switch(choice)
     {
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
            write(sockfd,"Invalid choice. Closing connection.$",37);
            break;
    }
    
}

int main() {
    int sockfd,newsockfd,portno=8081;
    struct sockaddr_in serv_addr, cli_addr;
    socklen_t clilen=sizeof(cli_addr);

    sockfd=socket(AF_INET,SOCK_STREAM,0);
    if(sockfd<0) 
    error("Socket creation failed");

    bzero((char*)&serv_addr,sizeof(serv_addr));
    serv_addr.sin_family=AF_INET;//IPv4
    serv_addr.sin_addr.s_addr=INADDR_ANY;//listen on all interfaces
    serv_addr.sin_port=htons(portno);//convert port to network byte order

    if(bind(sockfd,(struct sockaddr*)&serv_addr,sizeof(serv_addr))<0)
     error("Bind failed");

    printf("Server running at port %d\n",portno);
    listen(sockfd,5);//5 pending connections allowed

    while(1) 
    {
        newsockfd=accept(sockfd,(struct sockaddr*)&cli_addr,&clilen);
        if(newsockfd<0) 
        error("Accept failed");

        if(!fork()) 
        {
            close(sockfd);//child doesn't need the listening socket
            handleClient(newsockfd);
            close(newsockfd);
            exit(0);
        }
        close(newsockfd); // Parent continues: close the connected socket (child handles it)
    }
    close(sockfd);
    return 0;
}
