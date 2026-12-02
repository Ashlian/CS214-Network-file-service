#ifndef SERVER_H
#define SERVER_H

#include <netdb.h>
#include <pthread.h>

int socket_init(const char *port_num);
int server_run(int server_fd);

#endif