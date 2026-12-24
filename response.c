#include "response.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>
#include <sys/stat.h>
#include <errno.h>

#include "http_structs.h"

#define DEFAULT_DOC_ROOT "./static"

char* statusHelper(httpStatus status) {
    switch(status) {
        case OK: return "200 OK";
        case BAD_REQUEST: return "400 Bad Request";
        case NOT_FOUND: return "404 Not Found";
        case METHOD_NOT_ALLOWED: return "405 Method Not Allowed";
        case REQUEST_TOO_LARGE: return "413 Request Too Large";
        case INTERNAL_SERVER_ERROR: return "500 Internal Server Error";
    }
    return "";
}

void fileGetter(char *root_path, char *req_path, httpResponse *response) {
    char root[PATH_MAX];
    if(realpath(root_path, root) == NULL) {
        fprintf(stderr, "realpath: %s\n", strerror(errno));
        return;
    }

    size_t len_root_path = strlen(root);
    int written = snprintf(root + len_root_path, 
        sizeof(root)-len_root_path, 
        "/%s", 
        req_path
    );
    if (written < 0 || (size_t)written >= sizeof(root) - len_root_path) return;


    char final_path[PATH_MAX];
    if(realpath(root, final_path) == NULL) {
        fprintf(stderr, "realpath: %s\n", strerror(errno));
        return;
    }

    if(strncmp(root, final_path, len_root_path) != 0 || final_path[len_root_path] != '/') // path traversal error
    {
        return;
    }

    struct stat st;
    if (stat(final_path, &st) != 0 || !S_ISREG(st.st_mode)) return;

    response->file = fopen(final_path, "rb");
    
    // TODO
    // Заполнить response->BodyLen через fseek всякие
    // Сделать код ошибок http
    // Закрывать файл через fclose
}

void errorResponseHelper(httpStatus status, httpResponse *response) {
    char* body;
    if(status == BAD_REQUEST) {
        body = "Bad Request!";
    }
    else if(status == INTERNAL_SERVER_ERROR) {
        body = "Internal Server Error!";
    }
    else if(status == REQUEST_TOO_LARGE) {
        body = "Request Too Large!";
    }
    // does this func needs assert for new status?
    response->body = body; 
    response->bodyLen = strlen(body);
}

void endpoint(httpRequest *request, httpResponse *response) {
    char* body;
    char* path = request->path;

    if(strcmp(path, "/") == 0) {
        if(strstr(request->method, "GET") == NULL) {
            response->status = METHOD_NOT_ALLOWED;
            body = "Method not allowed!";
        }
        else {
            body = "Hello world!";
        }
    }
    else if(strcmp(path, "/health") == 0) {
        if(strstr(request->method, "GET") == NULL) {
            response->status = METHOD_NOT_ALLOWED;
            body = "Method not allowed!";
        }
        else {
            body = "Server is okay bro!";
        }
    }
    else if(strncmp(path, "/static/", 8) == 0) {
        if(strstr(request->method, "GET") == NULL) {
            response->status = METHOD_NOT_ALLOWED;
            body = "Method not allowed!";
        }
        // *file getter func*


        fileGetter(DEFAULT_DOC_ROOT, path, response);
        //if(response->file == NULL) ...;
    }
    else if(strncmp(path, "/echo/", 6) == 0) {
        body = path+6;
    }
    else {
        body = "Not Found!";
        response->status = NOT_FOUND;
    }
    response->body = body; 
    response->bodyLen = strlen(body);
}

void defineBodyResponse(httpResponse *response, httpRequest *request, httpStatus status) {
    response->status = status;
    
    if(status == OK) 
        endpoint(request, response);
    else
        errorResponseHelper(status, response);
    response->headersCount = 3;
}

void serializeResponse(char *rbuffer, size_t rbuffer_size, httpResponse *response) {
    snprintf(rbuffer, rbuffer_size, 
        "HTTP/1.1 %s\r\n"
        "Content-Type: %s\r\n"
        "Content-Length: %d\r\n"
        "Connection: close\r\n"
        "\r\n",

        statusHelper(response->status),
        "text/plain",
        (int)response->bodyLen
    );
}
