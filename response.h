#pragma once

#include "http_structs.h"

char* statusHelper(httpStatus status);
void errorResponseHelper(httpStatus status, httpResponse *response);
void defineBodyResponse(httpResponse *response, httpRequest *request, httpStatus status);
void serializeResponse(char *rbuffer, size_t rbuffer_size, httpResponse *response);