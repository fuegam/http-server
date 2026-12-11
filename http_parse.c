#include "http_parse.h"

#include <stdio.h>      
#include <stdlib.h>     
#include <string.h>

#include "http_structs.h"
#include "arena.h"

char *copy_until_string(char* src, size_t *start, char *str_stop, Arena *arena, httpStatus *status) {
    if(!src) return NULL;

    char* pos = strstr(src+*start, str_stop);
    if(pos == NULL) {
        *status = BAD_REQUEST;
        return NULL;
    }

    size_t len = (size_t)(pos - (src+*start));

    char* result;
    if((result = arena_alloc_align(arena, len+1, _Alignof(char))) == NULL) {
        *status = INTERNAL_SERVER_ERROR;
        return NULL;
    }

    memcpy(result, src+*start, len);
    result[len] = '\0';

    *start += len+strlen(str_stop);

    return result;
}

httpStatus parseBuffer(char* buffer, size_t n, httpRequest *request, Arena *arena) {
    httpStatus status = OK;

    size_t start = 0;

    if((request->method = copy_until_string(buffer, &start, " ", arena, &status)) == NULL) return status;
    if((request->path = copy_until_string(buffer, &start, " ", arena, &status)) == NULL) return status;
    if((request->version = copy_until_string(buffer, &start, "\r\n", arena, &status)) == NULL) return status;
    
    size_t headersCount = 0;
    while(headersCount < 16 && start+1 < n && !(buffer[start] == '\r' && buffer[start+1] == '\n')) {
        httpHeader header;
        if((header.key = copy_until_string(buffer, &start, ": ", arena, &status)) == NULL) return status;
        if((header.value = copy_until_string(buffer, &start, "\r\n", arena, &status)) == NULL) return status;
        headersCount++;

        request->headers[headersCount-1] = header;
    }
    if(headersCount > 16 && !(buffer[n-4] == '\r' && buffer[n-3] == '\n')) {
        status = REQUEST_TOO_LARGE;
        return status;
    }

    request->headersCount = headersCount;

    return status;
}

httpStatus parseRequest(httpRequest *request, char* buffer, size_t total, Arena *arena) {
    httpStatus status;
    if(strstr(buffer, "\r\n\r\n") == NULL) status = BAD_REQUEST;
    else status = parseBuffer(buffer, total, request, arena);

    return status;
}
