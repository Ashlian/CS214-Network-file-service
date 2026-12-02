#include "client.h"
#include "files.h"
#include "protocol.h"
#include "server.h"

int main(int argc, char **argv) {
    if (argc != 3) {
        fprintf(stderr, "Incorrect args");
        return EXIT_FAILURE;
    }

    file_storage_t *file_storage = NULL;

    int files = files_init(argv[2], file_storage);
    if (files == -1) {
        exit(EXIT_FAILURE);
    }

    int server_fd = socket_init(argv[1]);
    if (server_fd == -1) {
        exit(EXIT_FAILURE);
    }

    int status = server_run(server_fd);

    close(server_fd);

    return status == 0;
}