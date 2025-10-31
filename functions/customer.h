#ifndef CUSTOMER_H
#define CUSTOMER_H
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include "utils.h"
#include "constant.h"

// Append transaction to transactions.txt
void append_transaction(const char *uname, const char *type, float amt)
{
    int fd=open("transactions.txt",O_WRONLY|O_CREAT|O_APPEND,0644);
    if(fd<0) 
    return;
    dprintf(fd,"%s,%s,%.2f\n",uname,type,amt);
    close(fd);
}
int user_exists(const char *uname, float *balance) {
    int fd=open("accounts.txt",O_RDONLY);
    if(fd<0) 
    return 0;
    char line[256],c;
    int i=0;
    while(read(fd,&c,1)>0)
    {
        if(c=='\n')
        {
            line[i]='\0';
            char u[50],p[50],role[20],stat[20]; 
            float bal;
            int loggedin;
            if(sscanf(line,"%[^,],%[^,],%[^,],%f,%[^,],%d",u,p,role,&bal,stat,&loggedin)==6)
            {
                if(strcmp(u,uname)==0)
                {
                    if(balance)
                     *balance = bal;
                    close(fd);
                    return 1;
                }
            }
            i=0;
        } 
        else line[i++]=c;
    }
    close(fd);
    return 0;
}


// Append feedback to feedback.txt
void append_feedback(const char *uname, const char *feedback) 
{
    int fd=open("feedback.txt",O_WRONLY|O_CREAT|O_APPEND,0644);
    if (fd<0) 
    return;
    dprintf(fd,"%s,%s\n",uname,feedback);
    close(fd);
}

// Update balance in accounts.txt
void update_balance(const char *uname,float balance)
 {
    int fd=open("accounts.txt",O_RDONLY);
    int tmp=open("temp.txt",O_WRONLY|O_CREAT|O_TRUNC,0644);
    if (fd<0 || tmp<0) 
    { 
        if (fd>=0)
         close(fd);
        if (tmp>=0) 
        close(tmp); 
        return; 
    }

    char line[256]; 
    char c; 
    int i=0;
    while(read(fd,&c,1)>0) 
    {
        if(c=='\n') 
        {
            line[i]='\0';
            char u[50],p[50],role[20],status[20]; 
            float bal; 
            int loggedin;
            if (sscanf(line, "%[^,],%[^,],%[^,],%f,%[^,],%d",u,p,role,&bal,status,&loggedin)==6) 
            {
                if (strcmp(u, uname)==0)
                    dprintf(tmp,"%s,%s,%s,%.2f,%s,%d\n",u,p,role,balance,status,loggedin);
                else
                    dprintf(tmp,"%s\n",line);
            } 
            else dprintf(tmp,"%s\n",line);
            i = 0;
        } 
        else line[i++] = c;
    }
    close(fd); 
    close(tmp);
    rename("temp.txt","accounts.txt");
}

// Update login status (0=logged out, 1=logged in)
void update_login_status(const char *uname, int status) {
    int fd=open("accounts.txt", O_RDONLY);
    int tmp=open("temp.txt", O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (fd<0 || tmp<0)
     { 
        if(fd>=0) 
        close(fd);
        if (tmp>=0) 
        close(tmp); 
        return; }

    char line[256]; 
    char c;
    int i=0;
    while(read(fd,&c,1)>0) 
    {
        if (c =='\n') 
        {
            line[i] ='\0';
            char u[50],p[50],role[20],stat[20]; 
            float bal; 
            int loggedin;
            if(sscanf(line, "%[^,],%[^,],%[^,],%f,%[^,],%d",u,p,role,&bal,stat,&loggedin) == 6)
             {
                if (strcmp(u,uname)==0)
                    dprintf(tmp,"%s,%s,%s,%.2f,%s,%d\n",u,p,role,bal,stat,status);
                else
                    dprintf(tmp,"%s\n",line);
            } 
            else dprintf(tmp,"%s\n",line);
            i = 0;
        } 
        else line[i++]=c;
    }
    close(fd); 
    close(tmp);
    rename("temp.txt","accounts.txt");
}

// Customer login
int customerLogin(int clientSock, char *username) 
{
    char pass[100]; 
    int n;

    write(clientSock,"Enter username: ",16);
    n=safe_read(clientSock,username,50);
    if(n<=0) 
    return 0;

    write(clientSock,"Enter password: ",16);
    n=safe_read(clientSock, pass, sizeof(pass));
    if (n<=0)
    return 0;

    int fd=open("accounts.txt",O_RDONLY);
    if (fd<0) 
    { 
        write(clientSock,"Error opening accounts file.\n",30); 
        return 0; 
    }

    char line[256],ch; 
    int i=0,found=0,already=0;
    while(read(fd,&ch,1)>0) 
    {
        if(ch=='\n') 
        {
            line[i]='\0';
            char u[50],p[50],role[20],status[20]; 
            float bal; 
            int loggedin;
            if(sscanf(line, "%[^,],%[^,],%[^,],%f,%[^,],%d",u,p,role,&bal,status,&loggedin)==6)
            {
                if(strcmp(u, username)==0 && strcmp(p,pass)==0 && strcmp(role,"customer")==0) 
                {
                    if (loggedin==1)
                     { 
                        already=1; 
                        break; 
                    }
                    found=1; 
                    break;
                }
            }
            i=0;
        } 
        else line[i++]=ch;
    }
    close(fd);

    if(already) 
    { 
        write(clientSock,"User already logged in from another session.\n",45); 
        return 0; 
    }
    if (found) 
    { 
        update_login_status(username,1); 
        write(clientSock,"Login successful!\n",18); 
        return 1; 
    }
    write(clientSock,"Invalid username or password.\n",30);
    return 0;
}

// Change customer password
void changeCustomerPassword(const char *uname, int clientSock) {
    char newPass[50];
    write(clientSock,"Enter new password:",19);
    if (safe_read(clientSock,newPass,sizeof(newPass))<=0) 
    return;

    int fd = open("accounts.txt",O_RDONLY);
    int tmp = open("temp.txt",O_WRONLY | O_CREAT | O_TRUNC,0644);
    if (fd<0 || tmp<0) 
    return;

    char line[256],c;
    int i = 0;
    while (read(fd, &c, 1)>0) 
    {
        if (c == '\n')
         {
            line[i] ='\0';
            char u[50],p[50],role[20],status[20]; 
            float bal; 
            int loggedin;
            if (sscanf(line,"%[^,],%[^,],%[^,],%f,%[^,],%d",u,p,role,&bal,status,&loggedin)==6) 
            {
                if (strcmp(u, uname) == 0 && strcmp(role, "customer") == 0)
                    dprintf(tmp, "%s,%s,%s,%.2f,%s,%d\n", u,newPass,role,bal,status,loggedin);
                else 
                dprintf(tmp,"%s\n",line);
            } 
            else 
            dprintf(tmp,"%s\n",line);
            i = 0;
        } 
        else 
        line[i++]=c;
    }

    close(fd); 
    close(tmp);
    rename("temp.txt","accounts.txt");
    write(clientSock,"Password changed successfully.\n",strlen("Password changed successfully.\n"));
}

// Apply for loan
void applyLoan(const char *uname, int clientSock) 
{
    char amtStr[50];
    write(clientSock,"Enter loan amount: ",19);
    if(safe_read(clientSock, amtStr, sizeof(amtStr))<=0) 
    return;

    float amt = atof(amtStr);
    int fd = open("loans.txt", O_WRONLY | O_CREAT | O_APPEND, 0644);
    if (fd < 0) 
    return;

    dprintf(fd, "%s,%.2f,pending\n",uname,amt);
    close(fd);
    write(clientSock, "Loan application submitted (pending).\n",38);
}

// Transfer funds
void transferFunds(const char *uname, int clientSock, float *balance) 
{
    char recvUser[50],amtStr[50];
    write(clientSock,"Enter recipient username: ",27);
    if (safe_read(clientSock, recvUser, sizeof(recvUser))<=0) 
    return;

    write(clientSock,"Enter amount to transfer: ",27);
    if (safe_read(clientSock, amtStr, sizeof(amtStr))<=0) 
    return;

    float amt = atof(amtStr);
    float recvBal = 0;
    if (amt > *balance)
     { write(clientSock, "Insufficient funds.\n", 21); return; }
    if (!user_exists(recvUser, &recvBal)) { write(clientSock, "Recipient does not exist.\n", 27); return; }

    *balance -= amt;
    recvBal += amt;

    update_balance(uname, *balance);
    update_balance(recvUser, recvBal);

    append_transaction(uname, "transfer_sent", amt);
    append_transaction(recvUser, "transfer_received", amt);

    char msg[100];
    sprintf(msg,"Transferred %.2f to %s. New balance: %.2f\n", amt, recvUser, *balance);
    write(clientSock, msg, strlen(msg));
}

// Customer menu handler
void customerHandler(int client) {
    char buffer[256], msg[256], uname[50];
    float balance = 1000.0;
    int n;

    if (!customerLogin(client, uname)) 
    { write(client, "Closing connection.\n", 20); return; }

    // Load balance
    user_exists(uname, &balance);

    while (1) {
        write(client, CUSTOMER_MENU, strlen(CUSTOMER_MENU));
        memset(buffer, 0, sizeof(buffer));
        n = safe_read(client, buffer, sizeof(buffer));
        if (n <= 0) break;

        int choice = atoi(buffer);
        switch (choice) {
            case 1: sprintf(msg, "Your balance: %.2f\n", balance); write(client, msg, strlen(msg)); break;
            case 2: {
                write(client, "Enter amount: ",14);
                n=safe_read(client, buffer, sizeof(buffer));
                if(n<=0) 
                break;
                float amt=atof(buffer);
                balance += amt;
                update_balance(uname, balance);
                append_transaction(uname,"deposit",amt);
                sprintf(msg,"Deposited %.2f. New balance: %.2f\n", amt, balance);
                write(client, msg, strlen(msg));
                break;
            }
            case 3: {
                write(client, "Enter amount: ",14);
                n = safe_read(client, buffer, sizeof(buffer));
                if(n<=0) 
                break;
                float amt = atof(buffer);
                if(amt > balance) write(client, "Insufficient funds.\n", 21);
                else {
                    balance -= amt;
                    update_balance(uname, balance);
                    append_transaction(uname, "withdraw", amt);
                    sprintf(msg,"Withdrawn %.2f. New balance: %.2f\n",amt,balance);
                    write(client, msg, strlen(msg));
                }
                break;
            }
            case 4: transferFunds(uname, client, &balance); 
                    break;
            case 5: applyLoan(uname, client); 
                    break;
            case 6: changeCustomerPassword(uname, client); 
                    break;
            case 7: {
                write(client, "Enter feedback: ", 16);
                if (safe_read(client, buffer, sizeof(buffer)) <= 0) 
                    break;
                append_feedback(uname, buffer);
                write(client,"Feedback submitted.\n",20);
                break;
            }
            case 8: {
                write(client, "\n--- Your Transactions ---\n", 28);
                int fd = open("transactions.txt",O_RDONLY);
                if (fd < 0) { write(client, "No transactions found.\n",24); 
                    break; }
                char line[256], c; int i = 0;
                while (read(fd, &c, 1) > 0) 
                {
                    if (c=='\n') 
                    {
                        line[i] = '\0';
                        if (strncmp(line, uname, strlen(uname)) == 0)
                         {
                            strcat(line, "\n");
                            write(client, line, strlen(line));
                        }
                        i = 0;
                    } else line[i++] = c;
                }
                close(fd);
                break;
            }
            case 9: update_login_status(uname, 0); 
                    write(client, "Logging out...\n", 15); 
                    return;
            case 0: update_login_status(uname, 0); 
                    write(client, "Goodbye.\n", 9); 
                    close(client); 
                    return;
            default: 
                    write(client, "Invalid option.\n", 16); 
                    break;
        }
    }
    update_login_status(uname,0);
}
#endif
