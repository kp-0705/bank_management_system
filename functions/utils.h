#ifndef UTILS_H
#define UTILS_H

#include <unistd.h>
// Safe read function for client input
static inline int safe_read(int fd, char *buf, int size)
{
    //Leftover newline issues
    //Unclean input
    int n = read(fd, buf, size - 1);  // leave space for null terminator
    if(n <= 0) 
    return n;
    buf[n] = '\0';
    for(int i=0;i<n; i++)
    {
        if(buf[i]=='\n' || buf[i]=='\r') 
        buf[i]='\0';//"password\n" becomes "password"
    }
    return n;
}
#endif
