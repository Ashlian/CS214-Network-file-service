#ifndef CLIENT_H
#define CLIENT_H

#include "arraylist.h"
#include "files.h"
#include "protocol.h"
#include <stdio.h>
#include <sys/socket.h>

#define MAX_OPEN 64

// TODO: Add client struct to handle mutliple messages
typedef struct {
    int sock_fd; // clients connection socket
    OpenFile files[MAX_OPEN];
} Client;

int run_cmd(const Message *msg, Client *client);
void client_cleanup(Client *client);

#endif