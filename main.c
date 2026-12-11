#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>

#include "net.h"

#include <sys/socket.h> 

int main() {
    int s = getFD();

    if(listen(s, 5) == -1) {
        fprintf(stderr, "Listen error: %s\n", strerror(errno));
        exit(1);
    }

    while(1) {
        clientProccessing(s);
    }
    
    return 0;
}
