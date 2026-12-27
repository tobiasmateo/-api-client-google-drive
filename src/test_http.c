#include "drive_http.h"
#include <stdio.h>
#include <stdlib.h>

int main(int argc, char **argv) {
    const char *file_id = (argc > 1) ? argv[1] : "1yq_i41ZmmnsEuPQaKaFyL8RQbjkej4k3TWsOUTcRy3c";
    const char *api_key = getenv("GDRIVE_API_KEY");
    if (!api_key) {
        fprintf(stderr, "Falta GDRIVE_API_KEY en el entorno\n");
        return 1;
    }

    DriveHttpResponse res = {0};
    if (drive_http_fetch_metadata(file_id, api_key, &res) != 0) {
        fprintf(stderr, "Fallo la peticion HTTP\n");
        drive_http_response_free(&res);
        return 1;
    }

    printf("HTTP %ld\n%s\n", res.http_code, res.data ? res.data : "");
    drive_http_response_free(&res);
    return 0;
}
