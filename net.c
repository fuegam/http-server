#include "net.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>

#include <unistd.h>

#include <sys/types.h>
#include <sys/socket.h>
#include <netdb.h>
#include <netinet/in.h>
#include <arpa/inet.h>

#include "http_structs.h"
#include "arena.h"
#include "response.h"
#include "http_parse.h"

int getFD() {
    struct addrinfo hints;
    struct addrinfo *serveinfo;

    int s; // file descriptor
    int gai_status;

    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM;
    hints.ai_flags = AI_PASSIVE;

    if((gai_status = getaddrinfo(NULL, "8080", &hints, &serveinfo)) != 0) {
        fprintf(stderr, "Getaddrinfo error: %s\n", gai_strerror(gai_status));
        exit(1);
    }

    s = socket(serveinfo->ai_family,
    serveinfo->ai_socktype, 
    serveinfo->ai_protocol);
    if(s == -1) {
        fprintf(stderr, "Socket error: %s\n", strerror(errno));
        exit(1);
    }

    int yes = 1;
    if(setsockopt(s, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof(yes)) == -1) {
        fprintf(stderr, "Setsockopt error: %s\n", strerror(errno));
        exit(1);
    }

    if(bind(s, serveinfo->ai_addr, serveinfo->ai_addrlen) == -1) {
        fprintf(stderr, "Bind error: %s\n", strerror(errno));
        exit(1);
    }

    freeaddrinfo(serveinfo);
    return s;
}

int recvReqBuffer(char *buffer, size_t buffer_size, size_t *total, int client_fd) {
    while(buffer_size - 1 > *total) {
        ssize_t n = recv(client_fd, buffer + *total, buffer_size-1 - *total, 0);
        if(n == 0) break; // client closed connection

        if(n == -1) {
            fprintf(stderr, "Recv error: %s\n", strerror(errno));
            close(client_fd);
            return -1;
        }

        *total += n;
        buffer[*total] = '\0';

        if(strstr(buffer, "\r\n\r\n") != NULL) break; // end of request
    }
    if(*total == 0) {
        close(client_fd);
        return -1;
    }
    return client_fd;
}

void clientProccessing(int s) {
    char req_buffer[8192];
    size_t total = 0;

    int client_fd;
    if((client_fd = accept(s, NULL, NULL)) == -1) {
        fprintf(stderr, "Accept error: %s\n", strerror(errno));
        return;
    }
    if((client_fd = recvReqBuffer(req_buffer, sizeof(req_buffer), &total, client_fd)) < 0) return;

    Arena arena;
    unsigned char arena_buf[8192];
    arena_init(&arena, arena_buf, 8192);

    httpRequest request = {0};
    httpStatus status = parseRequest(&request, req_buffer, total, &arena);

    httpResponse response = {0};
    defineBodyResponse(&response, &request, status);
    
    // Serialize
    char res_buffer[2048];
    serializeResponse(res_buffer, sizeof(res_buffer), &response);

    send(client_fd, res_buffer, strlen(res_buffer), 0);

    // Body send func
    send(client_fd, response.body, response.bodyLen, 0);

    close(client_fd);
}