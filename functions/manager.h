#ifndef MANAGER_H
#define MANAGER_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include "utils.h"

// ✅ Update login status (0=logged out, 1=logged in)
void update_manager_login_status(const char *uname, int status) {
    int fd = open("accounts.txt", O_RDONLY);
    int tmp = open("temp.txt", O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if(fd < 0 || tmp < 0){ if(fd>=0) close(fd); if(tmp>=0) close(tmp); return; }

    char line[256], c; int i=0;
    while(read(fd,&c,1)>0){
        if(c=='\n'){
            line[i]='\0';
            char u[50], p[50], role[20], stat[20]; float bal; int loggedin;
            if(sscanf(line,"%[^,],%[^,],%[^,],%f,%[^,],%d", u,p,role,&bal,stat,&loggedin)==6){
                if(strcmp(u,uname)==0)
                    dprintf(tmp,"%s,%s,%s,%.2f,%s,%d\n",u,p,role,bal,stat,status);
                else dprintf(tmp,"%s\n",line);
            } else dprintf(tmp,"%s\n",line);
            i=0;
        } else line[i++]=c;
    }
    close(fd); close(tmp);
    rename("temp.txt","accounts.txt");
}

// ✅ Manager login
int managerLogin(int clientSock, char *username){
    char pass[50];
    write(clientSock,"Enter username: ",16);
    if(safe_read(clientSock,username,50)<=0) return 0;

    write(clientSock,"Enter password: ",16);
    if(safe_read(clientSock,pass,50)<=0) return 0;

    int fd=open("accounts.txt",O_RDONLY);
    if(fd<0) return 0;

    char line[256], c; int i=0, found=0, already=0;
    while(read(fd,&c,1)>0){
        if(c=='\n'){
            line[i]='\0';
            char u[50], p[50], role[20], stat[20]; float bal; int loggedin;
            if(sscanf(line,"%[^,],%[^,],%[^,],%f,%[^,],%d",u,p,role,&bal,stat,&loggedin)==6){
                if(strcmp(u,username)==0 && strcmp(p,pass)==0 && strcmp(role,"manager")==0){
                    if(loggedin==1){ already=1; break; }
                    found=1; break;
                }
            }
            i=0;
        } else line[i++]=c;
    }
    close(fd);

    if(already){
        write(clientSock,"User already logged in.\n",25);
        return 0;
    }

    if(found){
        update_manager_login_status(username,1);
        write(clientSock,"Login successful!\n",18);
        return 1;
    } else {
        write(clientSock,"Invalid credentials.\n",22);
        return 0;
    }
}

// ✅ Activate/Deactivate Customer Accounts
void toggleCustomerStatus(int clientSock){
    char uname[50], status[50];
    write(clientSock,"Enter customer username: ",25);
    if(safe_read(clientSock,uname,sizeof(uname))<=0) return;

    write(clientSock,"Enter new status (active/inactive): ",36);
    if(safe_read(clientSock,status,sizeof(status))<=0) return;

    int fd=open("accounts.txt",O_RDONLY);
    int tmp=open("temp.txt",O_WRONLY|O_CREAT|O_TRUNC,0644);
    if(fd<0||tmp<0) return;

    char line[256], c; int i=0, found=0;
    while(read(fd,&c,1)>0){
        if(c=='\n'){
            line[i]='\0';
            char u[50], p[50], role[20], stat[20]; float bal; int loggedin;
            if(sscanf(line,"%[^,],%[^,],%[^,],%f,%[^,],%d",u,p,role,&bal,stat,&loggedin)==6){
                if(strcmp(u,uname)==0 && strcmp(role,"customer")==0){
                    dprintf(tmp,"%s,%s,%s,%.2f,%s,%d\n",u,p,role,bal,status,loggedin);
                    found=1;
                } else dprintf(tmp,"%s\n",line);
            } else dprintf(tmp,"%s\n",line);
            i=0;
        } else line[i++]=c;
    }
    close(fd); close(tmp);
    rename("temp.txt","accounts.txt");

    if(found)
        write(clientSock,"Customer status updated successfully.\n",38);
    else
        write(clientSock,"Customer not found.\n",21);
}

// ✅ Assign Loan Application to Employee
void assignLoan(int clientSock){
    char uname[50], emp[50];
    write(clientSock,"Enter customer username to assign: ",35);
    if(safe_read(clientSock,uname,sizeof(uname))<=0) return;

    write(clientSock,"Enter employee username: ",strlen("Enter employee username: "));
    if(safe_read(clientSock,emp,sizeof(emp))<=0) return;

    int fd=open("loans.txt",O_RDONLY);
    int tmp=open("temp.txt",O_WRONLY|O_CREAT|O_TRUNC,0644);
    if(fd<0||tmp<0) return;

    char line[256], c; int i=0, found=0;
    while(read(fd,&c,1)>0){
        if(c=='\n'){
            line[i]='\0';
            char u[50], status[20]; float amt;
            if(sscanf(line,"%[^,],%f,%[^,]",u,&amt,status)==3){
                if(strcmp(u,uname)==0){
                    dprintf(tmp,"%s,%.2f,%s,%s\n",u,amt,status,emp);
                    found=1;
                } else dprintf(tmp,"%s\n",line);
            } else dprintf(tmp,"%s\n",line);
            i=0;
        } else line[i++]=c;
    }
    close(fd); close(tmp);
    rename("temp.txt","loans.txt");

    if(found)
        write(clientSock,"Loan assigned to employee successfully.\n",40);
    else
        write(clientSock,"No loan found for given customer.\n",strlen("No loan found for given customer.\n"));
}

// ✅ View Customer Feedback
void viewFeedback(int clientSock){
    int fd=open("feedback.txt",O_RDONLY);
    if(fd<0){ write(clientSock,"No feedback found.\n",20); return; }

    char line[256], c; int i=0;
    write(clientSock,"\n--- Customer Feedback ---\n",27);
    while(read(fd,&c,1)>0){
        if(c=='\n'){
            line[i]='\0';
            write(clientSock,line,strlen(line));
            write(clientSock,"\n",1);
            i=0;
        } else line[i++]=c;
    }
    close(fd);
}

// ✅ Change manager password
void changeManagerPassword(const char *uname, int clientSock){
    char newPass[50];
    write(clientSock,"Enter new password: ",20);
    if(safe_read(clientSock,newPass,sizeof(newPass))<=0) return;

    int fd=open("accounts.txt",O_RDONLY);
    int tmp=open("temp.txt",O_WRONLY|O_CREAT|O_TRUNC,0644);
    if(fd<0||tmp<0) return;

    char line[256], c; int i=0;
    while(read(fd,&c,1)>0){
        if(c=='\n'){
            line[i]='\0';
            char u[50], p[50], role[20], stat[20]; float bal; int loggedin;
            if(sscanf(line,"%[^,],%[^,],%[^,],%f,%[^,],%d",u,p,role,&bal,stat,&loggedin)==6){
                if(strcmp(u,uname)==0 && strcmp(role,"manager")==0)
                    dprintf(tmp,"%s,%s,%s,%.2f,%s,%d\n",u,newPass,role,bal,stat,loggedin);
                else dprintf(tmp,"%s\n",line);
            } else dprintf(tmp,"%s\n",line);
            i=0;
        } else line[i++]=c;
    }
    close(fd); close(tmp);
    rename("temp.txt","accounts.txt");
    write(clientSock,"Password changed successfully.\n",32);
}

// ✅ Manager menu handler with 0.Exit
void managerHandler(int clientSock){
    char uname[50], buffer[256];

    if(!managerLogin(clientSock,uname)) return;

    while(1){
        write(clientSock,MANAGER_MENU,strlen(MANAGER_MENU));
        if(safe_read(clientSock,buffer,sizeof(buffer))<=0) break;

        int choice=atoi(buffer);
        switch(choice){
            case 1: toggleCustomerStatus(clientSock); break;
            case 2: assignLoan(clientSock); break;
            case 3: viewFeedback(clientSock); break;
            case 4: changeManagerPassword(uname,clientSock); break;
            case 5:
                update_manager_login_status(uname,0);
                write(clientSock,"Logging out...\n",15);
                return;
            case 0:
                update_manager_login_status(uname,0);
                write(clientSock,"Exiting...\n",11);
                close(clientSock);
                return;
            default:
                write(clientSock,"Invalid choice.\n",17);
                break;
        }
    }
    update_manager_login_status(uname,0);
}

#endif
