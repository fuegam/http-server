#pragma once
#include <stddef.h>
#include <stdio.h>

typedef struct {
    char* key;
    char* value;
} httpHeader;

typedef enum {
    OK,
    BAD_REQUEST,
    NOT_FOUND,
    METHOD_NOT_ALLOWED,
    INTERNAL_SERVER_ERROR,
    REQUEST_TOO_LARGE,
} httpStatus;

typedef struct {
    char* method;
    char* path;
    char* version;
    httpHeader headers[16];
    size_t headersCount;
} httpRequest;

typedef struct {
    httpStatus status;
    httpHeader headers[16];
    size_t headersCount;
    const char* body; // или const char*, если пока только текст
    size_t bodyLen;

    // for files
    FILE* file;
    const char* contentType;
} httpResponse;