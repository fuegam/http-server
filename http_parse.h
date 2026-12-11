#pragma once

#include "http_structs.h"
#include "arena.h"

char *copy_until_string(char* src, size_t *start, char *str_stop, Arena *arena, httpStatus *status);
httpStatus parseBuffer(char* buffer, size_t n, httpRequest *request, Arena *arena);
httpStatus parseRequest(httpRequest *request, char* buffer, size_t total, Arena *arena);
