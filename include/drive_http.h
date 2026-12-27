#ifndef DRIVE_HTTP_H
#define DRIVE_HTTP_H

#include <stddef.h>

typedef struct {
    char *data;
    size_t size;
    long http_code;
} DriveHttpResponse;

int drive_http_fetch_metadata(const char *file_id, const char *api_key, DriveHttpResponse *out);
void drive_http_response_free(DriveHttpResponse *res);

#endif
