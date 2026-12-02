#ifndef SERVER_H
#define SERVER_H

#include <netdb.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static void *handle_client(void *arg);

int socket_init(const char *port_num);
int server_run(int server_fd);

#endif