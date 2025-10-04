#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h> 
#include <arpa/inet.h>
#include <pthread.h>

#define PORT 8080
#define MAX_CLIENTS 5

pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;

typedef struct {
    char username[50];
    int active; // 1 = logged in, 0 = not
} Session;

Session sessions[MAX_CLIENTS];

// Check if a user is already logged in
int is_logged_in(const char *uname) {
    for (int i = 0; i < MAX_CLIENTS; i++) {
        if (sessions[i].active && strcmp(sessions[i].username, uname) == 0)
            return 1;
    }
    return 0;
}

// Update login session (set or unset)
void set_session(const char *uname, int val) {
    for (int i = 0; i < MAX_CLIENTS; i++) {
        if (val == 0 && strcmp(sessions[i].username, uname) == 0) {
            sessions[i].active = 0;
            break;
        }
        if (!sessions[i].active && val == 1) {
            strcpy(sessions[i].username, uname);
            sessions[i].active = 1;
            break;
        }
    }
}

// Authenticate user using system calls
int authenticate(const char *uname, const char *pass, char *role, float *balance) {
    int fd = open("accounts.txt", O_RDONLY);
    if (fd < 0) return 0;

    char buf[512], line[256];
    int bytes, idx = 0;

    while ((bytes = read(fd, buf, sizeof(buf))) > 0) {
        for (int i = 0; i < bytes; i++) {
            if (buf[i] == '\n' || idx >= 255) {
                line[idx] = '\0';

                char u[50], p[50], r[20], status[10];
                float bal;
                if (sscanf(line, "%[^,],%[^,],%[^,],%f,%s", u, p, r, &bal, status) == 5) {
                    if (strcmp(u, uname) == 0 && strcmp(p, pass) == 0 && strcmp(status, "active") == 0) {
                        strcpy(role, r);
                        *balance = bal;
                        close(fd);
                        return 1;
                    }
                }
                idx = 0;
            } else {
                line[idx++] = buf[i];
            }
        }
    }

    close(fd);
    return 0;
}

// Update balance in accounts.txt using system calls
int update_balance(const char *uname, float newbal) {
    int fd = open("accounts.txt", O_RDONLY);
    int tmp = open("temp.txt", O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (fd < 0 || tmp < 0) return 0;

    char buf[512], line[256];
    int bytes, idx = 0, updated = 0;

    while ((bytes = read(fd, buf, sizeof(buf))) > 0) {
        for (int i = 0; i < bytes; i++) {
            if (buf[i] == '\n' || idx >= 255) {
                line[idx] = '\0';
                char u[50], p[50], r[20], status[10];
                float bal;
                if (sscanf(line, "%[^,],%[^,],%[^,],%f,%s", u, p, r, &bal, status) == 5) {
                    if (strcmp(u, uname) == 0) {
                        char newLine[256];
                        snprintf(newLine, sizeof(newLine), "%s,%s,%s,%.2f,%s\n", u, p, r, newbal, status);
                        write(tmp, newLine, strlen(newLine));
                        updated = 1;
                    } else {
                        strcat(line, "\n");
                        write(tmp, line, strlen(line));
                    }
                }
                idx = 0;
            } else {
                line[idx++] = buf[i];
            }
        }
    }

    close(fd);
    close(tmp);
    rename("temp.txt", "accounts.txt");
    return updated;
}

// Append transaction using only system calls
void append_transaction(const char *uname, const char *type, float amt) {
    int fd = open("transactions.txt", O_WRONLY | O_CREAT | O_APPEND, 0644);
    if (fd < 0) return;

    char entry[128];
    int len = snprintf(entry, sizeof(entry), "%s,%s,%.2f\n", uname, type, amt);
    write(fd, entry, len);
    close(fd);
}

// Append feedback using only system calls
void append_feedback(const char *uname, const char *msg) {
    int fd = open("feedback.txt", O_WRONLY | O_CREAT | O_APPEND, 0644);
    if (fd < 0) return;

    char entry[256];
    int len = snprintf(entry, sizeof(entry), "%s: %s\n", uname, msg);
    write(fd, entry, len);
    close(fd);
}
int user_exists(const char *username, float *balance) {
    FILE *fp = fopen("customers.txt", "r");
    if (!fp) return 0;

    char line[256], uname[50], pass[50], status[10];
    float bal;

    while (fgets(line, sizeof(line), fp)) {
        // Format: username,password,balance,status
        if (sscanf(line, "%49[^,],%49[^,],%f,%9s", uname, pass, &bal, status) == 4) {
            if (strcmp(uname, username) == 0) {
                if (balance) *balance = bal;
                fclose(fp);
                return 1; // user found
            }
        }
    }

    fclose(fp);
    return 0; // user not found
}

// Safe read: remove trailing newline or CR
int safe_read(int fd, char *buf, int size) {
    int n = read(fd, buf, size - 1);
    if (n <= 0) return n;
    buf[n] = '\0';
    while (n > 0 && (buf[n - 1] == '\n' || buf[n - 1] == '\r')) {
        buf[n - 1] = '\0';
        n--;
    }
    return n;
}

// Handle login
void *handle_client(void *arg) {
    int client = *(int *)arg;
    free(arg);

    char uname[50], pass[50], role[20], buffer[1024];
    float balance;
    int n;
    write(client, "Username: ", 10);
    safe_read(client, uname, sizeof(uname));

    write(client, "Password: ", 10);
    safe_read(client, pass, sizeof(pass));

    pthread_mutex_lock(&lock);
    if (is_logged_in(uname)) {
        write(client, "User already logged in.\n", 25);
        pthread_mutex_unlock(&lock);
        close(client);
        return NULL;
    }

    if (!authenticate(uname, pass, role, &balance)) {
        pthread_mutex_unlock(&lock);
        write(client, "Invalid credentials or inactive account.\n", 40);
        close(client);
        return NULL;
    }

    set_session(uname, 1);
    pthread_mutex_unlock(&lock);

    char msg[128];
    snprintf(msg, sizeof(msg), "Login successful. Role=%s\n", role);
    write(client, msg, strlen(msg));


//===========================================CUSTOMER START===================================================================================================================

if(strcmp(role,"customer")==0){
    while(1){
        char menu[]=
            "\nCustomer Menu:\n"
            "1.View Balance\n2.Deposit\n3.Withdraw\n4.Transfer\n5.Apply Loan\n6.Change Password\n7.Feedback\n8.View Transactions\n9.Logout\n0.Exit\nChoice: ";
        write(client, menu, strlen(menu));

        memset(buffer,0,sizeof(buffer));
        n = safe_read(client, buffer, sizeof(buffer));
        if(n <= 0) break;

        int choice = atoi(buffer);

        if(choice==1){ // View Balance
            sprintf(msg,"Your balance: %.2f\n",balance);
            write(client,msg,strlen(msg));
        }
        else if(choice==2){ // Deposit
            write(client,"Enter amount: ",14);
            n = safe_read(client, buffer, sizeof(buffer));
            if(n <= 0) continue;
            float amt = atof(buffer);
            balance += amt;
            update_balance(uname,balance);
            append_transaction(uname,"deposit",amt);
            sprintf(msg,"Deposited %.2f. New balance: %.2f\n",amt,balance);
            write(client,msg,strlen(msg));
        }
        else if(choice==3){ // Withdraw
            write(client,"Enter amount: ",14);
            n = safe_read(client, buffer, sizeof(buffer));
            if(n <= 0) continue;
            float amt = atof(buffer);
            if(amt > balance){
                write(client,"Insufficient funds.\n",20);
            } else {
                balance -= amt;
                update_balance(uname,balance);
                append_transaction(uname,"withdraw",amt);
                sprintf(msg,"Withdrawn %.2f. New balance: %.2f\n",amt,balance);
                write(client,msg,strlen(msg));
            }
        }
        else if(choice==4){ // Transfer
            char target[50];
            write(client,"Enter recipient username: ",26);
            n = safe_read(client, target, sizeof(target));
            if(n <= 0) continue;

            write(client,"Enter amount: ",14);
            n = safe_read(client, buffer, sizeof(buffer));
            if(n <= 0) continue;
            float amt = atof(buffer);

            if(amt > balance){
                write(client,"Insufficient funds.\n",20);
            } else {
                float recip_balance;
                if(user_exists(target,&recip_balance)){
                    balance -= amt;
                    recip_balance += amt;
                    update_balance(uname,balance);
                    update_balance(target,recip_balance);
                    append_transaction(uname,"transfer_out",amt);
                    append_transaction(target,"transfer_in",amt);
                    sprintf(msg,"Transferred %.2f to %s. Your new balance: %.2f\n",amt,target,balance);
                    write(client,msg,strlen(msg));
                } else {
                    write(client,"Recipient not found.\n",21);
                }
            }
        }
        else if(choice==5){ // Apply Loan
            write(client,"Enter loan amount: ",19);
            n = safe_read(client, buffer, sizeof(buffer));
            if(n <= 0) continue;
            float amt = atof(buffer);
            append_transaction(uname,"loan_applied",amt);
            sprintf(msg,"Loan of %.2f applied.\n",amt);
            write(client,msg,strlen(msg));
        }
        else if(choice==6){ // Change Password
            write(client,"Enter new password: ",21);
            n = safe_read(client, buffer, sizeof(buffer));
            if(n <= 0) continue;
            char newpass[50]; strcpy(newpass, buffer);

            int fd = open("accounts.txt", O_RDONLY);
            int tmp = open("temp.txt", O_WRONLY | O_CREAT | O_TRUNC, 0644);
            if(fd < 0 || tmp < 0){
                write(client,"File error.\n",12);
                if(fd>=0) close(fd);
                if(tmp>=0) close(tmp);
                continue;
            }

            char line[256]; int i=0;
            char c;
            while(read(fd,&c,1) > 0){
                if(c=='\n'){
                    line[i]='\0';
                    char u[50], p[50], r[20], status[20]; float bal;
                    if(sscanf(line,"%[^,],%[^,],%[^,],%f,%s",u,p,r,&bal,status)==5){
                        if(strcmp(u,uname)==0)
                            dprintf(tmp,"%s,%s,%s,%.2f,%s\n",u,newpass,r,bal,status);
                        else
                            dprintf(tmp,"%s\n",line);
                    } else {
                        dprintf(tmp,"%s\n",line);
                    }
                    i=0;
                } else line[i++]=c;
            }
            close(fd);
            close(tmp);
            rename("temp.txt","accounts.txt");
            write(client,"Password changed.\n",18);
        }
        else if(choice==7){ // Feedback
            write(client,"Enter feedback: ",16);
            n = safe_read(client, buffer, sizeof(buffer));
            if(n <= 0) continue;
            append_feedback(uname, buffer);
            write(client,"Feedback saved.\n",16);
        }
        else if(choice==8){ // View Transactions
            int fd = open("transactions.txt", O_RDONLY);
            if(fd < 0){
                write(client,"No transactions found.\n",24);
                continue;
            }
            char ch;
            while(read(fd,&ch,1)>0) write(client,&ch,1);
            close(fd);
        }
        else if(choice==9){ // Logout
            set_session(uname,0);
            write(client,"Logged out.\n",12);
            break;
        }
        else if(choice==0){ // Exit
            set_session(uname,0);
            write(client,"Goodbye.\n",9);
            close(client);
            return NULL;
        }
        else{
            write(client,"Invalid choice.\n",16);
        }
    }
}

//===================================================CUSTOMER END===================================================================================================================


//===================================================EMPLOYEE START===================================================================================================================
// Only Employee portion of handle_client

else if(strcmp(role, "employee") == 0){
    int choice;
    char buffer[1024];
    while(1){
        char menu[] =
            "\nEmployee Menu:\n"
            "1.Add New Customer\n"
            "2.Modify Customer Details\n"
            "3.Process Loan Applications\n"
            "4.Approve/Reject Loans\n"
            "5.View Assigned Loan Applications\n"
            "6.View Customer Transactions\n"
            "7.Change Password\n"
            "8.Logout\n"
            "0.Exit\nChoice: ";
        
        write(client, menu, strlen(menu));

        int n = safe_read(client, buffer, sizeof(buffer));
        if(n <= 0) break;  // client disconnected
        choice = atoi(buffer);

        // ---------------- 1. Add New Customer ----------------
        if(choice == 1){
            char newuser[50], newpass[50];
            write(client, "Enter new username: ", 21);
            n = safe_read(client, newuser, sizeof(newuser));
            if(n <= 0) continue;
            strcpy(newuser + strcspn(newuser,"\n"), "\0");

            write(client, "Enter password: ", 16);
            n = safe_read(client, newpass, sizeof(newpass));
            if(n <= 0) continue;
            strcpy(newpass + strcspn(newpass,"\n"), "\0");

            int fd = open("accounts.txt", O_WRONLY|O_CREAT|O_APPEND, 0644);
            if(fd < 0){
                write(client,"Error opening accounts file.\n",30);
                continue;
            }
            dprintf(fd,"%s,%s,customer,0.00,active\n", newuser,newpass);
            close(fd);
            write(client,"Customer added successfully.\n",30);
         
        }

        // ---------------- 2. Modify Customer Details ----------------
        else if(choice == 2){
            char target[50];
            write(client,"Enter customer username to modify: ",35);
            n = safe_read(client, target, sizeof(target));
            if(n <= 0) continue;
            strcpy(target + strcspn(target,"\n"), "\0");

            int fd = open("accounts.txt",O_RDONLY);
            int tmp = open("temp.txt",O_WRONLY|O_CREAT|O_TRUNC,0644);
            if(fd < 0 || tmp < 0){
                write(client,"File error.\n",12);
                if(fd >= 0) close(fd);
                if(tmp >= 0) close(tmp);
                continue;
            }

            char line[256], c;
            int i = 0, found = 0;
            while(read(fd,&c,1) > 0){
                if(c == '\n'){
                    line[i] = '\0';
                    char u[50], p[50], r[20], status[20]; float bal;
                    if(sscanf(line,"%[^,],%[^,],%[^,],%f,%s", u,p,r,&bal,status) == 5){
                        if(strcmp(u,target) == 0){
                            found = 1;

                            write(client,"Enter new password (leave empty to skip): ",42);
                            n = safe_read(client, buffer, sizeof(buffer));
                            if(n > 0 && buffer[0] != '\0') strcpy(p, buffer);

                            write(client,"Enter new balance: ",20);
                            n = safe_read(client, buffer, sizeof(buffer));
                            if(n > 0 && buffer[0] != '\0') bal = atof(buffer);

                            write(client,"Enter status (active/inactive): ",32);
                            n = safe_read(client, buffer, sizeof(buffer));
                            if(n > 0 && buffer[0] != '\0') strcpy(status, buffer);

                            dprintf(tmp,"%s,%s,%s,%.2f,%s\n", u,p,r,bal,status);
                            write(client,"Customer details updated.\n",27);
                        } else dprintf(tmp,"%s\n", line);
                    }
                    i = 0;
                } else line[i++] = c;
            }
            close(fd); close(tmp);
            rename("temp.txt","accounts.txt");
            if(!found) write(client,"Customer not found.\n",21);
        }

        // ---------------- 3. Process Loan Applications ----------------
        else if(choice == 3){
            int fd = open("loans_applied.txt", O_RDONLY);
            if(fd < 0){
                write(client,"No loan applications.\n",23);
                continue;
            }
            write(client,"Loan Applications:\n",20);

            char line[256]; int i=0;
            char ch;
            while(read(fd,&ch,1) > 0){
                if(ch=='\n'){
                    line[i]='\0';
                    strcat(line,"\n");
                    write(client,line,strlen(line));
                    i=0;
                } else line[i++] = ch;
            }
            if(i>0){
                line[i]='\0';
                strcat(line,"\n");
                write(client,line,strlen(line));
            }
            close(fd);
            write(client,"End of applications.\n",21);
        }

        // ---------------- 4. Approve/Reject Loans ----------------
        else if(choice == 4){
            char loanID[50], decision[10];
            write(client,"Enter loan ID to approve/reject: ",33);
            n = safe_read(client, loanID, sizeof(loanID));
            if(n <= 0) continue;
            strcpy(loanID + strcspn(loanID,"\n"), "\0");

            write(client,"Approve or Reject (a/r): ",25);
            n = safe_read(client, decision, sizeof(decision));
            if(n <= 0) continue;
            strcpy(decision + strcspn(decision,"\n"), "\0");

            int fd = open("loans_applied.txt",O_RDONLY);
            int tmp = open("temp.txt",O_WRONLY|O_CREAT|O_TRUNC,0644);
            if(fd<0 || tmp<0){
                write(client,"File error.\n",12);
                if(fd>=0) close(fd);
                if(tmp>=0) close(tmp);
                continue;
            }

            char line[256]; int i=0, found=0;
            char ch;
            while(read(fd,&ch,1)>0){
                if(ch=='\n'){
                    line[i]='\0';
                    if(strncmp(line,loanID,strlen(loanID))==0){
                        found=1;
                        if(decision[0]=='a'||decision[0]=='A') strcat(line,",approved");
                        else strcat(line,",rejected");
                        write(client,"Loan decision recorded.\n",25);
                    }
                    dprintf(tmp,"%s\n",line);
                    i=0;
                } else line[i++] = ch;
            }
            close(fd); close(tmp);
            rename("temp.txt","loans_applied.txt");
            if(!found) write(client,"Loan ID not found.\n",20);
        }

        // ---------------- 5. View Assigned Loan Applications ----------------
        else if(choice == 5){
            int fd = open("loans_applied.txt", O_RDONLY);
            if(fd < 0){
                write(client,"No assigned loans.\n",20);
                continue;
            }
            write(client,"Assigned Loan Applications:\n",29);

            char line[256]; int i=0;
            char ch;
            while(read(fd,&ch,1) > 0){
                if(ch=='\n'){
                    line[i]='\0';
                    strcat(line,"\n");
                    write(client,line,strlen(line));
                    i=0;
                } else line[i++] = ch;
            }
            if(i>0){
                line[i]='\0';
                strcat(line,"\n");
                write(client,line,strlen(line));
            }
            close(fd);
            write(client,"End of list.\n",14);
        }

        // ---------------- 6. View Customer Transactions ----------------
        else if(choice == 6){
            char target[50];
            write(client,"Enter customer username: ",26);
            n = safe_read(client,target,sizeof(target));
            if(n <= 0) continue;
            strcpy(target + strcspn(target,"\n"), "\0");

            int fd = open("transactions.txt", O_RDONLY);
            if(fd<0){
                write(client,"No transactions found.\n",24);
                continue;
            }

            write(client,"Transactions:\n",15);
            char line[256]; int i=0;
            char ch;
            while(read(fd,&ch,1) > 0){
                if(ch=='\n'){
                    line[i]='\0';
                    if(strstr(line,target)){
                        strcat(line,"\n");
                        write(client,line,strlen(line));
                    }
                    i=0;
                } else line[i++] = ch;
            }
            if(i>0){
                line[i]='\0';
                if(strstr(line,target)){
                    strcat(line,"\n");
                    write(client,line,strlen(line));
                }
            }
            close(fd);
            write(client,"End of transactions.\n",22);
        }

        // ---------------- 7. Change Password ----------------
        else if(choice == 7){
            write(client,"Enter new password: ",21);
            n = safe_read(client,buffer,sizeof(buffer));
            if(n <= 0) continue;
            strcpy(buffer + strcspn(buffer,"\n"), "\0");

            // update accounts.txt
            int fd = open("accounts.txt",O_RDONLY);
            int tmp = open("temp.txt",O_WRONLY|O_CREAT|O_TRUNC,0644);
            if(fd<0 || tmp<0){
                write(client,"File error.\n",12);
                if(fd>=0) close(fd);
                if(tmp>=0) close(tmp);
                continue;
            }

            char line[256]; int i=0;
            char ch;
            while(read(fd,&ch,1)>0){
                if(ch=='\n'){
                    line[i]='\0';
                    char u[50],p[50],r[20],status[20]; float bal;
                    if(sscanf(line,"%[^,],%[^,],%[^,],%f,%s",u,p,r,&bal,status)==5){
                        if(strcmp(u,uname)==0) dprintf(tmp,"%s,%s,%s,%.2f,%s\n",u,buffer,r,bal,status);
                        else dprintf(tmp,"%s\n",line);
                    } else dprintf(tmp,"%s\n",line);
                    i=0;
                } else line[i++] = ch;
            }
            close(fd); close(tmp);
            rename("temp.txt","accounts.txt");
            write(client,"Password changed successfully.\n",32);
        }

        // ---------------- 8. Logout ----------------
        else if(choice == 8){
            set_session(uname,0);
            write(client,"Logged out.\n",13);
            break;
        }

        // ---------------- 0. Exit ----------------
        else if(choice == 0){
            set_session(uname,0);
            write(client,"Goodbye.\n",10);
            close(client);
            return NULL;
        }

        else write(client,"Invalid choice.\n",17);
    }
}


//===================================================EMPLOYEE END===================================================================================================================
//===================================================MANAGER START===================================================================================================================
 else if(strcmp(role, "manager") == 0){
    char buffer[256];
    int n;

    while(1){
        // ---------------- Menu ----------------
        char menu[] =
            "\nManager Menu:\n"
            "1.Activate/Deactivate Customer Accounts\n"
            "2.Assign Loan Applications to Employees\n"
            "3.Review Customer Feedback\n"
            "4.Change Password\n"
            "5.Logout\n"
            "0.Exit\nChoice: ";
        write(client, menu, strlen(menu));

        // ---------------- Read choice ----------------
        memset(buffer, 0, sizeof(buffer));
        n = read(client, buffer, sizeof(buffer)-1);
        if(n <= 0) break;
        buffer[n] = '\0';
        buffer[strcspn(buffer, "\n")] = 0;
        int choice = atoi(buffer);

        // ---------------- 1. Activate/Deactivate Customer ----------------
        if(choice == 1){
            char target[50];
            write(client,"Enter customer username: ",25);
            n = read(client,target,sizeof(target)-1);
            if(n <= 0) continue;
            target[n] = '\0';
            target[strcspn(target,"\n")] = 0;

            int fd = open("accounts.txt",O_RDONLY);
            int tmp = open("temp.txt",O_WRONLY|O_CREAT|O_TRUNC,0644);
            if(fd<0 || tmp<0){
                write(client,"File error.\n",12);
                if(fd>=0) close(fd);
                if(tmp>=0) close(tmp);
                continue;
            }

            char line[256]; int i=0, found=0; char ch;
            while(read(fd,&ch,1) >0){
                if(ch=='\n'){
                    line[i]='\0';
                    char u[50], p[50], r[20], status[20]; float bal;
                    if(sscanf(line,"%[^,],%[^,],%[^,],%f,%s", u,p,r,&bal,status)==5){
                        if(strcmp(u,target)==0){
                            found=1;
                            char msg[128];
                            snprintf(msg,sizeof(msg),"Current status: %s\n",status);
                            write(client,msg,strlen(msg));
                            write(client,"Toggle account? (y/n): ",24);

                            char ans[10]={0};
                            n=read(client,ans,sizeof(ans)-1);
                            if(n>0){
                                ans[n]='\0';
                                ans[strcspn(ans,"\n")]=0;
                                if(ans[0]=='y'||ans[0]=='Y'){
                                    if(strcmp(status,"active")==0) strcpy(status,"inactive");
                                    else strcpy(status,"active");
                                    write(client,"Account status updated.\n",25);
                                } else write(client,"No changes made.\n",17);
                            }
                        }
                        dprintf(tmp,"%s,%s,%s,%.2f,%s\n",u,p,r,bal,status);
                    } else dprintf(tmp,"%s\n",line);
                    i=0;
                } else line[i++]=ch;
            }
            close(fd); close(tmp);
            rename("temp.txt","accounts.txt");
            if(!found) write(client,"Customer not found.\n",21);
        }

        // ---------------- 2. Assign Loan Applications ----------------
        else if(choice==2){
            char loanID[50], emp[50];
            write(client,"Enter Loan ID: ",15);
            n=read(client,loanID,sizeof(loanID)-1);
            if(n<=0) continue;
            loanID[n]='\0';
            loanID[strcspn(loanID,"\n")]=0;

            write(client,"Enter Employee username: ",26);
            n=read(client,emp,sizeof(emp)-1);
            if(n<=0) continue;
            emp[n]='\0';
            emp[strcspn(emp,"\n")]=0;

            int fd=open("loans_applied.txt",O_WRONLY|O_CREAT|O_APPEND,0644);
            if(fd<0){ write(client,"Error opening loans_applied.txt\n",32); continue; }
            char entry[128]; snprintf(entry,sizeof(entry),"%s,%s\n",loanID,emp);
            write(fd,entry,strlen(entry));
            close(fd);
            write(client,"Loan assigned successfully.\n",29);
        }

        // ---------------- 3. Review Customer Feedback ----------------
        else if(choice==3){
            int fd=open("feedback.txt",O_RDONLY);
            if(fd<0){ write(client,"No feedback found.\n",20); continue; }
            write(client,"Customer Feedback:\n",20);
            char ch;
            while(read(fd,&ch,1)>0) write(client,&ch,1);
            close(fd);
            write(client,"End of feedback.\n",18);
        }

        // ---------------- 4. Change Password ----------------
        else if(choice==4){
            write(client,"Enter new password: ",21);
            n=read(client,buffer,sizeof(buffer)-1);
            if(n<=0) continue;
            buffer[n]='\0';
            buffer[strcspn(buffer,"\n")]=0;

            int fd=open("accounts.txt",O_RDONLY);
            int tmp=open("temp.txt",O_WRONLY|O_CREAT|O_TRUNC,0644);
            if(fd<0 || tmp<0){ write(client,"File error.\n",12); if(fd>=0) close(fd); if(tmp>=0) close(tmp); continue; }

            char line[256]; int i=0; char c;
            while(read(fd,&c,1)>0){
                if(c=='\n'){
                    line[i]='\0';
                    char u[50],p[50],r[20],status[20]; float bal;
                    if(sscanf(line,"%[^,],%[^,],%[^,],%f,%s",u,p,r,&bal,status)==5){
                        if(strcmp(u,uname)==0) dprintf(tmp,"%s,%s,%s,%.2f,%s\n",u,buffer,r,bal,status);
                        else dprintf(tmp,"%s\n",line);
                    }
                    i=0;
                } else line[i++]=c;
            }
            close(fd); close(tmp);
            rename("temp.txt","accounts.txt");
            write(client,"Password changed successfully.\n",32);
        }

        // ---------------- 5. Logout ----------------
        else if(choice==5){
            write(client,"Logged out.\n",13);
            break;
        }

        // ---------------- 0. Exit ----------------
        else if(choice==0){
            write(client,"Goodbye.\n",10);
            break;
        }

        else write(client,"Invalid choice.\n",17);
    }
}


//===================================================MANAGER END===================================================================================================================
 
//===================================================ADMIN START===================================================================================================================
else if(strcmp(role, "admin") == 0){
    int n;
    char buffer[1024];

    while(1){
        char menu[] =
            "\nAdministrator Menu:\n"
            "1.Add New Bank Employee\n"
            "2.Modify Customer/Employee Details\n"
            "3.Manage User Roles\n"
            "4.Change Password\n"
            "5.Logout\n"
            "0.Exit\nChoice: ";
        
        write(client, menu, strlen(menu));

        memset(buffer, 0, sizeof(buffer));
        n = read(client, buffer, sizeof(buffer) - 1);
        if(n <= 0) break;
        buffer[n] = '\0';
        buffer[strcspn(buffer, "\n")] = 0;
        int choice = atoi(buffer);

        // ---------------- 1. Add New Bank Employee ----------------
        if(choice == 1){
            char uname[50], pass[50];
            write(client, "Enter new employee username: ",30);
            n = read(client, uname, sizeof(uname)-1);
            if(n <= 0) continue;
            uname[strcspn(uname,"\n")] = 0;

            write(client, "Enter password: ",16);
            n = read(client, pass, sizeof(pass)-1);
            if(n <= 0) continue;
            pass[strcspn(pass,"\n")] = 0;

            int fd = open("accounts.txt", O_WRONLY|O_CREAT|O_APPEND, 0644);
            if(fd < 0){
                write(client,"Error opening accounts file.\n",30);
                continue;
            }
            dprintf(fd,"%s,%s,employee,0.00,active\n", uname, pass);
            close(fd);
            write(client,"Employee added successfully.\n",30);
        }

        // ---------------- 2. Modify Customer/Employee Details ----------------
        else if(choice == 2){
            char target[50];
            write(client,"Enter username to modify: ",26);
            n = read(client, target, sizeof(target)-1);
            if(n <= 0) continue;
            target[strcspn(target,"\n")] = 0;

            int fd = open("accounts.txt", O_RDONLY);
            int tmp = open("temp.txt", O_WRONLY|O_CREAT|O_TRUNC, 0644);
            if(fd < 0 || tmp < 0){
                write(client,"File error.\n",12);
                if(fd >= 0) close(fd);
                if(tmp >= 0) close(tmp);
                continue;
            }

            char line[256]; int i=0, found=0; char c;
            while(read(fd,&c,1) > 0){
                if(c=='\n'){
                    line[i]='\0';
                    char u[50],p[50],r[20],status[20]; float bal;
                    if(sscanf(line,"%[^,],%[^,],%[^,],%f,%s",u,p,r,&bal,status)==5){
                        if(strcmp(u,target)==0){
                            found=1;

                            write(client,"Enter new password (leave empty to skip): ",42);
                            n = read(client, buffer, sizeof(buffer)-1);
                            if(n>0 && buffer[0]!='\0') strcpy(p, buffer);

                            write(client,"Enter new balance: ",20);
                            n = read(client, buffer, sizeof(buffer)-1);
                            if(n>0 && buffer[0]!='\0') bal = atof(buffer);

                            write(client,"Enter status (active/inactive): ",32);
                            n = read(client, buffer, sizeof(buffer)-1);
                            if(n>0 && buffer[0]!='\0') strcpy(status, buffer);

                            write(client,"Details updated.\n",18);
                        }
                        dprintf(tmp,"%s,%s,%s,%.2f,%s\n", u,p,r,bal,status);
                    } else dprintf(tmp,"%s\n", line);
                    i=0;
                } else line[i++] = c;
            }
            close(fd); close(tmp);
            rename("temp.txt","accounts.txt");
            if(!found) write(client,"User not found.\n",16);
        }

        // ---------------- 3. Manage User Roles ----------------
        else if(choice == 3){
            char target[50], newrole[20];
            write(client,"Enter username to change role: ",31);
            n = read(client,target,sizeof(target)-1);
            if(n<=0) continue;
            target[strcspn(target,"\n")]=0;

            write(client,"Enter new role (employee/customer): ",36);
            n = read(client,newrole,sizeof(newrole)-1);
            if(n<=0) continue;
            newrole[strcspn(newrole,"\n")]=0;

            int fd = open("accounts.txt",O_RDONLY);
            int tmp = open("temp.txt",O_WRONLY|O_CREAT|O_TRUNC,0644);
            if(fd<0 || tmp<0){
                write(client,"File error.\n",12);
                if(fd>=0) close(fd);
                if(tmp>=0) close(tmp);
                continue;
            }

            char line[256]; int i=0, found=0; char c;
            while(read(fd,&c,1)>0){
                if(c=='\n'){
                    line[i]='\0';
                    char u[50],p[50],r[20],status[20]; float bal;
                    if(sscanf(line,"%[^,],%[^,],%[^,],%f,%s",u,p,r,&bal,status)==5){
                        if(strcmp(u,target)==0){
                            found=1;
                            strcpy(r,newrole);
                            write(client,"Role updated.\n",14);
                        }
                        dprintf(tmp,"%s,%s,%s,%.2f,%s\n",u,p,r,bal,status);
                    } else dprintf(tmp,"%s\n",line);
                    i=0;
                } else line[i++] = c;
            }
            close(fd); close(tmp);
            rename("temp.txt","accounts.txt");
            if(!found) write(client,"User not found.\n",16);
        }

        // ---------------- 4. Change Password ----------------
        else if(choice == 4){
            write(client,"Enter new password: ",21);
            n = read(client,buffer,sizeof(buffer)-1);
            if(n<=0) continue;
            buffer[strcspn(buffer,"\n")]=0;

            int fd = open("accounts.txt",O_RDONLY);
            int tmp = open("temp.txt",O_WRONLY|O_CREAT|O_TRUNC,0644);
            if(fd<0 || tmp<0){
                write(client,"File error.\n",12);
                continue;
            }

            char line[256]; int i=0; char c;
            while(read(fd,&c,1)>0){
                if(c=='\n'){
                    line[i]='\0';
                    char u[50],p[50],r[20],status[20]; float bal;
                    if(sscanf(line,"%[^,],%[^,],%[^,],%f,%s",u,p,r,&bal,status)==5){
                        if(strcmp(u,uname)==0)
                            dprintf(tmp,"%s,%s,%s,%.2f,%s\n",u,buffer,r,bal,status);
                        else
                            dprintf(tmp,"%s\n",line);
                    }
                    i=0;
                } else line[i++]=c;
            }
            close(fd); close(tmp);
            rename("temp.txt","accounts.txt");
            write(client,"Password changed successfully.\n",32);
        }

        // ---------------- 5. Logout ----------------
        else if(choice == 5){
            write(client,"Logged out.\n",13);
            break;
        }

        // ---------------- 0. Exit ----------------
        else if(choice == 0){
            write(client,"Goodbye.\n",10);
            break;
        }

        else write(client,"Invalid choice.\n",17);
    }
}

//===================================================ADMIN END===================================================================================================================
 
    close(client);
    return NULL;
}

int main(){
    int sockfd=socket(AF_INET,SOCK_STREAM,0);
    struct sockaddr_in servaddr;
    servaddr.sin_family=AF_INET;
    servaddr.sin_port=htons(PORT);
    servaddr.sin_addr.s_addr=INADDR_ANY;

    bind(sockfd,(struct sockaddr*)&servaddr,sizeof(servaddr));
    listen(sockfd,MAX_CLIENTS);

    printf("Server running on port %d...\n",PORT);

    while(1){
        int len=sizeof(servaddr);
        int* client=malloc(sizeof(int));
        *client=accept(sockfd,(struct sockaddr*)&servaddr,(socklen_t*)&len);
        pthread_t tid;
        pthread_create(&tid,NULL,handle_client,client);
        pthread_detach(tid);
    }
    return 0;
}

