#include "server.h"
#include "client.h"
#include "protocol.h"

static void *handle_client(void *arg);

/**
 * @brief Create a listening TCP socket.
 * @param port_num Port to listen on.
 * @return Socket descriptor on success, or -1 on error.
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

/**
 * @brief Accept clients and start a detached thread for each.
 * @param server_fd Listening socket descriptor.
 * @return -1 if accepting a client fails; otherwise runs indefinitely.
 */
int server_run(int server_fd) {
    while (1) {
        int client_fd = accept(server_fd, NULL, NULL);
        if (client_fd < 0) {
            perror("accept failed");
            return -1;
        }
        fprintf(stderr, "Client %d connected\n", client_fd);

        Client *client = calloc(1, sizeof(Client));
        if (!client) {
            perror("malloc");
            close(client_fd);
            continue;
        }

        client->sock_fd = client_fd;

        pthread_t thread;

        int err = pthread_create(&thread, NULL, handle_client, client);
        if (err != 0) {
            fprintf(stderr, "pthread_create: %s\n", strerror(err));
            free(client);
            close(client_fd);
            continue;
        }

        err = pthread_detach(thread);
        if (err != 0) {
            fprintf(stderr, "pthread_detach: %s\n", strerror(err));
        }
    }
}

/**
 * @brief Read and log client messages, then close the connection.
 * @param arg Allocated socket descriptor pointer, freed by this function.
 * @return NULL when the client disconnects or a read fails.
 */
static void *handle_client(void *arg) {
    Client *client = (Client *)arg;

    int status;
    int cmd_status;
    InputBuffer input = {0};
    Message msg = {0};

    while ((status = read_message(client->sock_fd, &msg, &input)) == MSG_SUCCESS) {
        for (int i = 0; i < msg.argc; i++) {
            fprintf(stderr, "argv[%d]: %s\n", i, msg.argv[i]);
        }
        cmd_status = run_cmd(&msg, client);
        if (cmd_status == -1) {
            // TODO: Handle cmd failure
        }
        clear_message(&msg);
    }

    if (status == MSG_MALFORMED) {
        send_error(client->sock_fd, ERR_MALFORMED);
    }

    clear_message(&msg);

    // TODO: Clean up each client

    close(client->sock_fd);

    fprintf(stderr, "Client %d disconnected\n", client->sock_fd);
    free(client);
    return NULL;
}
