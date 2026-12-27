#include "drive_http.h"
#include <curl/curl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static size_t write_callback(void *contents, size_t size, size_t nmemb, void *userp) {
    size_t realsize = size * nmemb;
    DriveHttpResponse *res = (DriveHttpResponse *)userp;

    char *ptr = realloc(res->data, res->size + realsize + 1);
    if (!ptr) return 0;

    res->data = ptr;
    memcpy(&(res->data[res->size]), contents, realsize);
    res->size += realsize;
    res->data[res->size] = '\0';
    return realsize;
}

int drive_http_fetch_metadata(const char *file_id, const char *api_key, DriveHttpResponse *out) {
    if (!file_id || !api_key || !out) return -1;

    out->data = malloc(1);
    if (!out->data) return -1;
    out->data[0] = '\0';
    out->size = 0;
    out->http_code = 0;

    CURL *curl = curl_easy_init();
    if (!curl) {
        drive_http_response_free(out);
        return -1;
    }

    char url[1024];
    int n = snprintf(
        url, sizeof(url),
        "https://www.googleapis.com/drive/v3/files/%s"
        "?fields=id,name,mimeType,size,createdTime,modifiedTime,webViewLink,md5Checksum&key=%s",
        file_id, api_key
    );
    if (n < 0 || (size_t)n >= sizeof(url)) {
        curl_easy_cleanup(curl);
        drive_http_response_free(out);
        return -1;
    }

    curl_easy_setopt(curl, CURLOPT_URL, url);
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, write_callback);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, (void *)out);
    curl_easy_setopt(curl, CURLOPT_TIMEOUT, 15L);
    curl_easy_setopt(curl, CURLOPT_FOLLOWLOCATION, 1L);

    CURLcode rc = curl_easy_perform(curl);
    curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &out->http_code);
    curl_easy_cleanup(curl);

    if (rc != CURLE_OK) {
        fprintf(stderr, "curl error: %s\n", curl_easy_strerror(rc));
        return -1;
    }

    return 0;
}

void drive_http_response_free(DriveHttpResponse *res) {
    if (!res) return;
    free(res->data);
    res->data = NULL;
    res->size = 0;
    res->http_code = 0;
}
