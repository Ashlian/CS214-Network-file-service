#include "client.h"
#include "files.h"
#include "protocol.h"
#include "server.h"

FileEntry *file_list = NULL;
pthread_mutex_t files_lock = PTHREAD_MUTEX_INITIALIZER;
char *base_dir = NULL;

int main(int argc, char **argv) {
    if (argc != 3) {
        fprintf(stderr, "Incorrect args");
        return EXIT_FAILURE;
    }

    *base_dir = argv[2];

    int files = files_init(base_dir, file_list);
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