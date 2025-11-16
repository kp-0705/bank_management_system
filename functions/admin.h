#ifndef ADMIN_H
#define ADMIN_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include "utils.h"


void update_admin_login_status(const char *uname, int status) 
{
    int fd = open("accounts.txt", O_RDONLY);
    int tmp=open("temp.txt", O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if(fd<0 || tmp < 0)
    {
         if(fd>=0) 
         close(fd); 
         if(tmp>=0) 
         close(tmp); 
         return;
         }

    char line[256], c; 
    int i=0;
    while(read(fd,&c,1)>0)
    {
        if(c=='\n'){
            line[i]='\0';
            char u[50], p[50], role[20], stat[20]; 
            float bal; 
            int loggedin;
            if(sscanf(line,"%[^,],%[^,],%[^,],%f,%[^,],%d", u,p,role,&bal,stat,&loggedin)==6)
             {
                if(strcmp(u,uname)==0)
                    dprintf(tmp,"%s,%s,%s,%.2f,%s,%d\n",u,p,role,bal,stat,status);
                else dprintf(tmp,"%s\n",line);
            } 
            else dprintf(tmp,"%s\n",line);
            i=0;
        } 
        else line[i++]=c;
    }
    close(fd); close(tmp);
    rename("temp.txt","accounts.txt");
}

int adminLogin(int clientSock, char *username){
    char pass[50];
    write(clientSock,"Enter username: ",16);
    if(safe_read(clientSock,username,50)<=0) 
    return 0;

    write(clientSock,"Enter password: ",16);
    if(safe_read(clientSock,pass,50)<=0) 
    return 0;

    int fd=open("accounts.txt",O_RDONLY);
    if(fd<0) return 0;

    char line[256], c; int i=0, found=0, already=0;
    while(read(fd,&c,1)>0){
        if(c=='\n'){
            line[i]='\0';
            char u[50], p[50], role[20], stat[20]; float bal; int loggedin;
            if(sscanf(line,"%[^,],%[^,],%[^,],%f,%[^,],%d",u,p,role,&bal,stat,&loggedin)==6)
            {
                if(strcmp(u,username)==0 && strcmp(p,pass)==0 && strcmp(role,"admin")==0)
                {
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
        update_admin_login_status(username,1);
        write(clientSock,"Login successful!\n",18);
        return 1;
    } 
    else 
    {
        write(clientSock,"Invalid credentials.\n",22);
        return 0;
    }
}

void addEmployee(int clientSock)
{
    char uname[50], pass[50], buf[256];
    write(clientSock,"Enter new employee username: ",30);
    if(safe_read(clientSock,uname,sizeof(uname))<=0) 
    return;
    write(clientSock,"Enter password: ",16);
    if(safe_read(clientSock,pass,sizeof(pass))<=0) 
    return;

    int fd=open("accounts.txt",O_RDONLY);
    if(fd>=0){
        char line[256], c; 
        int i=0;
        while(read(fd,&c,1)>0)
        {
            if(c=='\n'){
                line[i]='\0';
                char u[50]; 
                sscanf(line,"%[^,]",u);
                if(strcmp(u,uname)==0)
                {
                    close(fd);
                    write(clientSock,"Username already exists.\n",26);
                    return;
                }
                i=0;
            } 
            else line[i++]=c;
        }
        close(fd);
    }

    fd=open("accounts.txt",O_WRONLY|O_CREAT|O_APPEND,0644);
    if(fd<0)
     return;
    dprintf(fd,"%s,%s,employee,0.00,active,0\n",uname,pass);
    close(fd);
    sprintf(buf,"Employee '%s' added successfully!\n",uname);
    write(clientSock,buf,strlen(buf));
}

void manageUserRole(int clientSock) 
{
    char uname[50], newRole[20];
    int fd = open("accounts.txt", O_RDONLY);
    if (fd < 0) {
        write(clientSock, "Error: Cannot open account file.\n", 34);
        return;
    }

    //List existing users
    write(clientSock, "\n--- Existing Users ---\n", 25);

    char line[256], c; 
    int i = 0;

    while (read(fd, &c, 1) > 0) 
    {
        if (c == '\n') {
            line[i] = '\0';

            char u[50], p[50], role[20], stat[20];
            float bal; 
            int logged;

            if (sscanf(line, "%[^,],%[^,],%[^,],%f,%[^,],%d",
                       u, p, role, &bal, stat, &logged) == 6) 
            {
                char buf[200];
                snprintf(buf, sizeof(buf),
                        "Username: %-10s | Role: %-10s\n", u, role);
                write(clientSock, buf, strlen(buf));
            }
            i = 0;
        }
        else line[i++] = c;
    }
    close(fd);

    //Ask for username
    write(clientSock, "\nEnter username to modify role: ", 33);
    if (safe_read(clientSock, uname, sizeof(uname)) <= 0) return;

   write(clientSock, "Enter new role (customer/employee/manager): ", 44);
    if (safe_read(clientSock, newRole, sizeof(newRole)) <= 0) return;

    //first check loan assignments
    int loanFd = open("loans.txt", O_RDONLY);
    if (loanFd >= 0) 
    {
        char lbuf[256], ch;
        int j = 0, hasLoan = 0;

        while (read(loanFd, &ch, 1) > 0) 
        {
            if (ch == '\n') 
            {
                lbuf[j] = '\0';

                char lid[10], user[50], status[20], assigned[50];
                float amt;

                if (sscanf(lbuf, "%[^,],%[^,],%f,%[^,],%s",
                           lid, user, &amt, status, assigned) == 5) 
                {
                    if (strcmp(assigned, uname) == 0 &&
                       (strcmp(status, "pending") == 0 || 
                        strcmp(status, "under_review") == 0))
                    {
                        hasLoan = 1;
                        break;
                    }
                }
                j = 0;
            }
            else lbuf[j++] = ch;
        }
        close(loanFd);

        if (hasLoan) 
        {
            write(clientSock,
                  "Cannot change role: Employee has assigned pending/under_review loans.\n",
                  strlen("Cannot change role: Employee has assigned pending/under_review loans.\n"));
            return;
        }
    }

   
    fd = open("accounts.txt", O_RDONLY);
    int tmp = open("temp.txt", O_WRONLY | O_CREAT | O_TRUNC, 0644);

    if (fd < 0 || tmp < 0)
        return;

    int modified = 0;
    i = 0;

    while (read(fd, &c, 1) > 0) 
    {
        if (c == '\n') 
        {
            line[i] = '\0';

            char u[50], p[50], role[20], status[20];
            float bal;
            int logged;

            if (sscanf(line, "%[^,],%[^,],%[^,],%f,%[^,],%d",
                       u, p, role, &bal, status, &logged) == 6)
            {
                if (strcmp(u, uname) == 0) 
                {
                    dprintf(tmp, "%s,%s,%s,%.2f,%s,%d\n",
                            u, p, newRole, bal, status, logged);

                    modified = 1;
                }
                else 
                {
                    dprintf(tmp, "%s\n", line);
                }
            }
            i = 0;
        }
        else line[i++] = c;
    }

    close(fd);
    close(tmp);
    rename("temp.txt", "accounts.txt");

    if (modified)
        write(clientSock, "Role updated successfully.\n",
              strlen("Role updated successfully.\n"));
    else
        write(clientSock, "User not found.\n",
              strlen("User not found.\n"));
}

void modifyUser(int clientSock) {
    int fd = open("accounts.txt", O_RDONLY);
    if (fd < 0) 
    {
        write(clientSock, "Error: Could not open accounts file.\n", 38);
        return;
    }

    // Show list of all users
    write(clientSock, "\n--- Existing Users ---\n", 25);
    char line[256], c;
    int i = 0;
    while (read(fd, &c, 1) > 0) {
        if (c == '\n')
         {
            line[i] = '\0';
            char uname[50], pass[50], role[20], status[20];
            float bal; int logged;

            if (sscanf(line, "%[^,],%[^,],%[^,],%f,%[^,],%d",
                       uname, pass, role, &bal, status, &logged) == 6) {
                char buffer[200];
                snprintf(buffer, sizeof(buffer), "Username: %-10s | Role: %-10s | Status: %-10s\n",
                         uname, role, status);
                write(clientSock, buffer, strlen(buffer));
            }
            i = 0;
        } 
        else {
            line[i++] = c;
        }
    }
    close(fd);

    // Ask which username to modify
    char oldUname[50], newUname[50], newPass[50];
    write(clientSock, "\nEnter username to modify: ", 28);
    if (safe_read(clientSock, oldUname, sizeof(oldUname)) <= 0) 
    return;

    // Ask for new username (optional)
    write(clientSock, "Enter new username: ",strlen("Enter new username: "));
    if (safe_read(clientSock, newUname, sizeof(newUname)) <= 0) 
    return;

    // Ask for new password (optional)
    write(clientSock,"Enter new password: ",strlen("Enter new password: "));
    if (safe_read(clientSock, newPass, sizeof(newPass)) <= 0) 
    return;

    // Modify user details
    fd = open("accounts.txt", O_RDONLY);
    int tmp = open("temp.txt", O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if(fd<0 || tmp<0) 
    {
        write(clientSock,"Error: Could not open account file for update.\n", 47);
        return;
    }

    int modified = 0;
    i = 0;
    while (read(fd, &c, 1) > 0)
     {
        if (c == '\n')
         {
            line[i] = '\0';
            char uname[50],pass[50],role[20],status[20];
            float bal; 
            int logged;

            if (sscanf(line, "%[^,],%[^,],%[^,],%f,%[^,],%d",uname, pass, role, &bal, status, &logged) == 6) {
                if (strcmp(uname, oldUname) == 0) 
                {
                    // Keep old if new fields are empty
                    char finalU[50],finalP[50];
                    strcpy(finalU, (strlen(newUname) > 0) ? newUname : uname);
                    strcpy(finalP, (strlen(newPass) > 0) ? newPass : pass);

                    dprintf(tmp, "%s,%s,%s,%.2f,%s,%d\n",finalU, finalP, role, bal, status, logged);
                    modified = 1;
                } 
                else 
                {
                    dprintf(tmp, "%s\n", line);
                }
            } 
            else 
            {
                dprintf(tmp, "%s\n", line);
            }
            i = 0;
        } 
        else 
        {
            line[i++] = c;
        }
    }

    close(fd);
    close(tmp);
    rename("temp.txt", "accounts.txt");

    if (modified)
        write(clientSock,"\nUser details updated successfully.\n",strlen("\nUser details updated successfully.\n"));
    else
        write(clientSock, "\nUser not found.\n",strlen("\nUser not found.\n"));
}

void changeAdminPassword(const char *uname,int clientSock){
    char newPass[50];
    write(clientSock,"Enter new password:",strlen("Enter new password:"));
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
                if(strcmp(u,uname)==0 && strcmp(role,"admin")==0)
                    dprintf(tmp,"%s,%s,%s,%.2f,%s,%d\n",u,newPass,role,bal,stat,loggedin);
                else dprintf(tmp,"%s\n",line);
            } else dprintf(tmp,"%s\n",line);
            i=0;
        } else line[i++]=c;
    }
    close(fd); close(tmp);
    rename("temp.txt","accounts.txt");
    write(clientSock,"Password changed successfully.\n",strlen("Password changed successfully.\n"));
}

void adminHandler(int clientSock){
    char uname[50], buffer[256];
    if(!adminLogin(clientSock,uname)) return;
    update_admin_login_status(uname,1);

    while(1){
        write(clientSock,ADMIN_MENU,strlen(ADMIN_MENU));
        if(safe_read(clientSock,buffer,sizeof(buffer))<=0) //connection lost,client exited,Ctrl+C pressed
        break;

        int choice=atoi(buffer);
        switch(choice){
            case 1: addEmployee(clientSock); 
            break;
            case 2: modifyUser(clientSock); break;
            case 3: manageUserRole(clientSock);
                   break;
            case 4: changeAdminPassword(uname,clientSock); 
                  break;
            case 5:
                update_admin_login_status(uname,0);
                write(clientSock,"Logging out...\n",15);
                return;
            case 0:
                update_admin_login_status(uname,0);
                write(clientSock,"Exiting...\n",11);
                close(clientSock);
                return;
            default:
                write(clientSock,"Invalid choice.\n",17); 
                break;
        }
    }
    update_admin_login_status(uname,0);//connect finish or disconnection bit 1->0 so again you can login
}

#endif
