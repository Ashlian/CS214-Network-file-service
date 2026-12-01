#ifndef CLIENT_H
#define CLIENT_H

#include "arraylist.h"
#include <sys/socket.h>

// TODO: Add client struct to handle mutliple messages
typedef struct {
    int sock; // clients connection socket
    socklen_t addr_len;
    char *buf;
    int len, cap;
    // TODO: Add file descriptors?
} Client;

void *client_thread(void *arg);
int run_cmd(arraylist_t *args);

#endif