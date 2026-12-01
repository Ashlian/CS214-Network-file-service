#include "server.h"

// TODO: Test
/*
 * Intializes the listening socket to serve clients
 */
int socket_init(char *port_num) {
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

    freeaddrinfo(info_list);
    if (info == NULL) {
        fprintf(stderr, "Could not bind\n");
        return -1;
    }
    return sock;
}