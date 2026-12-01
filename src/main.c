#include "client.h"
#include "files.h"
#include "protocol.h"
#include "server.h"

int main(int argc, char **argv) {
    file_storage_t *file_storage = NULL;
    int listen_socket = socket_init(argv[1]);
    if (listen_socket == -1) {
        exit(EXIT_FAILURE);
    }

    int files = files_init(argv[2], file_storage);
    if (files == -1) {
        exit(EXIT_FAILURE);
    }

    while (1) {
        Client *client = malloc(sizeof(Client));
        if (!client) {
            perror("malloc");
            continue;
        }

        // TODO: Accept clients
    }

    return 1;
}