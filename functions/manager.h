#ifndef MANAGER_H
#define MANAGER_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include "utils.h"

// (0=logged out, 1=logged in)
void update_manager_login_status(const char *uname, int status) 
{
    int fd = open("accounts.txt", O_RDONLY);
    int tmp = open("temp.txt", O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if(fd < 0 || tmp < 0){ if(fd>=0) close(fd); if(tmp>=0) close(tmp); return; }

    char line[256], c; int i=0;
    while(read(fd,&c,1)>0){
        if(c=='\n'){
            line[i]='\0';
            char u[50], p[50], role[20], stat[20]; float bal; int loggedin;
            if(sscanf(line,"%[^,],%[^,],%[^,],%f,%[^,],%d", u,p,role,&bal,stat,&loggedin)==6)
            {
                if(strcmp(u,uname)==0)
                    dprintf(tmp,"%s,%s,%s,%.2f,%s,%d\n",u,p,role,bal,stat,status);
                else 
                dprintf(tmp,"%s\n",line);
            } 
            else 
            dprintf(tmp,"%s\n",line);
            i=0;
        } 
        else 
        line[i++]=c;
    }
    close(fd); 
    close(tmp);
    rename("temp.txt","accounts.txt");
}


int managerLogin(int clientSock, char *username)
{
    char pass[50];
    write(clientSock,"Enter username: ",16);
    if(safe_read(clientSock,username,50)<=0) 
    return 0;

    write(clientSock,"Enter password: ",16);
    if(safe_read(clientSock,pass,50)<=0) 
    return 0;

    int fd=open("accounts.txt",O_RDONLY);
    if(fd<0) 
    return 0;

    char line[256], c; 
    int i=0, found=0, already=0;
    while(read(fd,&c,1)>0)
    {
        if(c=='\n')
        {
            line[i]='\0';
            char u[50], p[50], role[20], stat[20]; 
            float bal; int loggedin;
            if(sscanf(line,"%[^,],%[^,],%[^,],%f,%[^,],%d",u,p,role,&bal,stat,&loggedin)==6){
                if(strcmp(u,username)==0 && strcmp(p,pass)==0 && strcmp(role,"manager")==0){
                    if(loggedin==1)
                    { already=1; 
                        break; }
                    found=1; 
                    break;
                }
            }
            i=0;
        } 
        else line[i++]=c;
    }
    close(fd);

    if(already)
    {
        write(clientSock,"User already logged in.\n",25);
        return 0;
    }

    if(found)
    {
        update_manager_login_status(username,1);
        write(clientSock,"Login successful!\n",18);
        return 1;
    } 
    else 
    {
        write(clientSock,"Invalid credentials.\n",22);
        return 0;
    }
}

void toggleCustomerStatus(int clientSock) {
    //  Show all customers ---
    int fd = open("accounts.txt", O_RDONLY);
    if(fd < 0) {
        write(clientSock, "Error opening accounts file.\n", 29);
        return;
    }

    write(clientSock, "Existing customers:\n", 20);

    char line[256], c; 
    int i = 0;
    while(read(fd, &c, 1) > 0) {
        if(c == '\n') {
            line[i] = '\0';
            char u[50], p[50], role[20], stat[20]; float bal; int loggedin;
            if(sscanf(line, "%[^,],%[^,],%[^,],%f,%[^,],%d", u, p, role, &bal, stat, &loggedin) == 6) {
                if(strcmp(role, "customer") == 0) {
                    dprintf(clientSock, "Username: %s, Status: %s\n", u, stat);
                }
            }
            i = 0;
        } else line[i++] = c;
    }
    close(fd);

    // Ask for username and new status ---
    char uname[50], status[50];
    write(clientSock, "\nEnter customer username to update: ", 36);
    if(safe_read(clientSock, uname, sizeof(uname)) <= 0) 
    return;

    write(clientSock, "Enter new status (active/inactive): ", 36);
    if(safe_read(clientSock, status, sizeof(status)) <= 0) 
    return;

    //Update the status ---
    fd = open("accounts.txt", O_RDONLY);
    int tmp = open("temp.txt", O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if(fd < 0 || tmp < 0) return;

    i = 0; 
    int found = 0;
    while(read(fd, &c, 1) > 0) {
        if(c == '\n') 
        {
            line[i] = '\0';
            char u[50], p[50], role[20], stat[20]; 
            float bal; 
            int loggedin;
            if(sscanf(line, "%[^,],%[^,],%[^,],%f,%[^,],%d", u, p, role, &bal, stat, &loggedin) == 6) 
            {
                if(strcmp(u, uname) == 0 && (strcmp(role, "customer") == 0 || strcmp(role, "employee") == 0 )) 
                {
                    dprintf(tmp, "%s,%s,%s,%.2f,%s,%d\n", u, p, role, bal, status, loggedin);
                    found = 1;
                } else 
                {
                    dprintf(tmp, "%s\n", line);
                }
            } 
            else {
                dprintf(tmp, "%s\n", line);
            }
            i = 0;
        } 
        else line[i++] = c;
    }

    close(fd); 
    close(tmp);
    rename("temp.txt", "accounts.txt");

    if(found)
        write(clientSock, "Customer status updated successfully.\n",strlen("Customer status updated successfully.\n"));
    else
        write(clientSock, "Customer not found.\n",strlen("Customer not found.\n"));
}

void assignLoan(int clientSock) {
    char cust[50], emp[50];
    write(clientSock, "Enter customer username to assign: ", 35);
    if(safe_read(clientSock, cust, sizeof(cust)) <= 0) 
    return;

    write(clientSock, "Enter employee username: ", 25);
    if(safe_read(clientSock, emp, sizeof(emp)) <= 0) 
    return;

    int fd = open("loans.txt", O_RDONLY);
    int tmp = open("temp.txt", O_WRONLY | O_CREAT | O_TRUNC,0644);
    if(fd<0 || tmp<0) 
    return;

    char line[256],c;
    int i = 0,found = 0;

    while(read(fd, &c, 1)>0) 
    {
        if(c == '\n') {
            line[i] = '\0';
            char loanID[50], customer[50], status[20], assignedEmp[50];
            float amt;

            // Correct sscanf for 5 fields
            if(sscanf(line, "%[^,],%[^,],%f,%[^,],%[^,]", loanID, customer, &amt, status, assignedEmp) == 5) {
                if(strcmp(customer, cust) == 0) {
                    dprintf(tmp, "%s,%s,%.2f,%s,%s\n", loanID, customer, amt, status, emp);
                    found = 1;
                } 
                else {
                    dprintf(tmp, "%s\n", line);
                }
            }
             else {
                dprintf(tmp, "%s\n", line); // if parsing fails, keep original line
            }
            i = 0;
        } 
        else {
            line[i++] = c;
        }
    }

    close(fd);
    close(tmp);
    rename("temp.txt", "loans.txt");

    if(found)
        write(clientSock, "Loan assigned to employee successfully.\n", strlen("Loan assigned to employee successfully.\n"));
    else
        write(clientSock, "No loan found for given customer.\n",strlen("No loan found for given customer.\n"));
}

void viewFeedback(int clientSock){
    int fd=open("feedback.txt",O_RDONLY);
    if(fd<0)
    { write(clientSock,"No feedback found.\n",20); 
        return; }

    char line[256], c; 
    int i=0;
    write(clientSock,"\n--- Customer Feedback ---\n",strlen("\n--- Customer Feedback ---\n"));
    while(read(fd,&c,1)>0){
        if(c=='\n'){
            line[i]='\0';
            write(clientSock,line,strlen(line));
            write(clientSock,"\n",1);
            i=0;
        } 
        else line[i++]=c;
    }
    close(fd);
}

void changeManagerPassword(const char *uname, int clientSock){
    char newPass[50];
    write(clientSock,"Enter new password:",19);
    if(safe_read(clientSock,newPass,sizeof(newPass))<=0) return;

    int fd=open("accounts.txt",O_RDONLY);
    int tmp=open("temp.txt",O_WRONLY|O_CREAT|O_TRUNC,0644);
    if(fd<0||tmp<0) return;

    char line[256], c; int i=0;
    while(read(fd,&c,1)>0){
        if(c=='\n'){
            line[i]='\0';
            char u[50], p[50], role[20], stat[20]; float bal; int loggedin;
            if(sscanf(line,"%[^,],%[^,],%[^,],%f,%[^,],%d",u,p,role,&bal,stat,&loggedin)==6)
            {
                if(strcmp(u,uname)==0 && strcmp(role,"manager")==0)
                    dprintf(tmp,"%s,%s,%s,%.2f,%s,%d\n",u,newPass,role,bal,stat,loggedin);
                else
                 dprintf(tmp,"%s\n",line);
            } 
            else 
            dprintf(tmp,"%s\n",line);
            i=0;
        } 
        else line[i++]=c;
    }
    close(fd); 
    close(tmp);
    rename("temp.txt","accounts.txt");
    write(clientSock,"Password changed successfully.\n",strlen("Password changed successfully.\n"));
}

//Manager menu handler with 0.Exit
void managerHandler(int clientSock){
    char uname[50], buffer[256];

    if(!managerLogin(clientSock,uname)) return;

    while(1){
        write(clientSock,MANAGER_MENU,strlen(MANAGER_MENU));
        if(safe_read(clientSock,buffer,sizeof(buffer))<=0) break;

        int choice=atoi(buffer);
        switch(choice){
            case 1: toggleCustomerStatus(clientSock); 
            break;
            case 2: assignLoan(clientSock); break;
            case 3: viewFeedback(clientSock); 
            break;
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
