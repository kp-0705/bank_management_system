#ifndef EMPLOYEE_H
#define EMPLOYEE_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include "utils.h"

// ✅ Add new customer
void addCustomer(int clientSock) {
    char uname[50], pass[50], buf[256];

    write(clientSock, "Enter new customer username: ", 29);
    if (safe_read(clientSock, uname, sizeof(uname)) <= 0) return;

    write(clientSock, "Enter password: ", 16);
    if (safe_read(clientSock, pass, sizeof(pass)) <= 0) return;

    int fd = open("accounts.txt", O_RDONLY);
    if (fd < 0) {
        write(clientSock, "Error opening accounts.txt\n", 27);
        return;
    }

    // Check if username already exists
    char line[256], c; int i = 0;
    while (read(fd, &c, 1) > 0) {
        if (c == '\n') {
            line[i] = '\0';
            char u[50];
            sscanf(line, "%[^,]", u);
            if (strcmp(u, uname) == 0) {
                close(fd);
                write(clientSock, "Username already exists.\n", 26);
                return;
            }
            i = 0;
        } else line[i++] = c;
    }
    close(fd);

    fd = open("accounts.txt", O_WRONLY | O_APPEND | O_CREAT, 0644);
    if (fd < 0) return;

    dprintf(fd, "%s,%s,customer,0.00,active,0\n", uname, pass);
    close(fd);

    sprintf(buf, "Customer '%s' added successfully!\n", uname);
    write(clientSock, buf, strlen(buf));
}
void update_employee_login_status(const char *uname, int status) {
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

// ✅ Modify customer details (password only)
void modifyCustomer(int clientSock) {
    char uname[50], newPass[50];

    write(clientSock, "Enter customer username: ", 25);
    if (safe_read(clientSock, uname, sizeof(uname)) <= 0) return;

    write(clientSock, "Enter new password: ", 20);
    if (safe_read(clientSock, newPass, sizeof(newPass)) <= 0) return;

    int fd = open("accounts.txt", O_RDONLY);
    int tmp = open("temp.txt", O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (fd < 0 || tmp < 0) return;

    char line[256], c; int i = 0, modified = 0;
    while (read(fd, &c, 1) > 0) {
        if (c == '\n') {
            line[i] = '\0';
            char u[50], p[50], role[20], stat[20];
            float bal; int logged;
            if (sscanf(line, "%[^,],%[^,],%[^,],%f,%[^,],%d",
                       u, p, role, &bal, stat, &logged) == 6) {
                if (strcmp(u, uname) == 0 && strcmp(role, "customer") == 0) {
                    dprintf(tmp, "%s,%s,%s,%.2f,%s,%d\n",
                            u, newPass, role, bal, stat, logged);
                    modified = 1;
                } else dprintf(tmp, "%s\n", line);
            } else dprintf(tmp, "%s\n", line);
            i = 0;
        } else line[i++] = c;
    }

    close(fd);
    close(tmp);
    rename("temp.txt", "accounts.txt");

    if (modified)
        write(clientSock, "Customer password updated.\n", 28);
    else
        write(clientSock, "Customer not found.\n", 21);
}

// ✅ Process new loan request
void processLoan(int clientSock) {
    char uname[50], amtStr[50];
    write(clientSock, "Enter customer username: ", 25);
    if (safe_read(clientSock, uname, sizeof(uname)) <= 0) return;

    write(clientSock, "Enter loan amount: ", 19);
    if (safe_read(clientSock, amtStr, sizeof(amtStr)) <= 0) return;

    float amt = atof(amtStr);
    int fd = open("loans.txt", O_WRONLY | O_CREAT | O_APPEND, 0644);
    if (fd < 0) return;

    dprintf(fd, "%s,%.2f,pending\n", uname, amt);
    close(fd);

    write(clientSock, "Loan application recorded as 'pending'.\n", 40);
}

// ✅ Approve or Reject loans
void approveRejectLoan(int clientSock) {
    char uname[50], status[50];
    write(clientSock, "Enter customer username: ", 25);
    if (safe_read(clientSock, uname, sizeof(uname)) <= 0) return;

    write(clientSock, "Enter decision (approve/reject): ", 33);
    if (safe_read(clientSock, status, sizeof(status)) <= 0) return;

    int fd = open("loans.txt", O_RDONLY);
    int tmp = open("temp.txt", O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (fd < 0 || tmp < 0) return;

    char line[256], c; int i = 0, found = 0;
    while (read(fd, &c, 1) > 0) {
        if (c == '\n') {
            line[i] = '\0';
            char u[50], s[20]; float amt;
            if (sscanf(line, "%[^,],%f,%[^,]", u, &amt, s) == 3) {
                if (strcmp(u, uname) == 0 && strcmp(s, "pending") == 0) {
                    dprintf(tmp, "%s,%.2f,%s\n", u, amt, status);
                    found = 1;
                } else dprintf(tmp, "%s\n", line);
            } else dprintf(tmp, "%s\n", line);
            i = 0;
        } else line[i++] = c;
    }
    close(fd);
    close(tmp);
    rename("temp.txt", "loans.txt");

    if (found)
        write(clientSock, "Loan status updated successfully.\n", 34);
    else
        write(clientSock, "No pending loan found for user.\n", 32);
}

void viewCustomerTransactions(int clientSock) {
    char uname[50], buf[256];
    write(clientSock, "Enter customer username:", 24);
    if (safe_read(clientSock, uname, sizeof(uname)) <= 0) return;

    int fd = open("transactions.txt", O_RDONLY);
    if (fd < 0) {
        write(clientSock, "No transactions found.\n\nReturning to menu...", 45);
        return;
    }

    write(clientSock, "\n--- Customer Transactions ---\n", 32);
    char line[256], c; int i = 0;
    int found = 0;

    while (read(fd, &c, 1) > 0) {
        if (c == '\n') {
            line[i] = '\0';
            char u[50], type[50]; float amt;
            if (sscanf(line, "%[^,],%[^,],%f", u, type, &amt) == 3) {
                if (strcmp(u, uname) == 0) {
                    sprintf(buf, "%s - %.2f\n", type, amt);
                    write(clientSock, buf, strlen(buf));
                    found = 1;
                }
            }
            i = 0;
        } else line[i++] = c;
    }

    close(fd);

    if (!found)
        write(clientSock, "No transactions for this customer.\n", 35);

    write(clientSock, "\nEnd of transactions.",strlen("\nEnd of transactions."));
}


// ✅ Change employee password
void changeEmployeePassword(const char *uname, int clientSock) {
    char newPass[50];
    write(clientSock, "Enter new password:", 19);
    if (safe_read(clientSock, newPass, sizeof(newPass)) <= 0) return;

    int fd = open("accounts.txt", O_RDONLY);
    int tmp = open("temp.txt", O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (fd < 0 || tmp < 0) return;

    char line[256], c; int i = 0;
    while (read(fd, &c, 1) > 0) {
        if (c == '\n') {
            line[i] = '\0';
            char u[50], p[50], role[20], stat[20];
            float bal; int logged;
            if (sscanf(line, "%[^,],%[^,],%[^,],%f,%[^,],%d",
                       u, p, role, &bal, stat, &logged) == 6) {
                if (strcmp(u, uname) == 0 && strcmp(role, "employee") == 0)
                    dprintf(tmp, "%s,%s,%s,%.2f,%s,%d\n",
                            u, newPass, role, bal, stat, logged);
                else
                    dprintf(tmp, "%s\n", line);
            } else dprintf(tmp, "%s\n", line);
            i = 0;
        } else line[i++] = c;
    }
    close(fd);
    close(tmp);
    rename("temp.txt", "accounts.txt");

    write(clientSock, "Password changed successfully",strlen("Password changed successfully"));
}

// ✅ Employee login
int employeeLogin(int clientSock, char *username) {
    char pass[50];
    write(clientSock, "Enter username: ", 16);
    if (safe_read(clientSock, username, 50) <= 0) return 0;

    write(clientSock, "Enter password: ", 16);
    if (safe_read(clientSock, pass, 50) <= 0) return 0;

    int fd = open("accounts.txt", O_RDONLY);
    if (fd < 0) return 0;

    char line[256], c; int i = 0, found = 0, already = 0;
    while (read(fd, &c, 1) > 0) {
        if (c == '\n') {
            line[i] = '\0';
            char u[50], p[50], role[20], stat[20];
            float bal; int logged;
            if (sscanf(line, "%[^,],%[^,],%[^,],%f,%[^,],%d",
                       u, p, role, &bal, stat, &logged) == 6) {
                if (strcmp(u, username) == 0 && strcmp(p, pass) == 0 && strcmp(role, "employee") == 0) {
                    if (logged == 1) { already = 1; break; }
                    found = 1; break;
                }
            }
            i = 0;
        } else line[i++] = c;
    }
    close(fd);

    if (already) {
        write(clientSock, "User already logged in.\n", 25);
        return 0;
    }

    if (found) {
        write(clientSock, "Login successful!\n", 18);
        return 1;
    } else {
        write(clientSock, "Invalid credentials.\n", 22);
        return 0;
    }
}

// ✅ Employee menu handler with 0.Exit
void employeeHandler(int clientSock) {
    char uname[50], buffer[256];

    if (!employeeLogin(clientSock, uname)) return;

    update_employee_login_status(uname, 1);
    while (1) {
        write(clientSock,EMPLOYEE_MENU, strlen(EMPLOYEE_MENU));
        if (safe_read(clientSock, buffer, sizeof(buffer)) <= 0) break;

        int choice = atoi(buffer);

        switch (choice) {
            case 1: addCustomer(clientSock); break;
            case 2: modifyCustomer(clientSock); break;
            case 3: processLoan(clientSock); break;
            case 4: approveRejectLoan(clientSock); break;
            case 5: viewCustomerTransactions(clientSock); break;
            case 6: changeEmployeePassword(uname, clientSock); break;
            case 7:
               update_employee_login_status(uname, 0);
                write(clientSock, "Logging out...\n", 15);
                return;
            case 0:
                update_employee_login_status(uname, 0);
                write(clientSock, "Exiting...\n", 11);
                close(clientSock);
                return;
            default:
                write(clientSock, "Invalid choice.\n", 17);
                break;
        }
    }
    update_employee_login_status(uname, 0);

}

#endif
