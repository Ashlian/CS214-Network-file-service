#include "server.h"

// TODO: Test
/*
 * Intializes the listening socket to serve clients
 */
int socket_init(const char *port_num) {
    struct addrinfo hint, *info_list, *info;
    int error, sock;

    memset(&hint, 0, sizeof(struct addrinfo));
    hint.ai_family = AF_UNSPEC;     // IPv4 or IPv6
    hint.ai_socktype = SOCK_STREAM; // TCP
    hint.ai_flags = AI_PASSIVE;     // listen socket

    error = getaddrinfo(NULL, port_num, &hint, &info_list);
    if (error) {
        fprintf(stderr, "getaddrinfo: %s\n", gai_strerror(error));
        return -1;
    }

    for (info = info_list; info != NULL; info = info->ai_next) {
        sock = socket(info->ai_family, info->ai_socktype, info->ai_protocol);
        if (sock == -1)
            continue;

        if (bind(sock, info->ai_addr, info->ai_addrlen)) { // attach to our port
            close(sock);
            continue;
        }
        if (listen(sock, 8)) { // start queuing requests
            close(sock);
            continue;
        }
        break; // success
    }

    if (info == NULL) {
        freeaddrinfo(info_list);
        fprintf(stderr, "Could not bind\n");
        return -1;
    }
    freeaddrinfo(info_list);

    return sock;
}

int server_run(int server_fd) {
    while (1) {
        int client_fd = accept(server_fd, NULL, NULL);
        if (client_fd < 0) {
            perror("accept failed");
            return -1;
        }
        fprintf(stderr, "Client %d connected\n", client_fd);

        int *arg = malloc(sizeof(int));
        if (!arg) {
            perror("malloc");
            close(client_fd);
            continue;
        }

        *arg = client_fd;

        pthread_t thread;

        int err = pthread_create(&thread, NULL, handle_client, arg);
        if (err != 0) {
            fprintf(stderr, "pthread_create: %s\n", strerror(err));
            free(arg);
            close(client_fd);
            continue;
        }

        err = pthread_detach(thread);
        if (err != 0) {
            fprintf(stderr, "pthread_detach: %s\n", strerror(err));
        }
    }
}

static void *handle_client(void *arg) {
    int client_fd = *(int *)arg;
    free(arg);

    char buf[4096];
    ssize_t bytes;

    while ((bytes = read(client_fd, buf, sizeof(buf))) > 0) {
        fprintf(stderr, "Client %d: received %zd bytes\n", client_fd, bytes);
    }

    if (bytes < 0)
        perror("read");

    fprintf(stderr, "Client %d disconnected\n", client_fd);
    close(client_fd);
    return NULL;
}