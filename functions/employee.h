#ifndef EMPLOYEE_H
#define EMPLOYEE_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include "utils.h"

//  Add new customer
void addCustomer(int clientSock) 
{
    char uname[50],pass[50],buf[256];

    write(clientSock,"Enter new customer username: ",29);
    if (safe_read(clientSock, uname, sizeof(uname))<=0) 
    return;

    write(clientSock,"Enter password: ",16);
    if (safe_read(clientSock, pass, sizeof(pass))<=0) 
    return;

    int fd = open("accounts.txt", O_RDONLY);
    if (fd < 0) 
    {
        write(clientSock, "Error opening accounts.txt\n", 27);
        return;
    }

    // Check if username already exists
    char line[256], c; int i = 0;
    while (read(fd, &c, 1) > 0) {
        if (c == '\n') 
        {
            line[i] = '\0';
            char u[50];
            sscanf(line, "%[^,]",u);
            if (strcmp(u,uname)==0) 
            {
                close(fd);
                write(clientSock,"Username already exists.\n",26);
                return;
            }
            i = 0;
        } else line[i++]=c;
    }
    close(fd);

    fd = open("accounts.txt",O_WRONLY | O_APPEND | O_CREAT,0644);
    if (fd < 0) 
    return;

    dprintf(fd, "%s,%s,customer,0.00,active,0\n",uname,pass);
    close(fd);

    sprintf(buf, "Customer '%s' added successfully!\n",uname);
    write(clientSock, buf, strlen(buf));
}
void update_employee_login_status(const char *uname, int status) 
{
    int fd=open("accounts.txt",O_RDONLY);
    int tmp=open("temp.txt", O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if(fd<0 || tmp<0)
    { if(fd>=0) 
        close(fd); 
        if(tmp>=0) 
         close(tmp); 
        return; 
    }

    char line[256], c; 
    int i=0;
    while(read(fd,&c,1)>0)
    {
        if(c=='\n')
        {
            line[i]='\0';
            char u[50], p[50], role[20], stat[20]; 
            float bal; 
            int loggedin;
            if(sscanf(line,"%[^,],%[^,],%[^,],%f,%[^,],%d",u,p,role,&bal,stat,&loggedin)==6)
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
    close(fd); 
    close(tmp);
    rename("temp.txt","accounts.txt");
}

void modifyCustomer(int clientSock) {
    int fd = open("accounts.txt", O_RDONLY);
    if (fd < 0) 
    {
        write(clientSock, "Error: Could not open accounts file.\n", strlen("Error: Could not open accounts file.\n"));
        return;
    }

    // Display all customers ---
    write(clientSock, "\n--- Customer List ---\n", 24);
    char line[256], c;
    int i = 0;
    while(read(fd, &c, 1)>0) 
    {
        if (c == '\n') 
        {
            line[i] = '\0';
            char u[50],p[50],role[20],stat[20];
            float bal; 
            int logged;
            if (sscanf(line, "%[^,],%[^,],%[^,],%f,%[^,],%d", u, p, role, &bal, stat, &logged) == 6) 
            {
                if (strcmp(role, "customer") == 0) 
                {
                    char msg[200];
                    snprintf(msg, sizeof(msg),"Username: %s | Balance: %.2f | Status: %s\n",u, bal, stat);
                    write(clientSock, msg, strlen(msg));
                }
            }
            i = 0;
        } 
        else line[i++] = c;
    }
    close(fd);

    //  Ask for username to modify ---
    char uname[50], newUname[50], newPass[50];
    write(clientSock, "\nEnter customer username to modify:",strlen("\nEnter customer username to modify:"));
    if (safe_read(clientSock, uname, sizeof(uname)) <= 0) 
    return;

    write(clientSock, "Enter new username: ",21);
    if (safe_read(clientSock, newUname, sizeof(newUname)) <= 0) return;

    write(clientSock, "Enter new password: ", 21);
    if (safe_read(clientSock, newPass, sizeof(newPass)) <= 0) 
    return;

    // Modify details ---
    fd = open("accounts.txt", O_RDONLY);
    int tmp = open("temp.txt",O_WRONLY | O_CREAT | O_TRUNC,0644);
    if (fd<0 || tmp<0) {
        write(clientSock, "Error opening files for update.\n",33);
        return;
    }
    i = 0;
    int modified = 0;
    while(read(fd, &c, 1) > 0)
     {
        if (c == '\n') {
            line[i] ='\0';
            char u[50],p[50],role[20],stat[20];
            float bal; 
            int logged;
            if(sscanf(line, "%[^,],%[^,],%[^,],%f,%[^,],%d",u, p, role, &bal, stat, &logged) == 6)
             {
                if (strcmp(u, uname) == 0 && strcmp(role, "customer") == 0) {
                    // Replace username and password
                    dprintf(tmp, "%s,%s,%s,%.2f,%s,%d\n",newUname, newPass, role, bal, stat, logged);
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

    // Confirmation ---
    if (modified)
        write(clientSock, "\nCustomer name and password updated successfully.\n", strlen("\nCustomer name and password updated successfully.\n"));
    else
        write(clientSock, "\nCustomer not found or invalid username.\n",strlen("\nCustomer not found or invalid username.\n"));
}

// Helper to generate next Loan ID
int getNextLoanID() {
    int fd = open("loans.txt", O_RDONLY);
    if (fd < 0) return 1; // if file not found, start with L001

    char line[256], c; 
    int i = 0, maxId = 0;
    while (read(fd, &c, 1) > 0) 
    {
        if (c == '\n') {
            line[i] = '\0';
            char lid[10];
            if (sscanf(line, "%[^,]", lid) == 1) 
            {
                int num = atoi(lid + 1); // skip 'L'
                if (num > maxId) maxId = num;
            }
            i = 0;
        } 
        else line[i++] = c;
    }
    close(fd);
    return maxId + 1;
}

void processLoan(int clientSock) 
{
    char uname[50], amtStr[50], empName[50];
    float amt;

    //  Get input ---
    write(clientSock, "Enter your (employee) username: ", 33);
    if (safe_read(clientSock, empName, sizeof(empName)) <=0) 
    return;

    write(clientSock, "Enter customer username: ",25);
    if (safe_read(clientSock, uname, sizeof(uname))<= 0) 
    return;

    write(clientSock, "Enter loan amount: ",19);
    if (safe_read(clientSock, amtStr, sizeof(amtStr))<=0) 
    return;

    amt = atof(amtStr);

    //  Check if loan already exists ---
    int fd = open("loans.txt", O_RDONLY);
    int tmp = open("temp_loans.txt",O_WRONLY | O_CREAT | O_TRUNC,0644);
    if (tmp<0) 
    return;

    char line[256], c;
    int i = 0, found = 0;
    while (fd>=0 && read(fd, &c, 1) > 0) 
    {
        if (c == '\n') 
        {
            line[i]='\0';
            char lid[10], user[50], status[20], assigned[50];
            float amount;

            if (sscanf(line, "%[^,],%[^,],%f,%[^,],%s", lid, user, &amount, status, assigned) == 5) 
            {
                if (strcmp(user, uname) == 0 && strcmp(status, "pending")==0) {
                    // update status to "under_review" and assign employee
                    dprintf(tmp, "%s,%s,%.2f,under_review,%s\n", lid, user, amount, empName);
                    found = 1;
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

    // If no pending loan found, create a new one ---
    if (!found) {
        int newId = getNextLoanID();
        char loanId[10];
        snprintf(loanId, sizeof(loanId), "L%03d", newId);
        dprintf(tmp, "%s,%s,%.2f,pending,%s\n", loanId, uname, amt, empName);
    }

    if (fd >= 0) 
    close(fd);
    close(tmp);
    rename("temp_loans.txt", "loans.txt");

    //  Send message back to client ---
    if (found)
        write(clientSock, "Loan status updated to 'under_review'.\n",strlen("Loan status updated to 'under_review'.\n"));
    else
        write(clientSock, "New loan application recorded as 'pending'.\n",strlen("New loan application recorded as 'pending'.\n"));
}
void approveRejectLoan(int clientSock)
{
    char empUsername[50] = {0};

    // Identify logged-in employee
    int fdA = open("accounts.txt", O_RDONLY);
    if (fdA < 0) {
        write(clientSock, "Error opening accounts file.\n", 30);
        return;
    }

    char lineA[256], cA;
    int iA = 0;
    while (read(fdA, &cA, 1) > 0) {
        if (cA == '\n') {
            lineA[iA] = '\0';

            char u[50], p[50], role[20], stat[20];
            float bal;
            int logged;

            // Find the logged-in employee
            if (sscanf(lineA, "%[^,],%[^,],%[^,],%f,%[^,],%d",
                       u, p, role, &bal, stat, &logged) == 6)
            {
                if (logged == 1 && strcmp(role, "employee") == 0) {
                    strcpy(empUsername, u);
                    break;
                }
            }
            iA = 0;
        } else lineA[iA++] = cA;
    }
    close(fdA);

    if (strlen(empUsername) == 0) {
        write(clientSock, "No employee logged in.\n", 23);
        return;
    }

    //  Show all loans assigned to this employee
    int fd = open("loans.txt", O_RDONLY);
    if (fd < 0) {
        write(clientSock, "No loans found.\n", 16);
        return;
    }

    write(clientSock, "\n--- Loans Assigned To You ---\n", 32);

    char line[256], c;
    int i = 0, count = 0;

    while (read(fd, &c, 1) > 0) {
        if (c == '\n') {
            line[i] = '\0';

            char lid[10], user[50], status[20], assigned[50];
            float amount;

            if (sscanf(line, "%[^,],%[^,],%f,%[^,],%s",
                       lid, user, &amount, status, assigned) == 5)
            {
                if (strcmp(assigned, empUsername) == 0 &&
                    (strcmp(status, "pending") == 0 || strcmp(status, "under_review") == 0))
                {
                    char msg[256];
                    sprintf(msg,
                            "LoanID: %s | Customer: %s | Amount: %.2f | Status: %s\n",
                            lid, user, amount, status);
                    write(clientSock, msg, strlen(msg));
                    count++;
                }
            }
            i = 0;
        } else line[i++] = c;
    }
    close(fd);

    if (count == 0) {
        write(clientSock, "No loans available for approve/reject.\n", 40);
        return;
    }

    //Ask for Loan ID
    char loanId[10], choiceStr[10];
    write(clientSock, "\nEnter Loan ID to approve/reject: ", 35);
    if (safe_read(clientSock, loanId, sizeof(loanId)) <= 0) return;

    write(clientSock, "Enter 1 = APPROVE, 2 = REJECT: ", 31);
    if (safe_read(clientSock, choiceStr, sizeof(choiceStr)) <= 0) return;

    int choice = atoi(choiceStr);
    if (choice != 1 && choice != 2) {
        write(clientSock, "Invalid choice.\n", 16);
        return;
    }

    //Update the loan entry
    fd = open("loans.txt", O_RDONLY);
    int tmp = open("temp_loans.txt", O_WRONLY | O_CREAT | O_TRUNC, 0644);

    if (fd < 0 || tmp < 0) {
        write(clientSock, "Error updating loan file.\n", 27);
        return;
    }

    i = 0;
    int updated = 0;

    while (read(fd, &c, 1) > 0) {
        if (c == '\n') {
            line[i] = '\0';

            char lid[10], user[50], status[20], assigned[50];
            float amount;

            if (sscanf(line, "%[^,],%[^,],%f,%[^,],%s",
                       lid, user, &amount, status, assigned) == 5)
            {
                if (strcmp(lid, loanId) == 0 &&
                    strcmp(assigned, empUsername) == 0 &&
                    (strcmp(status, "pending") == 0 || strcmp(status, "under_review") == 0))
                {
                    if (choice == 1)
                        strcpy(status, "approved");
                    else
                        strcpy(status, "rejected");

                    dprintf(tmp, "%s,%s,%.2f,%s,%s\n",
                            lid, user, amount, status, assigned);

                    updated = 1;
                }
                else {
                    dprintf(tmp, "%s\n", line);
                }
            }
            else {
                dprintf(tmp, "%s\n", line);
            }

            i = 0;
        } 
        else {
            line[i++] = c;
        }
    }

    close(fd);
    close(tmp);
    rename("temp_loans.txt", "loans.txt");

    //Output message
    if (updated) {
        if (choice == 1)
            write(clientSock, "Loan approved successfully.\n",strlen("Loan approved successfully.\n"));
        else
            write(clientSock, "Loan rejected successfully.\n",strlen("Loan rejected successfully.\n"));
    } else {
        write(clientSock, "Loan ID not found or not assigned to you.\n",strlen("Loan ID not found or not assigned to you.\n"));
    }
}

void viewCustomerTransactions(int clientSock) {
    char uname[50], buf[256];
    write(clientSock, "Enter customer username:", 24);
    if (safe_read(clientSock, uname, sizeof(uname)) <= 0) 
    return;

    int fd = open("transactions.txt", O_RDONLY);
    if (fd < 0) {
        write(clientSock, "No transactions found.\n\nReturning to menu...", 45);
        return;
    }

    write(clientSock, "\n--- Customer Transactions ---\n", 32);
    char line[256], c; int i = 0;
    int found = 0;

    while (read(fd, &c, 1) > 0) 
    {
        if (c == '\n') {
            line[i] = '\0';
            char u[50], type[50]; float amt;
            if (sscanf(line, "%[^,],%[^,],%f", u, type, &amt) == 3) 
            {
                if (strcmp(u, uname) == 0) 
                {
                    sprintf(buf, "%s - %.2f\n", type, amt);
                    write(clientSock, buf, strlen(buf));
                    found = 1;
                }
            }
            i = 0;
        } 
        else line[i++] = c;
    }

    close(fd);

    if (!found)
        write(clientSock, "No transactions for this customer.\n",strlen("No transactions for this customer.\n"));
    write(clientSock, "\nEnd of transactions.",strlen("\nEnd of transactions."));
}


// Change employee password
void changeEmployeePassword(const char *uname, int clientSock) {
    char newPass[50];
    write(clientSock, "Enter new password:", 19);
    if (safe_read(clientSock, newPass, sizeof(newPass)) <= 0) 
    return;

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

// Employee login
int employeeLogin(int clientSock, char *username) {
    char pass[50];
    write(clientSock, "Enter username: ", 16);
    if (safe_read(clientSock, username, 50) <= 0) 
    return 0;

    write(clientSock, "Enter password: ", 16);
    if (safe_read(clientSock, pass, 50) <= 0) 
    return 0;

    int fd = open("accounts.txt", O_RDONLY);
    if (fd < 0) 
    return 0;

    char line[256], c; 
    int i = 0, found = 0, already = 0;
    while (read(fd, &c, 1) > 0) 
    {
        if (c == '\n') 
        {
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

// Employee menu handler with 0.Exit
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
            case 4: approveRejectLoan(clientSock);
                    // login employee only change his assign loan using LOANID:::
                     break;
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
